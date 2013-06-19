#include "../xmlreader/myxmlreader.h"
#include "itc_object.h"
#include "srvcontroller.h"

ServerController::ServerController(const ClientOptions* options, QObject* parent) : op(options), QObject(parent), monitor_connection_lost(false)
{
	slot_obj = std::shared_ptr<slotObject>(new slotObject());

	mon = std::shared_ptr<commonLib::MonAppl>(new commonLib::MonAppl);
	srv = std::shared_ptr<comapp1Lib::MApplication>(new comapp1Lib::MApplication);
	srv2 = std::shared_ptr<comapp2Lib::MApplication>(new comapp2Lib::MApplication);
	MCA_LIB = LoadLibrary(QString(QCoreApplication::applicationDirPath() + "/MCAPUOP.dll").toStdWString().c_str());
}

ServerController::~ServerController()
{
	try
	{
		if(MCA_LIB != NULL)
		{
			typedef DWORD (*MCADisconnect)();
			MCADisconnect mca_disc = (MCADisconnect)GetProcAddress(MCA_LIB, "Disconnect");
			int res = 1;
			if(mca_disc != NULL)
				res = mca_disc();
			if(res)
				LOGSMODEL::Instance().addProtocol("Произошла ошибка при попытке разорвать соединение с ЦВК");
			FreeLibrary(MCA_LIB);
		}
	}
	CATCH_EXCEPTION("ServerController::~ServerController()");
}

QAxObject* ServerController::getServerContainsDirective(QString header, QString name, bool is_property)
{
	try
	{
		bool found1 = !srv->isNull() && srv_doc.contains(is_property ? QString("object->property(\"%1\")").arg(header) : header);
		bool found2 = !srv2->isNull() && srv2_doc.contains(is_property ? QString("object->property(\"%1\")").arg(header) : header);
		if(found1 && found2)
		{
			QString msg_head = QString(is_property ? "Свойство %1 обнаружено" : "Директива %1 обнаружена").arg(name);
			LOGSMODEL::Instance().addProtocol(msg_head + " в ОБОИХ серверах!!!! Проверьте конфигурацию серверов");
			ITCObject::Instance().writeRes(1);
			return NULL;
		}
		if(!found1 && !found2)
		{
			QString msg_head = QString(is_property ? "Свойство %1 не найдено" : "Директива %1 не найдена").arg(name);
			LOGSMODEL::Instance().addProtocol(msg_head + ". Проверьте конфигурацию серверов");
			ITCObject::Instance().writeRes(1);
			return NULL;
		}
		Servers srv_num = found1 ? SRV1 : SRV2;
		bool is_new = false;
		if(IsSrvAlive(srv_num, getSrvConnectStr(srv_num), is_new))
		{
			if(is_new)
				QMetaObject::invokeMethod(&ITCObject::Instance(), "updateSrvParams", Qt::DirectConnection);

			return found1 ? (QAxObject*)srv.get() : (QAxObject*)srv2.get();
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
				mon->timeStamp(tmp_time);
				if((!srv->isNull() && !srv->connect_to_monitor()) || (!srv2->isNull() && !srv2->connect_to_monitor()))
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
		QString con_str = getSrvConnectStr(srv_num);


		
		QAxObject* cur_srv = reset_srv(srv_num);
		
		#ifdef FAST_CONNECT_SERVER
			cur_srv->setControl(con_str);
		#else
		if (!ITCObject::Instance().readServerConnectParam(srv_num).isEmpty() || cur_srv->dynamicCall("is_alive()", QVariant()).isNull())
				cur_srv->setControl(con_str);
		#endif
		bool tmp = false;
		signals_srv(srv_num);
		return IsSrvAlive(srv_num, con_str, tmp);
	}
	CATCH_EXCEPTION("ServerController::connect_srv()");
	return false;
}

bool ServerController::IsSrvAlive(Servers srv_num, QString con_str, bool& is_new)
{
	bool is_alive = false;
	is_new = false;
	QAxObject* cur_srv = ((srv_num == SRV1) ? (QAxObject*)srv.get() : (QAxObject*)srv2.get());
	is_alive = cur_srv->dynamicCall("is_alive()", QVariant()).isValid();
	//Пытаемся подключиться к серверу
	//////////////////////////////////////////////////////////////////
	while(!is_alive)
	{
		is_new = true;
		if(LOGSMODEL::Instance().isConsoleMode())//Если режим из консоли продолжаем без подключения
		{
			LOGSMODEL::Instance().strToTestFile((srv_num == SRV1) ? "Первый сервер недоступен" : "Второй сервер недоступен");
			ask_code = 2;
			break;
		}
		QMetaObject::invokeMethod(&ITCObject::Instance(),"askReconnect",Qt::DirectConnection,Q_ARG(int*, &ask_code),Q_ARG(QString, ((srv_num == SRV1) ? "сервером" : "вторым сервером")));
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

		cur_srv = reset_srv(srv_num);
		cur_srv->setControl(con_str);
		is_alive = !cur_srv->dynamicCall("is_alive()", QVariant()).isNull();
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
		return CON_SUCCESS;
	}
	CATCH_EXCEPTION("ServerController::connect_mon()");
	return false;
}

void ServerController::signals_srv(Servers srv_num)
{
	try
	{
		QObject* srv_obj = (srv_num == SRV1) ? static_cast<QObject*>(srv.get()) : static_cast<QObject*>(srv2.get());
	
		connect(srv_obj, SIGNAL(QueryOption(QString, int&)),				  slot_obj.get(), SLOT(queryOption(QString, int&)), Qt::DirectConnection);
		connect(srv_obj, SIGNAL(emitRemoteCall(QString, QVariantList, int&)), this,			  SLOT(RemoteCallsrv(QString, QVariantList, int&)), Qt::DirectConnection);
		connect(srv_obj, SIGNAL(NPKError(int, QString)),					  this,			  SIGNAL(NPKError(int, QString)), Qt::DirectConnection);
		instruments::makeConnectsToServer(srv_obj, &ITCObject::Instance());
	}
	CATCH_EXCEPTION("ServerController::signals_srv()");
}

QAxObject* ServerController::reset_srv(Servers srv_num)
{
	try
	{
		QAxObject* ret_srv;
		if (srv_num == SRV1)
		{
			srv.reset();
			srv = std::shared_ptr<comapp1Lib::MApplication>(new comapp1Lib::MApplication);
			ret_srv = static_cast<QAxObject*>(srv.get());
		}
		else
		{
			srv2.reset();
			srv2 = std::shared_ptr<comapp2Lib::MApplication>(new comapp2Lib::MApplication);
			ret_srv = static_cast<QAxObject*>(srv2.get());
		}
		return ret_srv;
	}
	CATCH_EXCEPTION("ServerController::reset_srv()");
	return 0;
}

void ServerController::mergeModulesList(QVariantList& first_list, QVariantList second_list)
{
	try
	{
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
		Trace T("ServerController::RemoteCallsrv");
		QString time;
		mon->timeStamp(time);
		QString show_values = instruments::variantListToString(args);
		T << "Start with" << name.toStdString() << " " << show_values.toStdString() << " " << res << std::endl;
		LOGSMODEL::Instance().addProtocol(QString("%1 Выполняется директива %2(%3) на Сервере1").arg(time).arg(name).arg(show_values));
		res = srv->dynamicCall(XMLReader::Instance().getCommands().value(name).toAscii(),args).toInt();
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
		Trace T("ServerController::RemoteCallsrv2");
		QString time;
		mon->timeStamp(time);
		QString show_values = instruments::variantListToString(args);
		T << "Start with" << name.toStdString() << " " << show_values.toStdString() << " " << res << std::endl;
		LOGSMODEL::Instance().addProtocol(QString("%1 Выполняется директива %2(%3) на Сервере2").arg(time).arg(name).arg(show_values));
		res = srv2->dynamicCall(XMLReader::Instance().getCommands().value(name).toAscii(),args).toInt();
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
		typedef DWORD (*MCAConnect)(char*, WORD);
		MCAConnect mca_connect = (MCAConnect)GetProcAddress(MCA_LIB, "Connect");
		if(mca_connect != NULL)
		{
			ask_code = 1;
			QMetaObject::invokeMethod(&LOGSMODEL::Instance(), "setImageText", Qt::DirectConnection, Q_ARG(QString," Подключение к ЦВК..."));
			while((ask_code == 1))//по 0 и 2 выходим 
			{
				ask_code = mca_connect(op->get(ClientOptions::MCA_CVK_IP).toString().toLocal8Bit().data(), short(op->get(ClientOptions::MCA_CVK_PORT).toUInt()));
				if(ask_code)
				{
					ask_code = 1;//если вдруг код ошибки равен 2(код 2 по умолчанию это отказ пользователя продолжать работать)
					QMetaObject::invokeMethod(&ITCObject::Instance(),"askReconnect",Qt::DirectConnection,Q_ARG(int*, &ask_code), Q_ARG(QString, "ЦВК"));
					WaitForSingleObject(ITCObject::Instance().connectToServer, INFINITE);
					if(ask_code == QDialog::Rejected)
						return false;
				}
			}
		}
		else
			LOGSMODEL::Instance().addProtocol("Ошибка подключения к ЦВК, нулевой указатель на функцию подключения изх библиотеки");
		if(!connect_mon())
			return false;

		bool ok = true;
		LOGSMODEL::Instance().statusChangeToFile(getTimeMark(ok));
		if(!ok)
			return false;

		QMetaObject::invokeMethod(&LOGSMODEL::Instance(), "setImageText", Qt::DirectConnection, Q_ARG(QString," Подключение к первому серверу..."));
		connect_srv(SRV1);

		if(ask_code == QDialog::Rejected)
			return false;
		if(ask_code != 2)
		{
			QMetaObject::invokeMethod(&LOGSMODEL::Instance(), "setImageText", Qt::DirectConnection, Q_ARG(QString," Подключение ко второму серверу..."));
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
					
		if(srv->isNull())
		{
			QString msg = "Сервер не доступен. Работа только с локальной базой данных.";
			LOGSMODEL::Instance().addProtocol(msg);
			if(!LOGSMODEL::Instance().isConsoleMode())//Если графический режим запускаем базу
				LOGSMODEL::Instance().Init(QStringList());
		}
		else
		{
			QMetaObject::invokeMethod(&LOGSMODEL::Instance(), "setImageText", Qt::DirectConnection, Q_ARG(QString," Подключение к базе данных..."));
			QCoreApplication::processEvents();
			connect(srv.get(), SIGNAL(emitRemoteCall(QString, QVariantList, int&)),		 this, SLOT(RemoteCallsrv2(QString, QVariantList, int&)), Qt::DirectConnection);
						
			//instruments::makeConnectsToServer(srv.get(),&ITCObject::Instance());
			QString tmp_time = "";
			mon->timeStamp(tmp_time);
			LOGSMODEL::Instance().statusChangeToFile(tmp_time);
						
			srv_doc = srv->generateDocumentation();
						
			if(!LOGSMODEL::Instance().isConsoleMode())
			{	
				//slot_obj->connectToServers(srv.get());
				//Передача IP клиента серверу для репликации БД
				srv->add_client_IP(LOGSMODEL::Instance().getDBAddress());
				connect(srv.get(), SIGNAL(client_list_updated(QStringList)), &LOGSMODEL::Instance(), SLOT(reconfigRS(QStringList)));
	
				LOGSMODEL::Instance().Init(srv->get_client_IP_list());

				//false - если только пользователь подтвердил выход из программы, при ошибке подключения к монитору
			}
			else
				connect(srv.get(), SIGNAL(emitAskReconnect(QString, int&)), &ITCObject::Instance(), SLOT(trap(QString, int&)), Qt::DirectConnection);

			//Спросить о дальнийших действиях у пользователя, при отсутствии подключения к монитору
			if(!srv->connect_to_monitor())
				return false;

			//Спросить о дальнийших действиях у пользователя, при отсутствии подключения к монитору
			if(!srv2->isNull() && !srv2->connect_to_monitor())
				return false;


			QMetaObject::invokeMethod(&LOGSMODEL::Instance(), "setImageText", Qt::DirectConnection, Q_ARG(QString," Подключение к РМ МБК07..."));
			QCoreApplication::processEvents();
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

			connect(srv2.get(), SIGNAL(emitRemoteCall(QString, QVariantList, int&)), this,		SLOT(RemoteCallsrv(QString, QVariantList, int&)), Qt::DirectConnection);
	
			srv2_doc = srv2->generateDocumentation();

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
		srv->TestModules(ITCObject::Instance().getOptModules());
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
		srv->SetDepModules(ITCObject::Instance().getDepModules());
		if (!srv2->isNull())
			srv2->SetDepModules(ITCObject::Instance().getDepModules());
	}
	CATCH_EXCEPTION("ServerController::set_dep_modules()");
}

void ServerController::reconfig_modules()
{
	try
	{
		srv->ReconfigModules(ITCObject::Instance().getReconfigModules());
		if (!srv2->isNull())
			srv2->ReconfigModules(ITCObject::Instance().getReconfigModules());
	}
	CATCH_EXCEPTION("ServerController::reconfig_modules()");
}

void ServerController::query_modules_status()
{
	try
	{
		srv->getStatus();
		if(!srv2->isNull())
			srv2->getStatus();
	}
	CATCH_EXCEPTION("ServerController::query_modules_status()");
}

void ServerController::update_modules_list()
{
	try
	{
		QVariantList first_list = srv->Modules();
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
		disconnect(srv.get(), SIGNAL(client_list_updated(QStringList)), &LOGSMODEL::Instance(), SLOT(reconfigRS(QStringList)));
		srv->remove_client_IP(LOGSMODEL::Instance().getDBAddress());
	}
	CATCH_EXCEPTION("ServerController::disconnect_servers()");
}

void ServerController::stopWorking()
{
	QMetaObject::invokeMethod(srv.get(), "stopWorking");
}

QString ServerController::getSrvConnectStr(Servers srv_num)
{
	return QString("%1%2").arg(ITCObject::Instance().readServerConnectParam(static_cast<Servers>(srv_num)))
										.arg((srv_num == SRV1)? "{b50a71db-c4a7-4551-8d14-49983566afee}" : "{3158df8d-954e-407f-a6ab-ae135f387102}");

}



