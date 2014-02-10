
#include "srvcontroller.h"
#include "itc_object.h"
#include "../xmlreader/myxmlreader.h"

ServerController::ServerController(const ClientOptions* options, QObject* parent) 
	: op(options), QObject(parent), monitor_connection_lost(false), receive_npk(true)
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
	if(tmp_str.isEmpty())
		return;
	QStringList tmp_srv_list = tmp_str.remove('[').remove(']').split(",");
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
	QStringList tmp_srv_list = tmp_str.remove('[').remove(']').split(",");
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
		case SRV4:
			ret_srv = static_cast<QAxObject*>(new bto_srv::MApplication);
		case SRV5:
			ret_srv = static_cast<QAxObject*>(new kpa_mch2Lib::MApplication);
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
		case SRV4 :	con_str = "{f9a1dba0-c063-40ea-ad42-b106cb450d57}"; break;
		case SRV5 :	con_str = "{064c00c3-4c62-434d-887d-654dbc3e5e93}"; break;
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

QAxObject* ServerController::getServerContainsDirective(QString header, QString name, int& srv_num, bool is_property)
{
	try
	{
		Trace T(QString("ServerController::getServerContainsDirective header %1 name %2 is_property %3")
			.arg(header).arg(name).arg(is_property).toStdString());
		int srv_contains_dir = 0;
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
			if(add_srvs.contains(MON) && !mon->isNull() && mon.get()->generateDocumentation().contains(is_property ? QString("object->property(\"%1\")").arg(header) : header))
					return static_cast<QAxObject*>(mon.get());

			QString msg_head = QString(is_property ? "Свойство %1 не найдено" : "Директива %1 не найдена").arg(name);
			LOGSMODEL::Instance().addProtocol(msg_head + ". Проверьте конфигурацию серверов");
			ITCObject::Instance().writeRes(1);
			return NULL;
		}

		bool is_new = false;
		SrvData* srv_data = srv_data_map[Servers(srv_num)];
		if(IsSrvAlive(Servers(srv_num), srv_data->getObj().get(), srv_data->getAddr(), is_new))
		{
			if((srv_num != ServerController::SRV3) && is_new)
				QMetaObject::invokeMethod(&ITCObject::Instance(), "updateSrvParams", Qt::DirectConnection);

			return srv_data->getObj().get();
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
					if(!srv->isNull() && !srv->dynamicCall("connect_to_monitor()").toBool())
						continue_work = false;
				}
				if(srv_data_map.contains(SRV2))
				{
					QAxObject* srv2 = srv_data_map[SRV2]->getObj().get();
				
					if(!srv2->isNull() && !srv2->dynamicCall("connect_to_monitor()").toBool())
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


bool ServerController::connect_srv(Servers srv_num, bool with_check)
{
	try
	{
		Trace T(QString("ServerController::connect_srv srv_num %1")	.arg(srv_num).toStdString());
		if(!srv_data_map.contains(srv_num))
			return false;

		QString con_str = srv_data_map[srv_num]->getAddr();
		QAxObject* cur_srv = reset_srv(srv_num);
		
		bool test = false;
		#ifdef FAST_CONNECT_SERVER
			test = cur_srv->setControl(con_str);
		#else
		if (!ITCObject::Instance().readServerConnectParam(srv_num).isEmpty() || cur_srv->dynamicCall("is_alive()", QVariant()).isNull())
				cur_srv->setControl(con_str);
		#endif
		
		signals_srv(cur_srv);
		connectSrvToAnother(srv_num, cur_srv);
		if(!cur_srv->isNull())
		{
			srv_data_map[srv_num]->generateDocs();
			switch(srv_num)
			{
				case SRV1:
				case SRV2:
				{
					if(add_srvs.contains(MON) && !cur_srv->dynamicCall("connect_to_monitor()").toBool())
					{
						ask_code = 0;
						return false;
					}
				}
				break;
				case SRV3:
				{
					connect(cur_srv, SIGNAL(changeIbepStatus(double, double, double, int, int)), &ITCObject::Instance(), SIGNAL(changeIbep(double, double, double, int, int)));
				}
			};
		}
		bool tmp = false;
		return with_check ? IsSrvAlive(srv_num, cur_srv, con_str, tmp) : true;
	}
	CATCH_EXCEPTION("ServerController::connect_srv()");
	return false;
}

void ServerController::connectSrvToAnother(Servers srv_num, QAxObject* srv)
{
	switch(srv_num)
	{
		case SRV1 :
			//connect(srv, SIGNAL(сallAnotherSrvFunction(QString, QVariantList)), this, SLOT(сallAnotherSrvFunction(QString, QVariantList)));
		case SRV2 :
			connect(srv, SIGNAL(emitRemoteCall(QString, QVariantList, int&)), this, SLOT(RemoteCallsrv(QString, QVariantList, int&)), Qt::DirectConnection);
		break;
		case SRV3 :
		{
			QAxObject* obj = getSrvByNum(SRV1);
			if(obj)
			{
				connect(obj, SIGNAL(startReceiveFrames(int, QString, QString)), srv, SLOT(startReceiveFrames(int, QString, QString)));
				connect(obj, SIGNAL(stopReceiveFrames(int&)), srv, SLOT(stopReceiveFrames(int&)), Qt::DirectConnection);
				connect(srv, SIGNAL(finishReceiveFrames(QStringList)), obj, SLOT(receiveFrames(QStringList)));
			}
			//connect(srv, SIGNAL(сallAnotherSrvFunction(QString, QVariantList)), this, SLOT(сallAnotherSrvFunction(QString, QVariantList)));
			connect(srv, SIGNAL(emitSendKPI(QString, QVariantList)), this, SLOT(SendKPISrv3(QString, QVariantList)), Qt::DirectConnection);
			connect(srv, SIGNAL(needFrameData(QVariant&, QVariantList)),  this, SLOT(getFrameData(QVariant&, QVariantList)), Qt::DirectConnection);
		}
		break;
	}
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
		//Спросить о дальнийших действиях у пользователя, при отсутствии подключения к серверу
		QMetaObject::invokeMethod(&ITCObject::Instance()," askReconnect", Qt::DirectConnection,Q_ARG(int*, &ask_code), Q_ARG(QString, QString("сервером №%1").arg(srv_num+1)));
		WaitForSingleObject(ITCObject::Instance().connectToServer, INFINITE);
		

		if(ask_code == QDialog::Accepted)
		{
			if(connect_srv(srv_num, false))
			{
				srv = srv_data_map[srv_num]->getObj().get();
				is_alive = !srv->dynamicCall("is_alive()", QVariant()).isNull();
			}
		}
		else//Прекратить работу или продолжить без подключения к серверу
		{
			if(ask_code == QDialog::Rejected)
				qApp->quit();

			break;
		}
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
		connect(mon.get(), SIGNAL(toProtocolList(QVariantList)), &LOGSMODEL::Instance(), SLOT(protocolFromMonitor(QVariantList)), Qt::DirectConnection);
		connect(mon.get(), SIGNAL(keepClientAlive(int&)), this, SLOT(keepClientAlive(int&)), Qt::DirectConnection);
		connect(mon.get(), SIGNAL(OnboardTimeTick(int, QDateTime)), &ITCObject::Instance(), SIGNAL(updateBVandUTC(int, QDateTime)), Qt::DirectConnection);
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
		if(receive_npk)
			connect(srvObj, SIGNAL(NPKError(int, QString)), this, SIGNAL(NPKError(int, QString)), Qt::DirectConnection);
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
		//std::shared_ptr<QAxObject> obj = tmp->getObj();
		tmp->setObj(ret_srv);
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
			QVariantList tmp_module;
			int k = 0;
			int end2 = first_list.count();
			for(; k < end2; ++k)
				if (second_m_list.at(0).toString() == first_list.at(k).toList().at(0).toString())
					break;
			if(k == end2)
				first_list << QVariant(second_m_list);
			else
				for (int j = 0, end3 = second_devices_list.count(); j < end3; ++j)
				{
					//int device_count = first_list.at(k).toList().at(1).toList().count();
					//QString device_name = second_devices_list.at(j).toList().at(0).toString();
					QVariantList top_list = first_list[k].toList();
					QVariantList bottom_list = top_list[1].toList();
					bottom_list << QVariant(second_devices_list.at(j));
					top_list[1] = QVariant(bottom_list);
					first_list[k] = QVariant(top_list);
				}
		}
	}
	CATCH_EXCEPTION("ServerController::mergeModulesList()");
}

void ServerController::RemoteCallsrv(QString name, QVariantList args, int& res/*, Servers srv_num*/)
{
	try
	{
		Trace T(QString("ServerController::RemoteCallsrv name %1 args %2").arg(name).arg(instruments::variantListToString(args)).toStdString());
		QString time;
		mon->timeStamp(time);
		QString show_values = instruments::variantListToString(args);
		T << "Start with" << name.toStdString() << " " << show_values.toStdString() << " " << res << std::endl;
		
		auto tmp_arr = XMLReader::Instance().getCommands();
		

		auto itr = std::find_if(tmp_arr.begin(), tmp_arr.end(), [name](const ComDataForEval& cdfe){return (cdfe.getName() == name);});
		if(itr != tmp_arr.end())
		{
					
			int srv_num = 0;
			QAxObject* obj = getServerContainsDirective(itr->getHead(), name, srv_num);
			if(obj)
			{
				LOGSMODEL::Instance().addProtocol(QString("%1 Выполняется директива %2(%3) на Сервере%4").arg(time).arg(name).arg(show_values).arg(srv_num + 1));
				res = obj->dynamicCall((*itr).getHead().toAscii(), args).toInt();
			}
			else
			{
				LOGSMODEL::Instance().addProtocol(QString("Ошибка: сервер №%1 не выбран в текущей конфигурации").arg(srv_num + 1));
				res = 1;
			}
		}
		else
		{
			LOGSMODEL::Instance().addProtocol("Ошибка: директива не найдена" + name);
			res = 1;
		}

		T << "finish call" << std::endl;
		mon->timeStamp(time);
		T << "time stamp" << time.toStdString() << std::endl;
		instruments::makeProtocolMessage(QString("%1 %2(%3)").arg(time).arg(name).arg(show_values), res);
	}
	CATCH_EXCEPTION("ServerController::RemoteCallsrv()");
}


bool ServerController::connect_to_servers()
{
	try
	{
        class
		{

		public:
			bool operator()(ServerController* srv_contr, Servers srv_num, QString desc, int& ask_code)
			{
				////Сервер №1
				if(srv_contr->srv_data_map.contains(srv_num))
				{
					QMetaObject::invokeMethod(&LOGSMODEL::Instance(), "setImageText", Qt::DirectConnection, Q_ARG(QString, desc));
					srv_contr->connect_srv(srv_num);
				}
				if(ask_code == QDialog::Rejected)
					return false;

				return true;
			}
		} con_to_srv;

		Trace T("ServerController::connect_to_servers");
		ask_code=-1;

		if(add_srvs.contains(MON))
		{
			QMetaObject::invokeMethod(&LOGSMODEL::Instance(), "setImageText", Qt::DirectConnection, Q_ARG(QString, " Подключение к монитору..."));
			if(!connect_mon())
				return false;
		}

		bool ok = true;
		LOGSMODEL::Instance().statusChangeToFile(getTimeMark(ok));
		if(!ok)
			return false;

		QAxObject *srv = NULL, *srv2 = NULL, *srv5 = NULL;

		if(ask_code == QDialog::Rejected)
			return false;

		if(!con_to_srv(this, SRV1, " Подключение к серверу №1...", ask_code))
			return false;

		if(!con_to_srv(this, SRV2, " Подключение к серверу №2...", ask_code))
			return false;

		if(!con_to_srv(this, SRV3, " Подключение к серверу №3...", ask_code))
			return false;

		if(!con_to_srv(this, SRV4, " Подключение к серверу БТО...", ask_code))
			return false;

		if(!con_to_srv(this, SRV5, " Подключение к серверу КПА-МЧ...", ask_code))
			return false;
		/* 
			* Между QAxServer и QAxObject можно передавать только ссылки, а между разнмыи потоками только указатели.
			* Т. к. окна создаются в потоке графики, сигналы на их создание нужно передать в другой поток, поэтому создан промежуточный объект slotObject
			* Он принимает сигналы от QAxObject и перенаправляет их в поток графики в ITCObject с помощью QMetaObject::invokeMethod
			*/
		if(srv_data_map.contains(SRV1))
			srv = srv_data_map[SRV1]->getObj().get();	
		////База Данных
		if(!LOGSMODEL::Instance().isConsoleMode())
				connect(srv, SIGNAL(emitAskReconnect(QString, int&)), &ITCObject::Instance(), SLOT(trap(QString, int&)), Qt::DirectConnection);

		////МБК07
		if(add_srvs.contains(MBK07) && srv_data_map.contains(SRV1))
		{
			QMetaObject::invokeMethod(&LOGSMODEL::Instance(), "setImageText", Qt::DirectConnection, Q_ARG(QString," Подключение к РМ МБК07..."));//Спросить о дальнийших действиях у пользователя, при отсутствии подключения к серверу МБК07
			srv->dynamicCall("connect_mbk07()").toBool();
		}

		if(srv_data_map.contains(SRV2))
			srv2 = srv_data_map[SRV2]->getObj().get();
		///Формирование списка устройств
		QMetaObject::invokeMethod(&LOGSMODEL::Instance(), "setImageText", Qt::DirectConnection, Q_ARG(QString," Формирование списка устройств"));
		QVariantList first_list = getSrvModules(SRV1);

		if(srv2 && !srv2->isNull())
		{
			QVariantList second_list = getSrvModules(SRV2);
			if(first_list.isEmpty()) 
				first_list = second_list;
			else
				mergeModulesList(first_list, second_list);
		}

		if(srv_data_map.contains(SRV2))
			QAxObject srv5 = srv_data_map[SRV2]->getObj().get();

		if(srv5 && !srv5->isNull())
		{
			QVariantList second_list = getSrvModules(SRV5);
			if(first_list.isEmpty()) 
				first_list = second_list;
			else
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
		testSrvModules(SRV1);
		testSrvModules(SRV2);
		testSrvModules(SRV4);
		testSrvModules(SRV5);
	}
	CATCH_EXCEPTION("ServerController::test_modules()");
}


void ServerController::testSrvModules(Servers srv_num)
{
	try
	{
		Trace T(QString("try test srv modules srv %1").arg(srv_num + 1).toStdString());
		if(srv_data_map.contains(srv_num))
		{
			T << "test_modules" << std::endl;
			QAxObject* srv = srv_data_map[srv_num]->getObj().get();
			if(!srv->isNull())
				srv->dynamicCall("TestModules(QVariantList)", QVariantList() << QVariant(ITCObject::Instance().getOptModules()));
		}
	}
	CATCH_EXCEPTION("ServerController::testSrvModules()");
}

void ServerController::set_dep_modules()
{
	try
	{
		Trace T("set_dep_modules");
		setDepModulesToSrv(SRV1);
		setDepModulesToSrv(SRV2);
	}
	CATCH_EXCEPTION("ServerController::set_dep_modules()");
}


void ServerController::setDepModulesToSrv(Servers srv_num)
{
	try
	{
		Trace T(QString("try set_dep_modules srv %1").arg(srv_num + 1).toStdString());
		if(srv_data_map.contains(srv_num))
		{
			T << "set dep modules" << std::endl;
			QAxObject* srv = srv_data_map[srv_num]->getObj().get();
			if(!srv->isNull())
				srv->dynamicCall("SetDepModules(QVariantList)", QVariantList() << QVariant(ITCObject::Instance().getDepModules()));
		}
	}
	CATCH_EXCEPTION("ServerController::setDepModulesToSrv()");
}

void ServerController::reconfig_modules()
{
	try
	{	
		Trace T("ServerController::reconfig_modules");
		reconfigModulesToSrv(SRV1);
		reconfigModulesToSrv(SRV2);
		reconfigModulesToSrv(SRV4);
		reconfigModulesToSrv(SRV5);
	}
	CATCH_EXCEPTION("ServerController::reconfig_modules()");
}


void ServerController::reconfigModulesToSrv(Servers srv_num)
{
	try
	{
		Trace T(QString("try reconfig_modules srv %1").arg(srv_num + 1).toStdString());
		if(srv_data_map.contains(srv_num))
		{
			T << "reconfig modules" << std::endl;
			QAxObject* srv = srv_data_map[srv_num]->getObj().get();
			if(!srv->isNull())
				srv->dynamicCall("ReconfigModules(QVariantList)", QVariantList() << QVariant(ITCObject::Instance().getReconfigModules()));
		}
	}
	CATCH_EXCEPTION("ServerController::reconfigModulesToSrv()");
}


void ServerController::query_modules_status()
{
	try
	{	
		Trace T("ServerController::query_modules_status");
		queryModulesStatusFromSrv(SRV1);
		queryModulesStatusFromSrv(SRV2);
		queryModulesStatusFromSrv(SRV4);
		queryModulesStatusFromSrv(SRV5);
	}
	CATCH_EXCEPTION("ServerController::query_modules_status()");
}

void ServerController::queryModulesStatusFromSrv(Servers srv_num)
{
	try
	{
		Trace T(QString("try get modules status srv %1").arg(srv_num + 1).toStdString());
		if(srv_data_map.contains(srv_num))
		{
			T << "getmStatus" << std::endl;
			QAxObject* srv = srv_data_map[srv_num]->getObj().get();
			if(!srv->isNull())
				srv->dynamicCall("getStatus()", QVariantList());
		}
	}
	CATCH_EXCEPTION("ServerController::queryModulesStatusFromSrv()");
}

void ServerController::update_modules_list()
{
	try
	{
		Trace T("ServerController::update_modules_list");
		QVariantList first_list = getSrvModules(SRV1);
		QVariantList second_list = getSrvModules(SRV2);
		QVariantList third_list = getSrvModules(SRV4);
		if(!second_list.isEmpty())
			mergeModulesList(first_list, second_list);
		if(!third_list.isEmpty())
			mergeModulesList(first_list, third_list);
		ITCObject::Instance().setModules(first_list);
		SetEvent(ITCObject::Instance().updateModules);
	}
	CATCH_EXCEPTION("ServerController::update_modules_list()");
}

QVariantList ServerController::getSrvModules(Servers srv_num)
{
	try
	{
		Trace T(QString("try get server modules srv %1").arg(srv_num + 1).toStdString());
		if(srv_data_map.contains(srv_num))
		{
			T << "get server modules" << std::endl;
			QAxObject* srv = srv_data_map[srv_num]->getObj().get();
			if(!srv->isNull())
				return srv->dynamicCall("Modules()", QVariantList()).toList();
		}
	}
	CATCH_EXCEPTION("ServerController::getSrvModules()");
	return QVariantList();
}


void ServerController::SendKPISrv3(QString name, QVariantList args)
{
	try
	{
		Trace T(QString("ServerController::RemoteCallFromSrv3 name %2 args %3").arg(name).arg(instruments::variantListToString(args)).toStdString());
		QString time;
		mon->timeStamp(time);
		QString show_values = instruments::variantListToString(args);
		T << "Start with" << name.toStdString() << " " << show_values.toStdString() << std::endl;
		LOGSMODEL::Instance().addProtocol(QString("%1 Выполняется директива %2(%3) на Сервере 1").arg(time).arg(name).arg(show_values));
		auto tmp_arr = XMLReader::Instance().getCommands();
		int res = 1;
		if(srv_data_map.contains(SRV1))
		{
			if(srv_data_map.contains(SRV1))
			{
					auto itr = std::find_if(tmp_arr.begin(), tmp_arr.end(), [name](const ComDataForEval& cdfe){return (cdfe.getName() == name);});
					if(itr != tmp_arr.end())
						res = srv_data_map[SRV1]->getObj()->dynamicCall((*itr).getHead().toAscii(), args).toInt();
					else
					{
						LOGSMODEL::Instance().addProtocol("Ошибка: неизвестная директива " + name);
						res = 1;
					}
			}
		}
		else
			LOGSMODEL::Instance().addProtocol("Ошибка: сервер №1 не выбран в текущей конфигурации");

		T << "finish call" << std::endl;
		mon->timeStamp(time);
		T << "time stamp" << time.toStdString() << std::endl;
		instruments::makeProtocolMessage(QString("%1 %2(%3)").arg(time).arg(name).arg(show_values), res);
		srv_data_map[SRV3]->getObj()->dynamicCall("kpiRes(int)", QVariantList() << res);

	}
	CATCH_EXCEPTION("ServerController::RemoteCallsrv()");
}


QAxObject* ServerController::getSrvByNum(Servers srv_num)
{
	if(!srv_data_map.contains(srv_num))
		return 0;

	return srv_data_map.value(srv_num)->getObj().get();
}

void ServerController::disconnectNPK()
{
	Trace T("ServerController::disconnectNPK");
	disconnect(this, SIGNAL(NPKError(int, QString)));
	receive_npk = false;
}

void ServerController::connectNPK()
{
	disconnectNPK();

	Trace T("ServerController::connectNPK");
	for(auto itr(srv_data_map.begin()), end(srv_data_map.end()); itr != end; ++itr)
		connect(itr.value()->getObj().get(), SIGNAL(NPKError(int, QString)), this, SIGNAL(NPKError(int, QString)), Qt::DirectConnection);
	receive_npk = true;
}

bool ServerController::serversHas(const QString& directive)
{
	for(auto itr(srv_data_map.begin()), end(srv_data_map.end()); itr != end; ++itr)
		if((*itr)->containsDirective(directive, false))
			return true;
	
	return false;
}

void ServerController::getFrameData(QVariant& ret_val, QString data_type_str)
{
	if(!srv_data_map.contains(SRV1))
		return;

	ret_val = srv_data_map[SRV1]->getObj()->dynamicCall("getLastFrameData(QString)", QVariantList() << data_type_str);
}

/*
void ServerController::сallAnotherSrvFunction(QString name, QVariantList args)
{
	try
	{
		auto tmp_arr = XMLReader::Instance().getCommands();
		
		auto itr = std::find_if(tmp_arr.begin(), tmp_arr.end(), [name](const ComDataForEval& cdfe){return (cdfe.getName() == name);});
		if(itr != tmp_arr.end())
		{
					
		int srv_num = 0;

		int srv_contains_dir = 0;
		for(auto itr(srv_data_map.begin()), end(srv_data_map.end()); itr != end; ++itr)
			if((*itr)->containsDirective(name, false))
			{
				srv_num = itr.key();
				++srv_contains_dir;
			}

		if((srv_contains_dir > 1) || !srv_contains_dir)
			return;
	

		SrvData* srv_data = srv_data_map[Servers(srv_num)];
		QAxObject* obj = srv_data->getObj().get();

		if(obj)
			obj->dynamicCall((*itr).getHead().toAscii(), args).toInt();
	
	}
	CATCH_EXCEPTION("ServerController::сallAnotherSrvFunction()");
}
*/
