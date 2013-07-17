
#include "srvcontroller.h"
#include "itc_object.h"
#include "../xmlreader/myxmlreader.h"

ServerController::ServerController(const ClientOptions* options, QObject* parent) : op(options), QObject(parent), monitor_connection_lost(false)
{
	slot_obj = std::shared_ptr<slotObject>(new slotObject());

	add_srv_map.insert("MON", MON);
	add_srv_map.insert("MBK07", MBK07);

	addMainServers();
	addAdditionalServers();
}

void ServerController::addMainServers()
{
	QList<int> ret_list;
	QString tmp_str = op->get(ClientOptions::MAIN_SERVERS).toString();
	QStringList tmp_srv_list = tmp_str.split(",");
	foreach(QString srv_num, tmp_srv_list)
	{
		bool ok = false;
		int num = srv_num.toInt(&ok);
		ok ? addSrv(num - 1) : LOGSMODEL::Instance().addProtocol("Ошибка: неправильный номер сервера в файле настроек");
	}
}

void ServerController::addAdditionalServers()
{
	QString tmp_str = op->get(ClientOptions::ADDITIONAL_SERVERS).toString();
	QStringList tmp_srv_list = tmp_str.split(",");
	foreach(QString srv_name, tmp_srv_list)
	{
		srv_name = srv_name.trimmed();
		if(add_srv_map.contains(srv_name))
			add_srvs.push_back(add_srv_map.value(srv_name));
	}
}

QAxObject* ServerController::getNewSrvObj(int srv_num)
{
	QAxObject* ret_srv = 0;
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
	};
	return ret_srv;
}

void ServerController::addSrv(int srv_num)
{
	QString con_str = "";
	switch(srv_num)
	{
		case SRV1 :	con_str = "{b50a71db-c4a7-4551-8d14-49983566afee}"; break;
		case SRV2 :	con_str = "{3158df8d-954e-407f-a6ab-ae135f387102}"; break;
		case SRV3 :	con_str = "{91451CB3-370D-4F9E-A559-F76D67A6B990}"; break;
		default:
			return LOGSMODEL::Instance().addProtocol("Неизвестный индекс сервера!");
	};
	srv_data_map.insert(Servers(srv_num), new SrvData(ITCObject::Instance().readServerConnectParam(Servers(srv_num)) + con_str, getNewSrvObj(srv_num)));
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
	if(!add_srvs.contains(MON))
	{
		LOGSMODEL::Instance().addProtocol("Используется локальное время.\nМонитор не выбран в списке подключаемых серверов");
		monitor_connection_lost = true;
	}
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
				mon->timeStamp(tmp_time);
				if(srv_data_map.contains(SRV1))
				{
					QAxObject* srv = srv_data_map[SRV1]->getObj().get();
					if(!srv->isNull() && !static_cast<comapp1Lib::MApplication*>(srv)->connect_to_monitor())
						continue_work = false;
				}
				if(srv_data_map.contains(SRV2))
				{
					QAxObject* srv2 = srv_data_map[SRV2]->getObj().get();
				
					if(!srv2->isNull() && !static_cast<comapp2Lib::MApplication*>(srv2)->connect_to_monitor())
						continue_work = false;
				}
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
		if(!srv_data_map.contains(srv_num))
			return false;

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

		if(!cur_srv->isNull())
			srv_data_map[srv_num]->generateDocs();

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

	if(!srv_data_map.contains(srv_num))
			return false;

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
		srv->setControl(con_str);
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
		connect(srvObj, SIGNAL(emitAskReconnect(QString, int&)), slot_obj.get(), SLOT(askReconnect(QString, int&)), Qt::DirectConnection);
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
		if(!srv_data_map.contains(srv_num))
			return 0;

		Trace T(QString("ServerController::reset_srv srv_num %1").arg(srv_num).toStdString());
		QAxObject* ret_srv = getNewSrvObj(srv_num);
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

void ServerController::RemoteCallsrv(QString name, QVariantList args, int& res, Servers srv_num)
{
	try
	{
		Trace T(QString("ServerController::RemoteCallsrv%1 name %2 args %3").arg(srv_num + 1).arg(name).arg(instruments::variantListToString(args)).toStdString());
		QString time;
		mon->timeStamp(time);
		QString show_values = instruments::variantListToString(args);
		T << "Start with" << name.toStdString() << " " << show_values.toStdString() << " " << res << std::endl;
		LOGSMODEL::Instance().addProtocol(QString("%1 Выполняется директива %2(%3) на Сервере%4").arg(time).arg(name).arg(show_values).arg(srv_num + 1));
		auto tmp_arr = XMLReader::Instance().getCommands();
		auto itr = std::find_if(tmp_arr.begin(), tmp_arr.end(), [name](const ComDataForEval& cdfe){return (cdfe.getName() == name);});
		if(itr != tmp_arr.end())
			res = srv_data_map[srv_num]->getObj()->dynamicCall((*itr).getHead().toAscii(), args).toInt();
		else
		{
			res = 1;
			LOGSMODEL::Instance().addProtocol("Ошибка: неизвестная директива " + name);
		}
		T << "finish call" << std::endl;
		mon->timeStamp(time);
		T << "time stamp" << time.toStdString() << std::endl;
		instruments::makeProtocolMessage(QString("%1 %2(%3)").arg(time).arg(name).arg(show_values), res);
	}
	CATCH_EXCEPTION("ServerController::RemoteCallsrv()");
}

void ServerController::RemoteCallsrv1(QString name, QVariantList args, int& res)
{
	RemoteCallsrv(name, args, res, SRV1);
}

void ServerController::RemoteCallsrv2(QString name, QVariantList args, int& res)
{
	RemoteCallsrv(name, args, res, SRV2);
}

bool ServerController::connect_to_servers()
{
	try
	{
		Trace T("ServerController::connect_to_servers");
		ask_code=-1;

		if(add_srvs.contains(MON) && !connect_mon())
			return false;

		bool ok = true;
		LOGSMODEL::Instance().statusChangeToFile(getTimeMark(ok));
		if(!ok)
			return false;

		QAxObject *srv = NULL, *srv2 = NULL, *srv3 = NULL;

		////Сервер №1
		if(srv_data_map.contains(SRV1))
		{
			QMetaObject::invokeMethod(&LOGSMODEL::Instance(), "setImageText", Qt::DirectConnection, Q_ARG(QString, " Подключение к серверу №1..."));
			connect_srv(SRV1);
			srv = srv_data_map[SRV1]->getObj().get();

			if(srv->isNull())
			{
				QString msg = "Сервер не доступен. Работа только с локальной базой данных.";
				LOGSMODEL::Instance().addProtocol(msg);
				if(!LOGSMODEL::Instance().isConsoleMode())//Если графический режим запускаем базу
					LOGSMODEL::Instance().Init(QStringList());

				ITCObject::Instance().acceptConnectionToServer(false);
				return true;
			}

			connect(srv, SIGNAL(emitRemoteCall(QString, QVariantList, int&)),		 this, SLOT(RemoteCallsrv2(QString, QVariantList, int&)), Qt::DirectConnection);
			
			/*QString tmp_time = "";
			mon->timeStamp(tmp_time);
			LOGSMODEL::Instance().statusChangeToFile(tmp_time);*/
			
			if(add_srvs.contains(MON))
			{
				QMetaObject::invokeMethod(&LOGSMODEL::Instance(), "setImageText", Qt::DirectConnection, Q_ARG(QString, " Подключение сервера №1 к монитору..."));
				//Спросить о дальнийших действиях у пользователя, при отсутствии подключения к монитору
				if(!srv->dynamicCall("connect_to_monitor()").toBool())
					return false; 
				
			}
	
		}
		if(ask_code == QDialog::Rejected)
			return false;

		////Сервер №2
		if(ask_code != 2 && srv_data_map.contains(SRV2))
		{
			QMetaObject::invokeMethod(&LOGSMODEL::Instance(), "setImageText", Qt::DirectConnection, Q_ARG(QString, " Подключение к серверу №2..."));
			ask_code = -1;
			connect_srv(SRV2);
			srv2 = srv_data_map[SRV2]->getObj().get();
			if(!srv2->isNull())
			{
				if(add_srvs.contains(MON))
				{
					QMetaObject::invokeMethod(&LOGSMODEL::Instance(), "setImageText", Qt::DirectConnection, Q_ARG(QString, " Подключение сервера №2 к монитору..."));
					//Спросить о дальнийших действиях у пользователя, при отсутствии подключения к монитору 
					if(!srv2->dynamicCall("connect_to_monitor()").toBool())
						return false;
				}
				connect(srv2, SIGNAL(emitRemoteCall(QString, QVariantList, int&)), this, SLOT(RemoteCallsrv1(QString, QVariantList, int&)), Qt::DirectConnection);
			}
		}
		if(ask_code == QDialog::Rejected)
			return false;

		////Сервер №3
		if(ask_code != 2 && srv_data_map.contains(SRV3))
		{
			QMetaObject::invokeMethod(&LOGSMODEL::Instance(), "setImageText", Qt::DirectConnection, Q_ARG(QString, " Подключение к серверу №3..."));
			ask_code = -1;
			connect_srv(SRV3);
			srv3 = srv_data_map[SRV3]->getObj().get();	
			
			connectIbep();

			if(!srv3->isNull())
				connect(srv3, SIGNAL(emitRemoteCall(QString, QVariantList, int&)), this, SLOT(RemoteCallsrv1(QString, QVariantList, int&)), Qt::DirectConnection);
		}
		/* 
			* Между QAxServer и QAxObject можно передавать только ссылки, а между разнмыи потоками только указатели.
			* Т. к. окна создаются в потоке графики, сигналы на их создание нужно передать в другой поток, поэтому создан промежуточный объект slotObject
			* Он принимает сигналы от QAxObject и перенаправляет их в поток графики в ITCObject с помощью QMetaObject::invokeMethod
			*/

		////База Данных
		if(!LOGSMODEL::Instance().isConsoleMode() && srv_data_map.contains(SRV1))
		{	
			//Передача IP клиента серверу для репликации БД
			QMetaObject::invokeMethod(&LOGSMODEL::Instance(), "setImageText", Qt::DirectConnection, Q_ARG(QString," Подключение к базе данных..."));
			srv->dynamicCall("add_client_IP(QString)", QVariantList() << LOGSMODEL::Instance().getDBAddress());
			connect(srv, SIGNAL(client_list_updated(QStringList)), &LOGSMODEL::Instance(), SLOT(reconfigRS(QStringList)));
			LOGSMODEL::Instance().Init(srv->dynamicCall("get_client_IP_list()").toStringList());
		}
		else
			connect(srv, SIGNAL(emitAskReconnect(QString, int&)), &ITCObject::Instance(), SLOT(trap(QString, int&)), Qt::DirectConnection);

		////МБК07
		if(add_srvs.contains(MBK07) && srv_data_map.contains(SRV1))
		{
			QMetaObject::invokeMethod(&LOGSMODEL::Instance(), "setImageText", Qt::DirectConnection, Q_ARG(QString," Подключение к РМ МБК07..."));//Спросить о дальнийших действиях у пользователя, при отсутствии подключения к серверу МБК07
			if(!srv->dynamicCall("connect_mbk07()").toBool())
				return false;
		}
		///Формирование списка устройств
		QMetaObject::invokeMethod(&LOGSMODEL::Instance(), "setImageText", Qt::DirectConnection, Q_ARG(QString," Формирование списка устройств"));
		QVariantList first_list = srv->dynamicCall("Modules").toList();

		if(srv2 && !srv2->isNull())
		{
			QVariantList second_list = srv2->dynamicCall("Modules").toList();//устройства от 2-го
			mergeModulesList(first_list, second_list);
		}
		ITCObject::Instance().setModules(first_list);
		ITCObject::Instance().setOptModules(first_list);
		ITCObject::Instance().setDepModules(first_list);
		QMetaObject::invokeMethod(&LOGSMODEL::Instance(), "setImageText", Qt::DirectConnection, Q_ARG(QString," Завершение операции подключения к серверам"));
		ITCObject::Instance().acceptConnectionToServer(true);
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