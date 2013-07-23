
#include "srvcontroller.h"
#include "itc_object.h"
#include "../xmlreader/myxmlreader.h"

ServerController::ServerController(const ClientOptions* options, QObject* parent) : op(options), QObject(parent), monitor_connection_lost(false)
{
	slot_obj = std::shared_ptr<slotObject>(new slotObject());

	mon = std::shared_ptr<commonLib::MonAppl>(new commonLib::MonAppl);

	
	srv_data_map.insert(SRV1, new SrvData(QString("%1{b50a71db-c4a7-4551-8d14-49983566afee}").arg(ITCObject::Instance().readServerConnectParam(SRV1)), (QAxObject*)(new comapp1Lib::MApplication)));
	srv_data_map.insert(SRV2, new SrvData(QString("%1{3158df8d-954e-407f-a6ab-ae135f387102}").arg(ITCObject::Instance().readServerConnectParam(SRV2)), (QAxObject*)(new comapp2Lib::MApplication)));
	srv_data_map.insert(SRV3, new SrvData(QString("%1{91451CB3-370D-4F9E-A559-F76D67A6B990}").arg(ITCObject::Instance().readServerConnectParam(SRV3)), (QAxObject*)(new comapp3Lib::MApplication)));
}

ServerController::~ServerController()
{
	for(auto itr(srv_data_map.begin()), end(srv_data_map.end()); itr != end; ++itr)
			delete *itr;
}

QAxObject* ServerController::getServerContainsDirective(QString header, QString name, bool is_property)
{
	try
	{
		Trace T(QString("ServerController::getServerContainsDirective header %1 name %2 is_property %3")
			.arg(header).arg(name).arg(is_property).toStdString());
		int srv_contains_dir = 0;
		Servers srv_num;
		for(auto itr(srv_data_map.begin()), end(srv_data_map.end()); itr != end; ++itr)
			if((*itr)->containsDirective(header, is_property))
			{
				srv_num = itr.key();
				++srv_contains_dir;
			}

		if(srv_contains_dir > 1)
		{
			QString msg_head = QString(is_property ? "Свойство %1 обнаружено" : "Директива %1 обнаружена").arg(name);
			LOGSMODEL::Instance().addProtocol(msg_head + QString(" в %1 серверах!!!! Проверьте конфигурацию серверов").arg(srv_contains_dir));
			ITCObject::Instance().writeRes(1);
			return NULL;
		}

		if(!srv_contains_dir)
		{
			QString msg_head = QString(is_property ? "Свойство %1 не найдено" : "Директива %1 не найдена").arg(name);
			LOGSMODEL::Instance().addProtocol(msg_head + ". Проверьте конфигурацию серверов");
			ITCObject::Instance().writeRes(1);
			return NULL;
		}

		bool is_new = false;
		if(IsSrvAlive(srv_num, srv_data_map[srv_num]->getObj().get(), srv_data_map[srv_num]->getAddr(), is_new))
		{
			if((srv_num != ServerController::SRV3) && is_new)
				QMetaObject::invokeMethod(&ITCObject::Instance(), "updateSrvParams", Qt::DirectConnection);

			return srv_data_map[srv_num]->getObj().get();
		}
		else
			return NULL;
	}
	CATCH_EXCEPTION("ServerController::getServerContainsDirective()");
	return NULL;
}


QString ServerController::getTimeMark(bool& continue_work)
{
	Trace T("ServerController::getTimeMark");
	
	QString tmp_time = "";
	int connect_attempt = 0;
	//если потеряно подключение, время ожидания возвращения прошло и удалось снова к монитору подключиться
	continue_work = true;
	while(tmp_time.isEmpty() && !monitor_connection_lost)
	{
		mon->timeStamp(tmp_time);
		if(++connect_attempt >= 4)
		{
			if(connect_mon() == CON_SUCCESS)
			{
				QAxObject* srv = srv_data_map[SRV1]->getObj().get();
				QAxObject* srv2 = srv_data_map[SRV2]->getObj().get();
				mon->timeStamp(tmp_time);
				if((!srv->isNull() && !static_cast<comapp1Lib::MApplication*>(srv)->connect_to_monitor()) || (!srv2->isNull() && !static_cast<comapp1Lib::MApplication*>(srv2)->connect_to_monitor()))
					continue_work = false;
				
				break;
			}
			else if(connect_mon() == CON_FAIL)
				continue_work = false;

			LOGSMODEL::Instance().addProtocol("Потеря соединения с монитором(отсутствует временная метка сервера).\nИспользуется локальное время.");
			monitor_connection_lost = true;
		}
	}
	if(monitor_connection_lost)
		tmp_time = QTime::currentTime().toString("HH:mm:ss");

	return tmp_time;
}

bool ServerController::connect_srv(Servers srv_num)
{
	try
	{
		Trace T(QString("ServerController::connect_srv srv_num %1")	.arg(srv_num).toStdString());
		QString con_str = srv_data_map[srv_num]->getAddr();
		QAxObject* cur_srv = reset_srv(srv_num);
		
		#ifdef FAST_CONNECT_SERVER
			cur_srv->setControl(con_str);
		#else
		if (!ITCObject::Instance().readServerConnectParam(srv_num).isEmpty() || cur_srv->dynamicCall("is_alive()", QVariant()).isNull())
				cur_srv->setControl(con_str);
		#endif
		bool tmp = false;
		signals_srv(cur_srv);
		if(srv_num == SRV3)
			connect(cur_srv, SIGNAL(emitRemoteCall(QString, QVariantList)), this, SLOT(RemoteCallFromSrv3(QString, QVariantList)), Qt::DirectConnection);
		return IsSrvAlive(srv_num, cur_srv, con_str, tmp);

	}
	CATCH_EXCEPTION("ServerController::connect_srv()");
	return false;
}

bool ServerController::IsSrvAlive(Servers srv_num, QAxObject* srv, QString con_str, bool& is_new)
{
	Trace T(QString("ServerController::IsSrvAlive srv_num %1 con_str %2").arg(srv_num).arg(con_str).toStdString());
	bool is_alive = false;
	is_new = false;
	is_alive = srv->dynamicCall("is_alive()", QVariant()).isValid();
	//Пытаемся подключиться к серверу
	//////////////////////////////////////////////////////////////////
	while(!is_alive)
	{
		is_new = true;
		if(LOGSMODEL::Instance().isConsoleMode())//Если режим из консоли продолжаем без подключения
		{
			LOGSMODEL::Instance().strToTestFile(QString("сервер №%1 недоступен").arg(SRV1+1));
			ask_code = 2;
			break;
		}
		QMetaObject::invokeMethod(&ITCObject::Instance()," askReconnect", Qt::DirectConnection,Q_ARG(int*, &ask_code), Q_ARG(QString, QString("сервером №%1").arg(srv_num+1)));
		WaitForSingleObject(ITCObject::Instance().connectToServer, INFINITE);
						
		//Спросить о дальнийших действиях у пользователя, при отсутствии подключения к серверу
		if(ask_code == QDialog::Rejected)
		{
			qApp->quit();
			break;
		}
		//Продолжить работу без подключения к серверу
		if(ask_code == 2)
			break;

		srv = reset_srv(srv_num);
		//signals_srv(srv);
		if(srv_num != SRV1)
			connect(srv, SIGNAL(emitRemoteCall(QString, QVariantList, int&)), this,	 SLOT(RemoteCallsrv(QString, QVariantList, int&)), Qt::DirectConnection);
		connect_srv(srv_num);
		is_alive = !srv->dynamicCall("is_alive()", QVariant()).isNull();
	}
	if(is_alive)
		ask_code = QDialog::Accepted;

	//////////////////////////////////////////////////////////////////
	return is_alive;
}

int ServerController::connect_mon()
{
	try
	{
		Trace T("ServerController::connect_mon");
		QString con_str = QString("%1%2").arg(ITCObject::Instance().readMonitorConnectParam())
										 .arg("{e05be27a-d9b9-4898-9589-5008b0cbed55}");
		
		mon.reset();
		mon = std::shared_ptr<commonLib::MonAppl>(new commonLib::MonAppl);
		
		#ifdef FAST_CONNECT_MONITOR
			mon->setControl(con_str);
		#else
		if (!ITCObject::Instance().readMonitorConnectParam().isEmpty())
				mon->setControl(con_str);
		#endif

		while(mon->isNull())
		{
			if(LOGSMODEL::Instance().isConsoleMode())//Если режим из консоли продолжаем без подключения
			{
				LOGSMODEL::Instance().strToTestFile("Монитор недоступен");
				ask_code = 2;
				break;
			}
			QMetaObject::invokeMethod(&ITCObject::Instance(),"askReconnect",Qt::DirectConnection,Q_ARG(int*, &ask_code),Q_ARG(QString, ("монитором")));
			WaitForSingleObject(ITCObject::Instance().connectToServer, INFINITE);

			//Продолжить работу без подключения к серверу
			if((ask_code == CONTINUE) || (ask_code == QDialog::Rejected))
			{
				monitor_connection_lost = true;
				return ask_code;
			}
			mon->setControl(con_str);
		}
		//////////////////////////////////////////////////////////////////
		connect(mon.get(), SIGNAL(toLogList(QVariantList)),	&LOGSMODEL::Instance(), SLOT(logsFromMonitor(QVariantList)), Qt::DirectConnection);
		connect(mon.get(), SIGNAL(keepClientAlive(int&)), this, SLOT(keepClientAlive(int&)), Qt::DirectConnection);
		return CON_SUCCESS;
	}
	CATCH_EXCEPTION("ServerController::connect_mon()");
	return false;
}

void ServerController::keepClientAlive(int& _code)
{
	_code = 1;
	_code++;
}

void ServerController::signals_srv(QAxObject* srvObj)
{
	try
	{
		Trace T("ServerController::signals_srv");
		connect(srvObj, SIGNAL(QueryOption(QString, int&)),				  slot_obj.get(), SLOT(queryOption(QString, int&)), Qt::DirectConnection);
		connect(srvObj, SIGNAL(NPKError(int, QString)),					  this,			  SIGNAL(NPKError(int, QString)), Qt::DirectConnection);
		instruments::makeConnectsToServer(srvObj, &ITCObject::Instance());
	}
	CATCH_EXCEPTION("ServerController::signals_srv()");
}

QAxObject* ServerController::reset_srv(Servers srv_num)
{
	try
	{
		Trace T(QString("ServerController::reset_srv srv_num %1").arg(srv_num).toStdString());
		QAxObject* ret_srv;
		switch(srv_num)
		{
			case SRV1:
				ret_srv = static_cast<QAxObject*>(new comapp1Lib::MApplication);
			break;
			case SRV2:
				ret_srv = static_cast<QAxObject*>(new comapp2Lib::MApplication);
			break;
			case SRV3:
				ret_srv = static_cast<QAxObject*>(new comapp3Lib::MApplication);
			break;
			default:
				ret_srv = 0;
		};
		
		
		SrvData* tmp = srv_data_map[srv_num];
		std::shared_ptr<QAxObject> obj = tmp->getObj();
		tmp->setObj(std::shared_ptr<QAxObject>(ret_srv));

		return ret_srv;
	}
	CATCH_EXCEPTION("ServerController::reset_srv()");
	return 0;
}

void ServerController::mergeModulesList(QVariantList& first_list, QVariantList second_list)
{
	try
	{
		Trace T("ServerController::mergeModulesList");
		for (int i = 0, end = second_list.count(); i < end; ++i)
		{
			QVariantList& second_m_list = second_list.at(i).toList();
			QVariantList& second_devices_list = second_m_list.at(1).toList();

			QVariantList tmp_list;
			QVariantList tmp_list2;
			tmp_list2 << QVariant() << QVariant();
			int k = 0;
			for (int end2 = first_list.count(); k < end2; ++k)
				if (second_m_list.at(0).toString() == first_list.at(k).toList().at(0).toString())
				{
					tmp_list = first_list.at(k).toList().at(1).toList();
					tmp_list2 = first_list.at(k).toList();
					break;
				}
			for (int j = 0, end3 = second_devices_list.count(); j < end3; ++j)
				tmp_list << QVariant(second_devices_list.at(j).toList());

							
			tmp_list2[1] = QVariant(tmp_list);
							
			(k != first_list.count()) ? first_list[k] = tmp_list2 : first_list << tmp_list2;
		}
	}
	CATCH_EXCEPTION("ServerController::mergeModulesList()");
}

void ServerController::RemoteCallsrv(QString name, QVariantList args, int& res)
{
	try
	{
		Trace T(QString("ServerController::RemoteCallsrv name %1 args %2").arg(name).arg(instruments::variantListToString(args)).toStdString());
		QString time;
		mon->timeStamp(time);
		QString show_values = instruments::variantListToString(args);
		T << "Start with" << name.toStdString() << " " << show_values.toStdString() << " " << res << std::endl;
		LOGSMODEL::Instance().addProtocol(QString("%1 Выполняется директива %2(%3) на Сервере1").arg(time).arg(name).arg(show_values));
		auto tmp_arr = XMLReader::Instance().getCommands();
		auto itr = std::find_if(tmp_arr.begin(), tmp_arr.end(), [name](const ComDataForEval& cdfe){return (cdfe.getName() == name);});
		if(itr !=tmp_arr.end())
			res = srv_data_map[SRV1]->getObj()->dynamicCall((*itr).getHead().toAscii(), args).toInt();
		else
			res = 1;
		T << "finish call" << std::endl;
		mon->timeStamp(time);
		T << "time stamp" << time.toStdString() << std::endl;
		instruments::makeProtocolMessage(QString("%1 %2(%3)").arg(time).arg(name).arg(show_values), res);
	}
	CATCH_EXCEPTION("ServerController::RemoteCallsrv()");
}

void ServerController::RemoteCallsrv2(QString name, QVariantList args, int& res)
{
	try
	{
		Trace T(QString("ServerController::RemoteCallsrv2 name %1 args %2").arg(name).arg(instruments::variantListToString(args)).toStdString());
		QString time;
		mon->timeStamp(time);
		QString show_values = instruments::variantListToString(args);
		T << "Start with" << name.toStdString() << " " << show_values.toStdString() << " " << res << std::endl;
		LOGSMODEL::Instance().addProtocol(QString("%1 Выполняется директива %2(%3) на Сервере2").arg(time).arg(name).arg(show_values));
		auto tmp_arr = XMLReader::Instance().getCommands();
		auto itr = std::find_if(tmp_arr.begin(), tmp_arr.end(), [name](const ComDataForEval& cdfe){return (cdfe.getName() == name);});
		if(itr !=tmp_arr.end())
			res = srv_data_map[SRV2]->getObj()->dynamicCall((*itr).getHead().toAscii(), args).toInt();
		else
			res = 1;
		T << "finish call" << std::endl;
		mon->timeStamp(time);
		T << "time stamp" << time.toStdString() << std::endl;
		instruments::makeProtocolMessage(QString("%1 %2(%3)").arg(time).arg(name).arg(show_values), res);
	}
	CATCH_EXCEPTION("ServerController::RemoteCallsrv2()");
}

bool ServerController::connect_to_servers()
{
	try
	{
		Trace T("ServerController::connect_to_servers");
		ask_code=-1;

		if(!connect_mon())
			return false;
		bool ok = true;
		LOGSMODEL::Instance().statusChangeToFile(getTimeMark(ok));
		if(!ok)
			return false;

		QMetaObject::invokeMethod(&LOGSMODEL::Instance(), "setImageText", Qt::DirectConnection, Q_ARG(QString, " Подключение к серверу №1..."));
		connect_srv(SRV1);

		if(ask_code == QDialog::Rejected)
			return false;
		if(ask_code != 2)
		{
			QMetaObject::invokeMethod(&LOGSMODEL::Instance(), "setImageText", Qt::DirectConnection, Q_ARG(QString, " Подключение к серверу №2..."));
			ask_code = -1;
			connect_srv(SRV2);
		}
		if(ask_code == QDialog::Rejected)
			return false;
		/* 
			* Между QAxServer и QAxObject можно передавать только ссылки, а между разнмыи потоками только указатели.
			* Т. к. окна создаются в потоке графики, сигналы на их создание нужно передать в другой поток, поэтому создан промежуточный объект slotObject
			* Он принимает сигналы от QAxObject и перенаправляет их в поток графики в ITCObject с помощью QMetaObject::invokeMethod
			*/
		comapp1Lib::MApplication* srv =static_cast<comapp1Lib::MApplication*>(srv_data_map[SRV1]->getObj().get());		
		comapp2Lib::MApplication* srv2 = static_cast<comapp2Lib::MApplication*>(srv_data_map[SRV2]->getObj().get());	
		if(srv->isNull())
		{
			QString msg = "Сервер не доступен. Работа только с локальной базой данных.";
			LOGSMODEL::Instance().addProtocol(msg);
			if(!LOGSMODEL::Instance().isConsoleMode())//Если графический режим запускаем базу
				LOGSMODEL::Instance().Init(QStringList());
		}
		else
		{
			QMetaObject::invokeMethod(&LOGSMODEL::Instance(), "setImageText", Qt::DirectConnection, Q_ARG(QString, " Подключение к серверу №3..."));
			ask_code = -1;
			connect_srv(SRV3);
	
			if(ask_code == QDialog::Rejected)
				return false;

			comapp3Lib::MApplication* srv3 = static_cast<comapp3Lib::MApplication*>(srv_data_map[SRV3]->getObj().get());		
			if(!srv3->isNull())
			{
				connectIbep();
				//connect(srv3, SIGNAL(changeIbepStatus(QString, QString, bool)),	&ITCObject::Instance(), SLOT(changeIbep(QString, QString, bool)));
				srv_data_map[SRV3]->generateDocs();
				connect(srv3, SIGNAL(emitRemoteCall(QString, QVariantList)), this, SLOT(RemoteCallFromSrv3(QString, QVariantList)), Qt::DirectConnection);
			}

			QMetaObject::invokeMethod(&LOGSMODEL::Instance(), "setImageText", Qt::DirectConnection, Q_ARG(QString," Подключение к базе данных..."));
			connect(srv, SIGNAL(emitRemoteCall(QString, QVariantList, int&)),		 this, SLOT(RemoteCallsrv2(QString, QVariantList, int&)), Qt::DirectConnection);
						
			//instruments::makeConnectsToServer(srv.get(),&ITCObject::Instance());
			QString tmp_time = "";
			mon->timeStamp(tmp_time);
			LOGSMODEL::Instance().statusChangeToFile(tmp_time);
						
			srv_data_map[SRV1]->generateDocs();
						
			if(!LOGSMODEL::Instance().isConsoleMode())
			{	
				//slot_obj->connectToServers(srv.get());
				//Передача IP клиента серверу для репликации БД
				static_cast<comapp1Lib::MApplication*>(srv)->add_client_IP(LOGSMODEL::Instance().getDBAddress());
				connect(srv, SIGNAL(client_list_updated(QStringList)), &LOGSMODEL::Instance(), SLOT(reconfigRS(QStringList)));
	
				LOGSMODEL::Instance().Init(srv->get_client_IP_list());

				//false - если только пользователь подтвердил выход из программы, при ошибке подключения к монитору
			}
			else
				connect(srv, SIGNAL(emitAskReconnect(QString, int&)), &ITCObject::Instance(), SLOT(trap(QString, int&)), Qt::DirectConnection);

			//Спросить о дальнийших действиях у пользователя, при отсутствии подключения к монитору
			if(!srv->connect_to_monitor())
				return false;

			//Спросить о дальнийших действиях у пользователя, при отсутствии подключения к монитору
			if(!srv2->isNull() && !srv2->connect_to_monitor())
				return false;


			QMetaObject::invokeMethod(&LOGSMODEL::Instance(), "setImageText", Qt::DirectConnection, Q_ARG(QString," Подключение к РМ МБК07..."));

			//Спросить о дальнийших действиях у пользователя, при отсутствии подключения к серверу МБК07
			if(!srv->connect_mbk07())
				return false;

			QVariantList first_list = srv->Modules();
			ITCObject::Instance().setModules(first_list);
			ITCObject::Instance().setOptModules(first_list);
			ITCObject::Instance().setDepModules(first_list);
		}
					
		if(!srv->isNull() && !srv2->isNull())
		{
			//slot_obj->connectToServers(srv2.get());
			//instruments::makeConnectsToServer(srv2.get(), &ITCObject::Instance());

			connect(srv2, SIGNAL(emitRemoteCall(QString, QVariantList, int&)), this,		SLOT(RemoteCallsrv(QString, QVariantList, int&)), Qt::DirectConnection);
	
			srv_data_map[SRV2]->generateDocs();

			QVariantList first_list = ITCObject::Instance().getModulesAsVariantList(); //устройства от 1-го
			QVariantList second_list = srv2->Modules();//устройства от 2-го
						
			mergeModulesList(first_list, second_list);

			ITCObject::Instance().setModules(first_list);
			ITCObject::Instance().setOptModules(first_list);
			ITCObject::Instance().setDepModules(first_list);
		}

		ITCObject::Instance().acceptConnectionToServer(!srv->isNull());
		return true;
	}
	CATCH_EXCEPTION("ServerController::connect_to_servers()");
	return false;
}

void ServerController::test_modules()
{		
	try
	{
		Trace T("ServerController::test_modules");
		comapp2Lib::MApplication* srv2 = static_cast<comapp2Lib::MApplication*>(srv_data_map[SRV2]->getObj().get());	
		static_cast<comapp1Lib::MApplication*>(srv_data_map[SRV1]->getObj().get())->TestModules(ITCObject::Instance().getOptModules());
		if(!srv2->isNull())
			srv2->TestModules(ITCObject::Instance().getOptModules());
	}
	catch(...)
	{
		LOGSMODEL::Instance().addProtocol("Ошибка тестирования оборудования");
		QMessageBox::critical(0,"Ошибка","Ошибка тестирования оборудования");
	}
}

void ServerController::set_dep_modules()
{
	try
	{
		Trace T("ServerController::set_dep_modules");
		comapp2Lib::MApplication* srv2 = static_cast<comapp2Lib::MApplication*>(srv_data_map[SRV2]->getObj().get());	
		static_cast<comapp1Lib::MApplication*>(srv_data_map[SRV1]->getObj().get())->SetDepModules(ITCObject::Instance().getDepModules());
		if (!srv2->isNull())
			srv2->SetDepModules(ITCObject::Instance().getDepModules());
	}
	CATCH_EXCEPTION("ServerController::set_dep_modules()");
}

void ServerController::reconfig_modules()
{
	try
	{	
		Trace T("ServerController::reconfig_modules");
		comapp2Lib::MApplication* srv2 = static_cast<comapp2Lib::MApplication*>(srv_data_map[SRV2]->getObj().get());	
		static_cast<comapp1Lib::MApplication*>(srv_data_map[SRV1]->getObj().get())->ReconfigModules(ITCObject::Instance().getReconfigModules());
		if (!srv2->isNull())
			srv2->ReconfigModules(ITCObject::Instance().getReconfigModules());
	}
	CATCH_EXCEPTION("ServerController::reconfig_modules()");
}

void ServerController::query_modules_status()
{
	try
	{	
		Trace T("ServerController::query_modules_status");
		comapp2Lib::MApplication* srv2 = static_cast<comapp2Lib::MApplication*>(srv_data_map[SRV2]->getObj().get());	
		static_cast<comapp1Lib::MApplication*>(srv_data_map[SRV1]->getObj().get())->getStatus();
		if(!srv2->isNull())
			srv2->getStatus();
	}
	CATCH_EXCEPTION("ServerController::query_modules_status()");
}

void ServerController::update_modules_list()
{
	try
	{
		Trace T("ServerController::update_modules_list");
		QVariantList first_list = static_cast<comapp1Lib::MApplication*>(srv_data_map[SRV1]->getObj().get())->Modules();
		comapp2Lib::MApplication* srv2 = static_cast<comapp2Lib::MApplication*>(srv_data_map[SRV2]->getObj().get());
		if(!srv2->isNull())
		{
			QVariantList second_list = srv2->Modules();
			mergeModulesList(first_list, second_list);
		}
		ITCObject::Instance().setModules(first_list);
		SetEvent(ITCObject::Instance().updateModules);
	}
	CATCH_EXCEPTION("ServerController::update_modules_list()");
}

void ServerController::disconnect_servers()
{
	try
	{
		Trace T("ServerController::disconnect_servers");
		comapp1Lib::MApplication* srv =static_cast<comapp1Lib::MApplication*>(srv_data_map[SRV1]->getObj().get());
		disconnect(srv, SIGNAL(client_list_updated(QStringList)), &LOGSMODEL::Instance(), SLOT(reconfigRS(QStringList)));
		srv->remove_client_IP(LOGSMODEL::Instance().getDBAddress());
	}
	CATCH_EXCEPTION("ServerController::disconnect_servers()");
}

void ServerController::stopWorking()
{
	Trace T("ServerController::stopWorking");
	QMetaObject::invokeMethod(srv_data_map[SRV1]->getObj().get(), "stopWorking");
}

void ServerController::connectIbep()
{
	connect(srv_data_map[SRV3]->getObj().get(), SIGNAL(changeIbepStatus(QString, QString, bool)),	&ITCObject::Instance(), SLOT(changeIbep(QString, QString, bool)));
}

void ServerController::disconnectIbep()
{
	disconnect(srv_data_map[SRV3]->getObj().get(), SIGNAL(changeIbepStatus(QString, QString, bool)),	&ITCObject::Instance(), SLOT(changeIbep(QString, QString, bool)));
}

void ServerController::RemoteCallFromSrv3(QString name, QVariantList args)
{
	int res = 1;
	Trace T(QString("ServerController::RemoteCallsrv name %1 args %2").arg(name).arg(instruments::variantListToString(args)).toStdString());
	QString time;
	mon->timeStamp(time);
	QString show_values = instruments::variantListToString(args);
	T << "Start with" << name.toStdString() << " " << show_values.toStdString() << " " << res << std::endl;
	LOGSMODEL::Instance().addProtocol(QString("%1 Выполняется директива %2(%3) на Сервере1").arg(time).arg(name).arg(show_values));
	auto tmp_arr = XMLReader::Instance().getCommands();
	auto itr = std::find_if(tmp_arr.begin(), tmp_arr.end(), [name](const ComDataForEval& cdfe){return (cdfe.getName() == name);});
	if(itr !=tmp_arr.end())
		res = srv_data_map[SRV1]->getObj()->dynamicCall((*itr).getHead().toAscii(), args).toInt();

	T << "finish call" << std::endl;
	mon->timeStamp(time);
	T << "time stamp" << time.toStdString() << std::endl;
	instruments::makeProtocolMessage(QString("%1 %2(%3)").arg(time).arg(name).arg(show_values), res);
	srv_data_map[SRV3]->getObj()->dynamicCall("kpiRes(int)", QVariantList() << res);
}