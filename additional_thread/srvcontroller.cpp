#include "srvcontroller.h"
#include "itc_object.h"
#include "../xmlreader/myxmlreader.h"
#include "../logs/logs_model.h"

ServerController::ServerController(const ClientOptions* options, QObject* parent) 
	: op(options), QObject(parent), receive_npk(true), monitor_connect_res(false)
{
	slot_obj = std::shared_ptr<slotObject>(new slotObject());

	add_srv_map.insert("MON", MON);
	add_srv_map.insert("MBK07", MBK07);

	addMainServers();
	addAdditionalServers();

	connect(&LOGSMODEL::Instance(), SIGNAL(needReconnectToMonitor()), this, SLOT(reconnectToMonitor()));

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
//
//QAxObject* ServerController::getNewSrvObj(int srv_num)
//{
//	QAxObject* ret_srv = 0;
//	switch(srv_num)
//	{
//		case SRV1:
//			ret_srv = static_cast<QAxObject*>(new comapp1Lib::MApplication);
//		break;
//		case SRV2:
//			ret_srv = static_cast<QAxObject*>(new comapp2Lib::MApplication);
//		break;
//		case SRV3:
//			ret_srv = static_cast<QAxObject*>(new comappFrameLib::MApplication);
//		break;
//		case SRV5:
//			ret_srv = static_cast<QAxObject*>(new kpa_mch2Lib::MApplication);
//		break;
//	};
//	return ret_srv;
//}

void ServerController::addSrv(int srv_num)
{

	std::shared_ptr<RPC_SLOT_Thread> slot_thr;
	std::shared_ptr<RPC_SIGNAL_Thread> signal_thr;
	switch(srv_num)
	{
		case SRV1 :	
			{
				slot_thr = std::shared_ptr<RPC_SLOT_Thread>(new RPC_comapp1_SLOT_Thread());
				signal_thr = std::shared_ptr<RPC_SIGNAL_Thread>(new RPC_comapp1_SIGNAL_Thread());
				break;
			}
		case SRV2 :
			{
				slot_thr = std::shared_ptr<RPC_SLOT_Thread>(new RPC_comapp2_SLOT_Thread());
				signal_thr = std::shared_ptr<RPC_SIGNAL_Thread>(new RPC_comapp2_SIGNAL_Thread());
				break;
			}
		case SRV3 :
			{
				slot_thr = std::shared_ptr<RPC_SLOT_Thread>(new RPC_comappFrame_SLOT_Thread());
				signal_thr = std::shared_ptr<RPC_SIGNAL_Thread>(new RPC_comappFrame_SIGNAL_Thread());
				break;
			}
		case SRV5 :
			{
				slot_thr = std::shared_ptr<RPC_SLOT_Thread>(new RPC_kpa_mch2_SLOT_Thread());
				signal_thr = std::shared_ptr<RPC_SIGNAL_Thread>(new RPC_kpa_mch2_SIGNAL_Thread());
				break;
			}
    case SRV6 :
            {
                slot_thr = std::shared_ptr<RPC_SLOT_Thread>(new RPC_mbk04_SLOT_Thread());
                signal_thr = std::shared_ptr<RPC_SIGNAL_Thread>(new RPC_mbk04_SIGNAL_Thread());
                break;
            }
    case SRV7 :
            {
                slot_thr = std::shared_ptr<RPC_SLOT_Thread>(new RPC_bkoi1_SLOT_Thread());
                signal_thr = std::shared_ptr<RPC_SIGNAL_Thread>(new RPC_bkoi1_SIGNAL_Thread());
                break;
            }
    case SRV8 :
            {
                slot_thr = std::shared_ptr<RPC_SLOT_Thread>(new RPC_bkoi2_SLOT_Thread());
                signal_thr = std::shared_ptr<RPC_SIGNAL_Thread>(new RPC_bkoi2_SIGNAL_Thread());
                break;
            }
	case SRV9:
	{
				 slot_thr = std::shared_ptr<RPC_SLOT_Thread>(new RPC_bkoi3_SLOT_Thread());
				 signal_thr = std::shared_ptr<RPC_SIGNAL_Thread>(new RPC_bkoi3_SIGNAL_Thread());
				 break;
	}
	case SRV10:
	{
				 slot_thr = std::shared_ptr<RPC_SLOT_Thread>(new RPC_kpa_mch1_SLOT_Thread());
				 signal_thr = std::shared_ptr<RPC_SIGNAL_Thread>(new RPC_kpa_mch1_SIGNAL_Thread());
				 break;
	}
	case SRV11:
	{
				 slot_thr = std::shared_ptr<RPC_SLOT_Thread>(new RPC_test1003srv_SLOT_Thread());
				 signal_thr = std::shared_ptr<RPC_SIGNAL_Thread>(new RPC_test1003srv_SIGNAL_Thread());
				 break;
	}
	case SRV12:
	{
				  slot_thr = std::shared_ptr<RPC_SLOT_Thread>(new RPC_pk_sep_SLOT_Thread());
				  signal_thr = std::shared_ptr<RPC_SIGNAL_Thread>(new RPC_pk_sep_SIGNAL_Thread());
				  break;
	}
	case SRV13:
	{
		slot_thr = std::shared_ptr<RPC_SLOT_Thread>(new RPC_mbk02_SLOT_Thread());
		signal_thr = std::shared_ptr<RPC_SIGNAL_Thread>(new RPC_mbk02_SIGNAL_Thread());
		break;
	}
	case SRV14:
	{
		slot_thr = std::shared_ptr<RPC_SLOT_Thread>(new RPC_asn_server_SLOT_Thread());
		signal_thr = std::shared_ptr<RPC_SIGNAL_Thread>(new RPC_asn_server_SIGNAL_Thread());
		break;
	}
	case SRV15:
	{
		slot_thr = std::shared_ptr<RPC_SLOT_Thread>(new RPC_kprdm_server_SLOT_Thread());
		signal_thr = std::shared_ptr<RPC_SIGNAL_Thread>(new RPC_kprdm_server_SIGNAL_Thread());
		break;
	}
		default:
			return LOGSMODEL::Instance().addProtocol("Неизвестный индекс сервера!");
	};
	slot_thr->set_connection_params(ITCObject::Instance().readServerConnectAddr(Servers(srv_num)), ITCObject::Instance().readServerConnectSlotPort(Servers(srv_num)));
	connect(slot_thr.get(), SIGNAL(thr_error(QAbstractSocket::SocketError)), this, SLOT(thr_err_slot(QAbstractSocket::SocketError)));
	signal_thr->set_connection_params(ITCObject::Instance().readServerConnectAddr(Servers(srv_num)), ITCObject::Instance().readServerConnectSignalPort(Servers(srv_num)));
	connect(signal_thr.get(), SIGNAL(thr_error(QAbstractSocket::SocketError)), this, SLOT(thr_err_slot(QAbstractSocket::SocketError)));
	srv_data_map.insert(Servers(srv_num), new SrvData(slot_thr, signal_thr));
}

void ServerController::thr_err_slot(QAbstractSocket::SocketError _err)
{
	bool tmp;
	for(auto itr(srv_data_map.begin()), end(srv_data_map.end()); itr != end; ++itr)
		IsSrvAlive(itr.key(), itr.value()->getSLOTObj().get(), tmp);
}
ServerController::~ServerController()
{
	for(auto itr(srv_data_map.begin()), end(srv_data_map.end()); itr != end; ++itr)
			delete *itr;
}

RPC_SLOT_Object* ServerController::getServerContainsDirective(const QString& header, const QString& name, int& srv_num, bool is_property)
{
	try
	{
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
			return NULL;

		bool is_new = false;
		SrvData* srv_data = srv_data_map[Servers(srv_num)];
		return srv_data->getSLOTObj().get();
		//if(IsSrvAlive(Servers(srv_num), srv_data->getObj().get(), srv_data->getAddr(), is_new))
		//{
		//	if((srv_num != ServerController::SRV3) && is_new)
		//		QMetaObject::invokeMethod(&ITCObject::Instance(), "updateSrvParams", Qt::DirectConnection);

		//	return srv_data->getObj().get();
		//}
		//else
		//	return NULL;
	}
	CATCH_EXCEPTION("ServerController::getServerContainsDirective()");
	return NULL;
}


void ServerController::reconnectToMonitor()
{
	typedef ServerController::Servers srv_type;
	QVector<srv_type> srv_tmp_list = QVector<srv_type>() << SRV1 << SRV2 << SRV3;

	foreach(srv_type srv_num, srv_tmp_list)
	{
		if(srv_data_map.contains(srv_num))
		{
			RPC_SLOT_Object* srv = srv_data_map[srv_num]->getSLOTObj().get();
			if(srv->is_connected())
				srv->dynamic_call("connect_to_monitor()", QVariantList());
		}
	}
}


bool ServerController::connect_srv(Servers srv_num, bool with_check)
{
	try
	{
		//Trace T(QString("ServerController::connect_srv srv_num %1")	.arg(srv_num).toStdString());
		if(!srv_data_map.contains(srv_num))
			return false;

		//if (srv_num == SRV1)
		//{
		//	rpc_comapp1_slot.start();
		//	rpc_comapp1_signal.start();
		//	Sleep(1000);	
		//	instruments::makeConnectsToServer(rpc_comapp1_signal.get_obj(), &ITCObject::Instance());
		//	ITCObject::Instance().addServersDirectives(SRV1, get_rpc_client()->dynamic_call("QuerySlots()", QVariantList()).toString());
		//	Sleep(1000);
		//	//rpc_comapp1_slot.dynamic_call("connect_to_monitor()", QVariantList());
		//	return true;
		//}
		SrvData* cur_srv = srv_data_map[srv_num];
		if (cur_srv->connect_to_srv())
		{
			RPC_SIGNAL_Object* signal_obj = cur_srv->getSIGNALObj().get();
			signals_srv(signal_obj);
			connectSrvToAnother(srv_num);
			ITCObject::Instance().addServersDirectives(srv_num, srv_data_map[srv_num]->generateDocs());
			switch (srv_num)
			{
			case SRV1:
			{
				connect(signal_obj, SIGNAL(AbImitatorsListUpdate(QVariantList)), &ITCObject::Instance(), SIGNAL(AbImitatorsListUpdate(QVariantList)));
				connect(signal_obj, SIGNAL(changeIbepStatus(QString)), &ITCObject::Instance(), SIGNAL(changeIbep(QString)));
				connect(signal_obj, SIGNAL(hasNewTdData(QVariantList)), &ITCObject::Instance(), SLOT(hasnewtdata(QVariantList)));
				if (ITCObject::Instance().getBAOTempCtrlFlag())
					ITCObject::Instance().setBAOType(ITCObject::Instance().getBAOType());
				break;
			}
			case SRV2:
			{
				connect(signal_obj, SIGNAL(resistChanged(double, double, double, double)), &ITCObject::Instance(), SLOT(updateResist(double, double, double, double)));
				connect(signal_obj, SIGNAL(u_utechki_current(double, double)), &ITCObject::Instance(), SIGNAL(updateU(double, double)));
				connect(signal_obj, SIGNAL(resistMeasureErr()), &ITCObject::Instance(), SIGNAL(resistMeasureErr()));
				connect(signal_obj, SIGNAL(kp100_u(double)), &ITCObject::Instance(), SIGNAL(changeKP100(double)));
				if (srv_data_map.contains(SRV5))
					cur_srv->getSLOTObj()->dynamic_call("connect_kpa_mch()", QVariantList());
				
				break;
			}
			case SRV3:
			{
				connect(signal_obj, SIGNAL(toFrameLog(QString)), &ITCObject::Instance(), SIGNAL(addFrameLog(QString)));
				connect(&ITCObject::Instance(), SIGNAL(updateDefaultFramePath(QString)), cur_srv->getSLOTObj().get(), SLOT(setDefaultPath(QString)), Qt::DirectConnection);
				break;
			}
			case SRV7:
			{
				connect(signal_obj, SIGNAL(toLogsList(QVariantList)), &ITCObject::Instance(), SIGNAL(logsFromMonitor(QVariantList)), Qt::DirectConnection);
				break;
			}
			case SRV8:
			case SRV10:
			{
				connect(signal_obj, SIGNAL(changeSPStatus(QString)), &ITCObject::Instance(), SIGNAL(changeIbep(QString)));
				break;
			}
			case SRV5:
				break;
			case SRV14:
			{
				connect(signal_obj, SIGNAL(toProtocol(QString)), &LOGSMODEL::Instance(), SLOT(addProtocol(QString)), Qt::DirectConnection); // for ASN server
				break;
			}
			case SRV15:
			{
				connect(signal_obj, SIGNAL(toProtocol(QString)), &LOGSMODEL::Instance(), SLOT(addProtocol(QString)), Qt::DirectConnection); // for KPRDM server
				break;
			}
			};
			if (srv_num != SRV6)
			if (monitor_connect_res/*add_srvs.contains(MON) */&& !cur_srv->getSLOTObj()->dynamic_call("connect_to_monitor()", QVariantList()).toBool())
			{
				ask_code = 0;
				return false;
			}

		}
		bool tmp = false;
		return with_check ? IsSrvAlive(srv_num, cur_srv->getSLOTObj().get(), tmp) : true;
	}
	CATCH_EXCEPTION("ServerController::connect_srv()");
	return false;
}


void ServerController::connectSrvToAnother(Servers srv_num)
{
	connect(getSrvByNumSignal(srv_num), SIGNAL(emitRemoteCall(QString, QVariantList&, int&)), this, SLOT(RemoteCallsrv(QString, QVariantList&, int&)), Qt::DirectConnection);
	switch(srv_num)
	{
		case SRV1 :
		case SRV2 :
		break;
		case SRV3 :
		{

			if ((getSrvByNumSignal(SRV2) != NULL) && getSrvByNumSignal(SRV2)->is_connected())
				connect(getSrvByNumSignal(SRV2), SIGNAL(imitInfUpdated(QVariantList, int)),
				getSrvByNum(srv_num), SLOT(imitInfUpdate(QVariantList, int)), Qt::DirectConnection);
		}
		break;
	}
}

bool ServerController::IsSrvAlive(Servers srv_num, RPC_SLOT_Object* srv, bool& is_new)
{
	//Trace T(QString("ServerController::IsSrvAlive srv_num %1 con_str %2").arg(srv_num).arg(con_str).toStdString());
	//

	bool is_alive = false;
	is_new = false;

	if(!srv_data_map.contains(srv_num))
			return false;

	is_alive = srv->is_connected();
	//Пытаемся подключиться к серверу
	//////////////////////////////////////////////////////////////////
	while(!is_alive)
	{
		is_new = true;
		if(LOGSMODEL::Instance().isConsoleMode())//Если режим из консоли продолжаем без подключения
		{
			LOGSMODEL::Instance().strToTestFile(QString("сервер №%1 недоступен").arg(srv_num+1));
			ask_code = 2;
			break;
		}
		//Спросить о дальнийших действиях у пользователя, при отсутствии подключения к серверу
		QMetaObject::invokeMethod(&ITCObject::Instance()," askReconnect", 
			Qt::DirectConnection, Q_ARG(int*, &ask_code), Q_ARG(QString, QString("сервером №%1").arg(srv_num+1)), 
			Q_ARG(int, ask_reconnect::bfAll));
		WaitForSingleObject(ITCObject::Instance().connectToServer, INFINITE);
		

		if(ask_code == QDialog::Accepted)
		{
			if(connect_srv(srv_num, false))
			{
				srv = srv_data_map[srv_num]->getSLOTObj().get();
				is_alive = srv->is_connected();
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
	return true;
}

void ServerController::signals_srv(RPC_SIGNAL_Object* srvObj)
{
	try
	{
		//Trace T("ServerController::signals_srv");
		connect(srvObj, SIGNAL(emitAskReconnect(QString, int&)), slot_obj.get(), SLOT(askReconnect(QString, int&)), Qt::DirectConnection);
		connect(srvObj, SIGNAL(QueryOption(QString, int&)),				  slot_obj.get(), SLOT(queryOption(QString, int&)), Qt::DirectConnection);
		if(receive_npk)
			connect(srvObj, SIGNAL(NPKError(int, QString)), this, SIGNAL(NPKError(int, QString)), Qt::DirectConnection);
		instruments::makeConnectsToServer(srvObj, &ITCObject::Instance());
	}
	CATCH_EXCEPTION("ServerController::signals_srv()");
}

//QAxObject* ServerController::reset_srv(Servers srv_num)
//{
//	try
//	{
//		if(!srv_data_map.contains(srv_num))
//			return 0;
//
//		Trace T(QString("ServerController::reset_srv srv_num %1").arg(srv_num).toStdString());
//		QAxObject* ret_srv = getNewSrvObj(srv_num);
//		SrvData* tmp = srv_data_map[srv_num];
//		//std::shared_ptr<QAxObject> obj = tmp->getObj();
//		tmp->setObj(ret_srv);
//		return ret_srv;
//	}
//	CATCH_EXCEPTION("ServerController::reset_srv()");
//	return 0;
//}

void ServerController::mergeModulesList(QVariantList& first_list, QVariantList second_list)
{
	try
	{
		//Trace T("ServerController::mergeModulesList");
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
			{
				QStringList tmp_list = first_list[k].toList()[2].toStringList() << second_list.at(i).toList()[2].toStringList();
				QVariantList top_list = first_list[k].toList();
				top_list[2] = QVariant(tmp_list);
				QVariantList bottom_list = top_list[1].toList();
				for (int j = 0, end3 = second_devices_list.count(); j < end3; ++j)
				{
					//int device_count = first_list.at(k).toList().at(1).toList().count();
					//QString device_name = second_devices_list.at(j).toList().at(0).toString();
					bottom_list << QVariant(second_devices_list.at(j));
				}
				top_list[1] = QVariant(bottom_list);
				first_list[k] = QVariant(top_list);

			}
		}
	}
	CATCH_EXCEPTION("ServerController::mergeModulesList()");
}

void ServerController::RemoteCallsrv(QString name, QVariantList& args, int& res)
{
	try
	{
		//Trace T(QString("ServerController::RemoteCallsrv name %1 args %2").arg(name).arg(instruments::variantListToString(args)).toStdString());
		//mon->timeStamp(time);
		QString time = ITCObject::Instance().getServerTime();
		
		QString show_values = instruments::variantListToString(args);
		//T << "Start with" << name.toStdString() << " " << show_values.toStdString() << " " << res << std::endl;
		
		auto tmp_arr = XMLReader::Instance().getCommands();
                show_values.remove(0, 1);
                show_values.chop(1);


		auto itr = std::find_if(tmp_arr.begin(), tmp_arr.end(), [name](const ComDataForEval& cdfe){return (cdfe.getName() == name);});
		if(itr != tmp_arr.end())
		{
					
			int srv_num = 0;
			RPC_SLOT_Object* obj = getServerContainsDirective(itr->getHead(), name, srv_num);
			if(obj)
			{
				LOGSMODEL::Instance().addProtocol(QString("%1 Выполняется директива %2(%3) на Сервере%4").arg(time).arg(name).arg(show_values).arg(srv_num + 1));
				res = obj->dynamic_call((*itr).getHead(), args).toInt();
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
		time = ITCObject::Instance().getServerTime();
		instruments::makeProtocolMessage(QString("%1 %2(%3)").arg(time).arg(name).arg(show_values), res);
	}
	catch(...)
	{
		LOGSMODEL::Instance().addProtocol("Отладочная информация: неизвестное исключение в "\
											"ServerController::RemoteCallsrv()");
	}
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

		//Trace T("ServerController::connect_to_servers");
		ask_code=-1;

		if(add_srvs.contains(MON))
		{
			QMetaObject::invokeMethod(&LOGSMODEL::Instance(), "setImageText", Qt::DirectConnection, Q_ARG(QString, " Подключение к монитору..."));
			monitor_connect_res = LOGSMODEL::Instance().connectToMotinor();
			if(!monitor_connect_res)
				return false;

			/*if(!connect_mon())
				return false;*/
		}
		
		bool ok = true;
		if(!ok)
			return false;

		RPC_SLOT_Object *srv = NULL, *srv2 = NULL, *srv3 = NULL, *srv5 = NULL, *srv6 = NULL, *srv7 = NULL, *srv8 = NULL, *srv9 = NULL, *srv10 = NULL, *srv11 = NULL, *srv12 = NULL, *srv13 = NULL, *srv14 = NULL, *srv15 = NULL;

		if(ask_code == QDialog::Rejected)
			return false;

		if(!con_to_srv(this, SRV1, " Подключение к серверу №1...", ask_code))
			return false;

		if(!con_to_srv(this, SRV2, " Подключение к серверу №2...", ask_code))
			return false;

		if(!con_to_srv(this, SRV3, " Подключение к серверу №3...", ask_code))
			return false;

		if (!con_to_srv(this, SRV14, " Подключение к серверу КПА АСН-Е-М...", ask_code))
			return false;
		
		if (!con_to_srv(this, SRV15, " Подключение к серверу КПРД-М...", ask_code))
			return false;

		if(!con_to_srv(this, SRV5, " Подключение к серверу КПА-МЧ2...", ask_code))
			return false;

                if(!con_to_srv(this, SRV6, " Подключение к серверу РМ МБК04...", ask_code))
                        return false;

                if(!con_to_srv(this, SRV7, " Подключение к серверу КСОИ БКОИ №1...", ask_code))
                        return false;

                if(!con_to_srv(this, SRV8, " Подключение к серверу КСОИ БКОИ №2...", ask_code))
                        return false;

				if (!con_to_srv(this, SRV9, " Подключение к серверу КСОИ БКОИ №3...", ask_code))
					return false;
				if (!con_to_srv(this, SRV10, " Подключение к серверу КПА-МЧ1...", ask_code))
					return false;
				if (!con_to_srv(this, SRV11, " Подключение к серверу ТЕСТ1003...", ask_code))
					return false;
				if (!con_to_srv(this, SRV12, " Подключение к серверу ПК-СЭП...", ask_code))
					return false;
				if (!con_to_srv(this, SRV13, " Подключение к серверу РМ МБК02...", ask_code))
					return false;


		/* 
			* Между QAxServer и QAxObject можно передавать только ссылки, а между разнмыи потоками только указатели.
			* Т. к. окна создаются в потоке графики, сигналы на их создание нужно передать в другой поток, поэтому создан промежуточный объект slotObject
			* Он принимает сигналы от QAxObject и перенаправляет их в поток графики в ITCObject с помощью QMetaObject::invokeMethod
			*/
		if(srv_data_map.contains(SRV1))
			srv = srv_data_map[SRV1]->getSLOTObj().get();	
		////База Данных
		if(LOGSMODEL::Instance().isConsoleMode())
				connect(srv, SIGNAL(emitAskReconnect(QString, int&)), &ITCObject::Instance(), SLOT(trap(QString, int&)), Qt::DirectConnection);

		////МБК07
		if(add_srvs.contains(MBK07) && srv_data_map.contains(SRV1))
		{
			QMetaObject::invokeMethod(&LOGSMODEL::Instance(), "setImageText", Qt::DirectConnection, Q_ARG(QString," Подключение к РМ МБК07..."));//Спросить о дальнийших действиях у пользователя, при отсутствии подключения к серверу МБК07
			srv->dynamic_call("connect_mbk07()", QVariantList()).toBool();
		}

		if(srv_data_map.contains(SRV2))
			srv2 = srv_data_map[SRV2]->getSLOTObj().get();
		///Формирование списка устройств
		QMetaObject::invokeMethod(&LOGSMODEL::Instance(), "setImageText", Qt::DirectConnection, Q_ARG(QString," Формирование списка устройств"));
		QVariantList first_list = getSrvModules(SRV1);

		if(srv2 && srv2->is_connected())
		{
			QVariantList second_list = getSrvModules(SRV2);
			if(first_list.isEmpty()) 
				first_list = second_list;
			else
				mergeModulesList(first_list, second_list);
		}

		if(srv_data_map.contains(SRV3))
			srv3 = srv_data_map[SRV3]->getSLOTObj().get();

		if(srv3 && srv3->is_connected())
		{
			QVariantList third_list = getSrvModules(SRV3);
			if(first_list.isEmpty()) 
				first_list = third_list;
			else
				mergeModulesList(first_list, third_list);
		}

                if(srv_data_map.contains(SRV6))
                        srv6 = srv_data_map[SRV6]->getSLOTObj().get();

                if(srv6 && srv6->is_connected())
                {
                        QVariantList third_list = getSrvModules(SRV6);
                        if(first_list.isEmpty())
                                first_list = third_list;
                        else
                                mergeModulesList(first_list, third_list);
                }

                if(srv_data_map.contains(SRV7))
                        srv7 = srv_data_map[SRV7]->getSLOTObj().get();

                if(srv7 && srv7->is_connected())
                {
                        QVariantList third_list = getSrvModules(SRV7);
                        if(first_list.isEmpty())
                                first_list = third_list;
                        else
                                mergeModulesList(first_list, third_list);
                }

                if(srv_data_map.contains(SRV8))
                        srv8 = srv_data_map[SRV8]->getSLOTObj().get();

                if(srv8 && srv8->is_connected())
                {
                        QVariantList third_list = getSrvModules(SRV8);
                        if(first_list.isEmpty())
                                first_list = third_list;
                        else
                                mergeModulesList(first_list, third_list);
                }
				if (srv_data_map.contains(SRV9))
					srv9 = srv_data_map[SRV9]->getSLOTObj().get();

				if (srv9 && srv9->is_connected())
				{
					QVariantList third_list = getSrvModules(SRV9);
					if (first_list.isEmpty())
						first_list = third_list;
					else
						mergeModulesList(first_list, third_list);
				}
				if (srv_data_map.contains(SRV10))
					srv10 = srv_data_map[SRV10]->getSLOTObj().get();

				if (srv10 && srv10->is_connected())
				{
					QVariantList third_list = getSrvModules(SRV10);
					if (first_list.isEmpty())
						first_list = third_list;
					else
						mergeModulesList(first_list, third_list);
				}
				if (srv_data_map.contains(SRV11))
					srv11 = srv_data_map[SRV11]->getSLOTObj().get();

				if (srv11 && srv11->is_connected())
				{
					QVariantList third_list = getSrvModules(SRV11);
					if (first_list.isEmpty())
						first_list = third_list;
					else
						mergeModulesList(first_list, third_list);
				}
				if (srv_data_map.contains(SRV12))
					srv12 = srv_data_map[SRV12]->getSLOTObj().get();

				if (srv12 && srv12->is_connected())
				{
					QVariantList third_list = getSrvModules(SRV12);
					if (first_list.isEmpty())
						first_list = third_list;
					else
						mergeModulesList(first_list, third_list);
				}
				if (srv_data_map.contains(SRV13))
					srv13 = srv_data_map[SRV13]->getSLOTObj().get();

				if (srv13 && srv13->is_connected())
				{
					QVariantList third_list = getSrvModules(SRV13);
					if (first_list.isEmpty())
						first_list = third_list;
					else
						mergeModulesList(first_list, third_list);
				}

				if (srv_data_map.contains(SRV14))
					srv14 = srv_data_map[SRV14]->getSLOTObj().get();

				if (srv14 && srv14->is_connected())
				{
					QVariantList third_list = getSrvModules(SRV14);
					if (first_list.isEmpty())
						first_list = third_list;
					else
						mergeModulesList(first_list, third_list);
				}

				if (srv_data_map.contains(SRV15))
					srv15 = srv_data_map[SRV15]->getSLOTObj().get();

				if (srv15 && srv15->is_connected())
				{
					QVariantList third_list = getSrvModules(SRV15);
					if (first_list.isEmpty())
						first_list = third_list;
					else
						mergeModulesList(first_list, third_list);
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
		//Trace T("ServerController::test_modules");
		testSrvModules(SRV1);
		testSrvModules(SRV2);
		testSrvModules(SRV3);
		testSrvModules(SRV5);
                testSrvModules(SRV6);
                testSrvModules(SRV7);
                testSrvModules(SRV8);
				testSrvModules(SRV9);
				testSrvModules(SRV10);
				testSrvModules(SRV11);
				testSrvModules(SRV12);
				testSrvModules(SRV13);
				testSrvModules(SRV14); //проверить на АСН
				testSrvModules(SRV15); //проверить на СППА
		QMetaObject::invokeMethod(&ITCObject::Instance(), "testDevicesFinished", Qt::DirectConnection);
	}
	CATCH_EXCEPTION("ServerController::test_modules()");
}


void ServerController::testSrvModules(Servers srv_num)
{
	try
	{
		//Trace T(QString("try test srv modules srv %1").arg(srv_num + 1).toStdString());
		if(srv_data_map.contains(srv_num))
		{
			//T << "test_modules" << std::endl;
			RPC_SLOT_Object* srv = srv_data_map[srv_num]->getSLOTObj().get();
			if(srv->is_connected())
				srv->dynamic_call("TestModules(QVariantList)", QVariantList() << QVariant(ITCObject::Instance().getOptModules()));
		}
	}
	CATCH_EXCEPTION("ServerController::testSrvModules()");
}

void ServerController::set_dep_modules()
{
	try
	{
		//Trace T("set_dep_modules");
		setDepModulesToSrv(SRV1);
		setDepModulesToSrv(SRV2);
                setDepModulesToSrv(SRV6);
                setDepModulesToSrv(SRV7);
                setDepModulesToSrv(SRV8);
				setDepModulesToSrv(SRV9);
				setDepModulesToSrv(SRV10);
				setDepModulesToSrv(SRV11);
				setDepModulesToSrv(SRV12);
				setDepModulesToSrv(SRV13);
	}
	CATCH_EXCEPTION("ServerController::set_dep_modules()");
}


void ServerController::setDepModulesToSrv(Servers srv_num)
{
	try
	{
		//Trace T(QString("try set_dep_modules srv %1").arg(srv_num + 1).toStdString());
		if(srv_data_map.contains(srv_num))
		{
			//T << "set dep modules" << std::endl;
			RPC_SLOT_Object* srv = srv_data_map[srv_num]->getSLOTObj().get();
			if(srv->is_connected())
				srv->dynamic_call("SetDepModules(QVariantList)", QVariantList() << QVariant(ITCObject::Instance().getDepModules()));
		}
	}
	CATCH_EXCEPTION("ServerController::setDepModulesToSrv()");
}

void ServerController::reconfig_modules()
{
	try
	{	
		//Trace T("ServerController::reconfig_modules");
		reconfigModulesToSrv(SRV1);
		reconfigModulesToSrv(SRV2);
		reconfigModulesToSrv(SRV3);
		reconfigModulesToSrv(SRV5);
                reconfigModulesToSrv(SRV6);
                reconfigModulesToSrv(SRV7);
                reconfigModulesToSrv(SRV8);
				reconfigModulesToSrv(SRV9);
				reconfigModulesToSrv(SRV10);
				reconfigModulesToSrv(SRV11);
				reconfigModulesToSrv(SRV12);
				reconfigModulesToSrv(SRV13);
	}
	CATCH_EXCEPTION("ServerController::reconfig_modules()");
}


void ServerController::reconfigModulesToSrv(Servers srv_num)
{
	try
	{
		//Trace T(QString("try reconfig_modules srv %1").arg(srv_num + 1).toStdString());
		if(srv_data_map.contains(srv_num))
		{
			//T << "reconfig modules" << std::endl;
			RPC_SLOT_Object* srv = srv_data_map[srv_num]->getSLOTObj().get();
			if(srv->is_connected())
				srv->dynamic_call("ReconfigModules(QVariantList)", QVariantList() << QVariant(ITCObject::Instance().getReconfigModules()));
		}
	}
	CATCH_EXCEPTION("ServerController::reconfigModulesToSrv()");
}


void ServerController::query_modules_status()
{
	try
	{	
		//Trace T("ServerController::query_modules_status");
		queryModulesStatusFromSrv(SRV1);
		queryModulesStatusFromSrv(SRV2);
		queryModulesStatusFromSrv(SRV3);
		queryModulesStatusFromSrv(SRV5);
                queryModulesStatusFromSrv(SRV6);
                queryModulesStatusFromSrv(SRV7);
                queryModulesStatusFromSrv(SRV8);
				queryModulesStatusFromSrv(SRV9);
				queryModulesStatusFromSrv(SRV10);
				queryModulesStatusFromSrv(SRV11);
				queryModulesStatusFromSrv(SRV12);
				queryModulesStatusFromSrv(SRV13);
	}
	CATCH_EXCEPTION("ServerController::query_modules_status()");
}

void ServerController::queryModulesStatusFromSrv(Servers srv_num)
{
	try
	{
		//Trace T(QString("try get modules status srv %1").arg(srv_num + 1).toStdString());
		if(srv_data_map.contains(srv_num))
		{
			//T << "getmStatus" << std::endl;
			RPC_SLOT_Object* srv = srv_data_map[srv_num]->getSLOTObj().get();
			if(srv->is_connected())
				srv->dynamic_call("getStatus()", QVariantList());
		}
	}
	CATCH_EXCEPTION("ServerController::queryModulesStatusFromSrv()");
}

void ServerController::update_modules_list()
{
	try
	{
		//Trace T("ServerController::update_modules_list");
		QVariantList first_list = getSrvModules(SRV1);
                QVariantList second_list = getSrvModules(SRV2);
                if(!second_list.isEmpty())
                        mergeModulesList(first_list, second_list);

                second_list = getSrvModules(SRV3);
		if(!second_list.isEmpty())
			mergeModulesList(first_list, second_list);

                second_list = getSrvModules(SRV5);
                if(!second_list.isEmpty())
                        mergeModulesList(first_list, second_list);

                second_list = getSrvModules(SRV6);
                if(!second_list.isEmpty())
                        mergeModulesList(first_list, second_list);

                second_list = getSrvModules(SRV7);
                if(!second_list.isEmpty())
                        mergeModulesList(first_list, second_list);

                second_list = getSrvModules(SRV8);
                if(!second_list.isEmpty())
                        mergeModulesList(first_list, second_list);

				second_list = getSrvModules(SRV9);
				if (!second_list.isEmpty())
					mergeModulesList(first_list, second_list);

				second_list = getSrvModules(SRV10);
				if (!second_list.isEmpty())
					mergeModulesList(first_list, second_list);

				second_list = getSrvModules(SRV11);
				if (!second_list.isEmpty())
					mergeModulesList(first_list, second_list);

				second_list = getSrvModules(SRV12);
				if (!second_list.isEmpty())
					mergeModulesList(first_list, second_list);

				second_list = getSrvModules(SRV13);
				if (!second_list.isEmpty())
					mergeModulesList(first_list, second_list);

                ITCObject::Instance().setModules(first_list);
		SetEvent(ITCObject::Instance().updateModules);
	}
	CATCH_EXCEPTION("ServerController::update_modules_list()");
}

QVariantList ServerController::getSrvModules(Servers srv_num)
{
	try
	{
		//Trace T(QString("try get server modules srv %1").arg(srv_num + 1).toStdString());
		if(srv_data_map.contains(srv_num))
		{
			//T << "get server modules" << std::endl;
			RPC_SLOT_Object* srv = srv_data_map[srv_num]->getSLOTObj().get();
			if(srv->is_connected())
				return srv->dynamic_call("Modules()", QVariantList()).toList();
		}
	}
	CATCH_EXCEPTION("ServerController::getSrvModules()");
	return QVariantList();
}

RPC_SLOT_Object* ServerController::getSrvByNum(Servers srv_num)
{
	if(!srv_data_map.contains(srv_num))
		return 0;

	return srv_data_map.value(srv_num)->getSLOTObj().get();
}

RPC_SIGNAL_Object* ServerController::getSrvByNumSignal(Servers srv_num)
{
	if (!srv_data_map.contains(srv_num))
		return 0;

	return srv_data_map.value(srv_num)->getSIGNALObj().get();
}

void ServerController::disconnectNPK()
{
	//Trace T("ServerController::disconnectNPK");
	disconnect(this, SIGNAL(NPKError(int, QString)));
	receive_npk = false;
}

void ServerController::connectNPK()
{
	disconnectNPK();

	//Trace T("ServerController::connectNPK");
	for(auto itr(srv_data_map.begin()), end(srv_data_map.end()); itr != end; ++itr)
		connect(itr.value()->getSIGNALObj().get(), SIGNAL(NPKError(int, QString)), this, SIGNAL(NPKError(int, QString)), Qt::DirectConnection);
	receive_npk = true;
}

bool ServerController::serversHas(const QString& directive)
{
	for(auto itr(srv_data_map.begin()), end(srv_data_map.end()); itr != end; ++itr)
		if((*itr)->containsDirective(directive, false))
			return true;
	
	return false;
}

