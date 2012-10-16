
#include "mainThread.h"
#include "execThread.h"
#include "../xmlreader/myxmlreader.h"

void mainExecThread::reset_srv(Servers srv_num)
{
	try
	{
		if (srv_num == SRV1)
		{
			srv.reset();
			srv = boost::shared_ptr<comapp1Lib::MApplication>(new comapp1Lib::MApplication);
		}
		else
		{
			srv2.reset();
			srv2 = boost::shared_ptr<comapp2Lib::MApplication>(new comapp2Lib::MApplication);
		}
	}
	CATCH_EXCEPTION("mainExecThread::reset_srv()");
}

bool mainExecThread::connect_srv(Servers srv_num)
{
	try
	{
		bool is_alive = false;
		QString con_str = QString("%1%2").arg(ITCObject::Instance().readServerConnectParam(srv_num))
										 .arg((srv_num == SRV1)? "{b50a71db-c4a7-4551-8d14-49983566afee}" : "{3158df8d-954e-407f-a6ab-ae135f387102}");

		if(srv_num == SRV1)
		{
			srv.reset();
			srv = boost::shared_ptr<comapp1Lib::MApplication>(new comapp1Lib::MApplication);
			#ifdef FAST_CONNECT_SERVER
				srv->setControl(con_str);
			#else
			if (!ITCObject::Instance().readServerConnectParam(srv_num).isEmpty() || srv->dynamicCall("is_alive()", QVariant()).isNull())
					srv->setControl(con_str);
			#endif
			is_alive = !srv->dynamicCall("is_alive()", QVariant()).isNull();
			//Пытаемся подключиться к серверу
			//////////////////////////////////////////////////////////////////
			while(!is_alive)
			{
				if(LOGSMODEL::Instance().isConsoleMode())//Если режим из консоли продолжаем без подключения
				{
					LOGSMODEL::Instance().strToTestFile("Первый сервер недоступен");
					ask_code = 2;
					break;
				}
				QMetaObject::invokeMethod(&ITCObject::Instance(),"askReconnect",Qt::DirectConnection,Q_ARG(int*, &ask_code),Q_ARG(QString,"сервер"));
				WaitForSingleObject(ITCObject::Instance().connectToServer, INFINITE);
						
				//Спросить о дальнийших действиях у пользователя, при отсутствии подключения к серверу
				if(!(execute =  (ask_code != QDialog::Rejected)))
					break;
				//Продолжить работу без подключения к серверу
				if(ask_code == 2)
					break;

				srv->setControl(con_str);
				is_alive = !srv->dynamicCall("is_alive()", QVariant()).isNull();
			}
			//////////////////////////////////////////////////////////////////
		}
		else
		{
			srv2.reset();
			srv2 = boost::shared_ptr<comapp2Lib::MApplication>(new comapp2Lib::MApplication);

			#ifdef FAST_CONNECT_SERVER
				srv2->setControl(con_str);
			#else
			if (!ITCObject::Instance().readServerConnectParam(srv_num).isEmpty() || srv2->dynamicCall("is_alive()", QVariant()).isNull())
					srv2->setControl(con_str);
			#endif
			is_alive = !srv2->dynamicCall("is_alive()", QVariant()).isNull();
			//Пытаемся подключиться к серверу
			//////////////////////////////////////////////////////////////////
			while(!is_alive)
			{
				if(LOGSMODEL::Instance().isConsoleMode())//Если режим из консоли продолжаем без подключения
				{
					LOGSMODEL::Instance().strToTestFile("Второй сервер недоступен");
					ask_code = 2;
					break;
				}
				QMetaObject::invokeMethod(&ITCObject::Instance(),"askReconnect", Qt::DirectConnection,Q_ARG(int*, &ask_code),Q_ARG(QString, "вторым сервер"));
				WaitForSingleObject(ITCObject::Instance().connectToServer, INFINITE);
						
				//Спросить о дальнийших действиях у пользователя, при отсутствии подключения к серверу
				if(!(execute =  (ask_code != QDialog::Rejected)))
					break;
				//Продолжить работу без подключения к серверу
				if(ask_code == 2)
					break;

				srv2->setControl(con_str);
				is_alive = !srv2->dynamicCall("is_alive()", QVariant()).isNull();
			}
			//////////////////////////////////////////////////////////////////
		}

		return is_alive;
	}
	CATCH_EXCEPTION("mainExecThread::connect_srv()");
	return false;
}

void mainExecThread::run()
{
	try
	{
		::CoInitialize(0);
		int event_loop_time_delay = op->get(ClientOptions::SYS_EVENT_LOOP_DEL).toInt();
		slot_obj = boost::shared_ptr<slotObject>(new slotObject());

		srv = boost::shared_ptr<comapp1Lib::MApplication>(new comapp1Lib::MApplication);
		srv2 = boost::shared_ptr<comapp2Lib::MApplication>(new comapp2Lib::MApplication);
		
		execute = true;
		bool ev_flag = true;
		while(execute)
		{
			WaitForSingleObject(ITCObject::Instance().mainThreadStartExe, INFINITE);
			mutex.lock();
			ResetEvent(ITCObject::Instance().mainThreadStopExe);
			ev_flag = true;
			/*Переключение режимов работы: 
			 * 1) Ожидание сигналов от сервера
			 * 2) Подключение к серверу
			 * 3) Тестирование модулей
			 * 4) Установка зависимости модулей на сервере
			 * 5) Запрос списка модулей с сервера
			 * 6) Запуск повторного тестирования оборудования из панели управления + запрет на любые действия до окончания 
			 * 7) Нормальный - исполнение директивы
			 */

			switch (mode)
			{
				case EVENT_LOOP:
				{
					while(event_flag)
					{
						Sleep(event_loop_time_delay);
						QApplication::processEvents(QEventLoop::EventLoopExec);
					}
					ev_flag = false;
				}
				break;
				case CONNECT_SERVER:
				{
					ask_code=-1;

					connect_srv(SRV1);

					if(ask_code == QDialog::Rejected)
						break;
					if(ask_code != 2)
					{
						QMetaObject::invokeMethod(&LOGSMODEL::Instance(), "setImageText", Qt::DirectConnection, Q_ARG(QString," Подключение ко второму серверу..."));
						ask_code = -1;
						connect_srv(SRV2);
					}
					if(ask_code == QDialog::Rejected)
						break;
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
						connect(srv.get(), SIGNAL(emitRemoteCall(QString, QVariantList, int&)),		 this, SLOT(RemoteCallsrv2(QString, QVariantList, int&)), Qt::DirectConnection);
						
						instruments::makeConnectsToServer(srv.get(),&ITCObject::Instance());
						LOGSMODEL::Instance().statusChangeToFile(srv->time_stamp());
						
						srv_doc = srv->generateDocumentation();
						
						if(!LOGSMODEL::Instance().isConsoleMode())
						{
							connect(srv.get(), SIGNAL(emitAskReconnect(QString, int&)),	slot_obj.get(),	SLOT(askReconnect(QString, int&)), Qt::DirectConnection);
							connect(srv.get(), SIGNAL(QueryOption(QString, int&)),		slot_obj.get(),	SLOT(queryOption(QString, int&)), Qt::DirectConnection);
							connect(srv.get(), SIGNAL(exception(int, QString, QString, QString)), slot_obj.get(), SLOT(excp_cacher(int, QString, QString, QString)), Qt::DirectConnection);
							//Передача IP клиента серверу для репликации БД
							srv->add_client_IP(LOGSMODEL::Instance().getDBAddress());
					
							connect(srv.get(), SIGNAL(client_list_updated(QStringList)), &LOGSMODEL::Instance(), SLOT(reconfigRS(QStringList)));
	
							LOGSMODEL::Instance().Init(srv->get_client_IP_list());

							//false - если только пользователь подтвердил выход из программы, при ошибке подключения к монитору
						}
						else
							connect(srv.get(), SIGNAL(emitAskReconnect(QString, int&)), &ITCObject::Instance(), SLOT(trap(QString, int&)), Qt::DirectConnection);
						QMetaObject::invokeMethod(&LOGSMODEL::Instance(), "setImageText", Qt::DirectConnection, Q_ARG(QString," Подключение к монитору..."));

						execute = srv->connect_to_monitor();
						//Спросить о дальнийших действиях у пользователя, при отсутствии подключения к серверу
						if(!execute)
							break;

						QMetaObject::invokeMethod(&LOGSMODEL::Instance(), "setImageText", Qt::DirectConnection, Q_ARG(QString," Подключение к КПА МБК07..."));

						execute = srv->connect_mbk07();
						//Спросить о дальнийших действиях у пользователя, при отсутствии подключения к серверу
						if(!execute)
							break;

						QVariantList first_list = srv->Modules();
						ITCObject::Instance().setModules(first_list);
						ITCObject::Instance().setOptModules(first_list);
						ITCObject::Instance().setDepModules(first_list);

					}
					
					if(!srv->isNull() && !srv2->isNull())
					{
						connect(srv2.get(), SIGNAL(emitAskReconnect(QString, int&)),	slot_obj.get(),				 SLOT(askReconnect(QString, int&)), Qt::DirectConnection);
						connect(srv2.get(), SIGNAL(QueryOption(QString, int&)),		slot_obj.get(),				 SLOT(queryOption(QString, int&)), Qt::DirectConnection);
						connect(srv.get(), SIGNAL(exception(int, const QString &, const QString &, const QString &)), slot_obj.get(), SLOT(excp_cacher(int, const QString &, const QString &, const QString &)), Qt::DirectConnection);
						connect(srv2.get(), SIGNAL(emitRemoteCall(QString, QVariantList, int&)),		 this, SLOT(RemoteCallsrv(QString, QVariantList, int&)), Qt::DirectConnection);
						connect(srv2.get(), SIGNAL(timeStamp(QString&)), srv.get(), SLOT(time_stamp_for_2(QString&)), Qt::DirectConnection);
						instruments::makeConnectsToServer(srv2.get(),&ITCObject::Instance());
						srv2_doc = srv2->generateDocumentation();

						QVariantList first_list = ITCObject::Instance().getModulesAsVariantList(); //устройства от 1-го
						QVariantList second_list = srv2->Modules();//устройства от 2-го
						
						mergeModulesList(first_list, second_list);

						ITCObject::Instance().setModules(first_list);
						ITCObject::Instance().setOptModules(first_list);
						ITCObject::Instance().setDepModules(first_list);
					}

					ITCObject::Instance().acceptConnectionToServer(!srv->isNull());
				}
				break;
				case TEST_MODULES:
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
				break;
				case SET_DEP_MODULES:
					srv->SetDepModules(ITCObject::Instance().getDepModules());
					if (!srv2->isNull())
						srv2->SetDepModules(ITCObject::Instance().getDepModules());
				break;
				case QUERY_MODULES_STATUS:
					srv->getStatus();
					if (!srv2->isNull())
						srv2->getStatus();
				break;
				case UPDATE_MODULES_LIST:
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
				break;
				case TIME_MARK:
				{
					srv_time = srv->time_stamp();
				}
				break;
				case PROPERTY:
				{
					Servers tmp_server;
					ExecParams e_params;
					ITCObject::Instance().readStructure(e_params);

					if(!e_params.header.isEmpty())
					{
						if(!findDirectiveInServer(e_params.header, "Свойство " + e_params.header, tmp_server))
							break;

						QAxObject* cur_srv = (tmp_server == SRV1) ? (QAxObject*)srv.get() : (QAxObject*)srv2.get();
						if (cur_srv->dynamicCall("is_alive()", QVariant()).isNull())
						{
							slot_obj->server_reconnect(tmp_server);
							cur_srv = (tmp_server == SRV1) ? (QAxObject*)srv.get() : (QAxObject*)srv2.get();
						}
						ITCObject::Instance().writeRes(cur_srv->property(e_params.header.toLocal8Bit()));
					}
				}
				break;
				case NORMAL:
				{
					ExecParams e_params;
					ITCObject::Instance().readStructure(e_params);

					if(e_params.header != "")
					{
						QString tmp_head =e_params.header;

						if (tmp_head.contains("()"))
							tmp_head.chop(2);
						QString time = srv->time_stamp();
						
						Servers tmp_server;

						if(!findDirectiveInServer(tmp_head, "Директива " + e_params.name, tmp_server))
							break;

						if(e_params.logging)
							LOGSMODEL::Instance().addProtocol(QString("%1Выполняется директива  %2(%3)").arg(time).arg(e_params.name).arg(e_params.showValues.join(",")));

						QVariant res;
						QAxObject* cur_srv = (tmp_server == SRV1) ? (QAxObject*)srv.get() : (QAxObject*)srv2.get();
					
						if (cur_srv->dynamicCall("is_alive()", QVariant()).isNull())
						{
							slot_obj->server_reconnect(tmp_server);
							cur_srv = (tmp_server == SRV1) ? (QAxObject*)srv.get() : (QAxObject*)srv2.get();
						}
						res = cur_srv->dynamicCall(e_params.header.toAscii(), e_params.values);

						time = srv->time_stamp();
						if(e_params.logging)
							instruments::makeProtocolMessage(QString("%1%2(%3)").arg(time).arg(e_params.name).arg(e_params.showValues.join(",")),res);

						ITCObject::Instance().writeRes(res);
						ITCObject::Instance().writeStructure(ExecParams(e_params.name, e_params.header, ITCObject::Instance().getCurrentThreadMode(), e_params.values, e_params.showValues, e_params.logging));
					}
					unblock_gui = false;
				}
				break;
				default:
				{
					LOGSMODEL::Instance().addProtocol("Неизвестный режим работы ГПИД");
					QMessageBox::critical(0,"Ошибка","Неизвестный режим работы ГПИД");
				}
			}//end switch

			//Переходим на обработку сообщений
			if(ev_flag)
			{
				startEventLoop();
				SetEvent(ITCObject::Instance().mainThreadStopExe);
			}
			mutex.unlock();

		}//end while

		disconnect(srv.get(), SIGNAL(client_list_updated(QStringList)), &LOGSMODEL::Instance(), SLOT(reconfigRS(QStringList)));
		srv->remove_client_IP(LOGSMODEL::Instance().getDBAddress());
		
		::CoUninitialize();
	}
	CATCH_EXCEPTION("mainExecThread::run()");
};

void mainExecThread::mergeModulesList(QVariantList& first_list, QVariantList second_list)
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
	CATCH_EXCEPTION("mainExecThread::mergeModulesList()");
}
void mainExecThread::stopThread()
{
	try
	{
		event_flag = false;
		execute = false;
		SetEvent(ITCObject::Instance().mainThreadStartExe);
	}
	CATCH_EXCEPTION("mainExecThread::stopThread()");
}

void mainExecThread::startEventLoop()
{
	try
	{
		event_flag = true;
		mode = EVENT_LOOP;
		SetEvent(ITCObject::Instance().mainThreadStartExe);
	}
	CATCH_EXCEPTION("mainExecThread::startEventLoop()");
}

void mainExecThread::exe(bool unblockGUI, mth_exe_mode md)
{
	try
	{
		ITCObject::Instance().getMainExecThread()->setMode(md);
		SetEvent(ITCObject::Instance().mainThreadStartExe);
		if(unblockGUI)
		{
			unblock_gui = unblockGUI;
			while(unblock_gui)
			{
				QApplication::processEvents();
				Sleep(50);
			}
		}
		else
			WaitForSingleObject(ITCObject::Instance().mainThreadStopExe,INFINITE);
	}
	CATCH_EXCEPTION("mainExecThread::exe()");
}

void mainExecThread::setMode(mth_exe_mode md)
{
	event_flag = false;
	mutex.lock();

	mode = md;

	mutex.unlock();
}

QString mainExecThread::getTimeMark()
{
	try
	{
		ITCObject::Instance().getMainExecThread()->setMode(TIME_MARK);
		SetEvent(ITCObject::Instance().mainThreadStartExe);
		WaitForSingleObject(ITCObject::Instance().mainThreadStopExe,INFINITE);
		return srv_time;
	}
	CATCH_EXCEPTION("mainExecThread::getTimeMark()");
	return "";
}

void mainExecThread::RemoteCallsrv(QString name, QVariantList args, int& res)
{
	try
	{
		QString time = srv->time_stamp();
		QString show_values = instruments::variantListToString(args);
		LOGSMODEL::Instance().addProtocol(QString("%1 Выполняется директива %2(%3)").arg(time).arg(name).arg(show_values));
		res = srv->dynamicCall(XMLReader::Instance().getCommands().value(name).toAscii(),args).toInt();
		time = srv->time_stamp();
		instruments::makeProtocolMessage(QString("%1 %2(%3)").arg(time).arg(name).arg(show_values), res);
	}
	CATCH_EXCEPTION("mainExecThread::RemoteCallsrv()");
}

void mainExecThread::RemoteCallsrv2(QString name, QVariantList args, int& res)
{
	try
	{
		QString time = srv2->time_stamp();
		QString show_values = instruments::variantListToString(args);
		LOGSMODEL::Instance().addProtocol(QString("%1 Выполняется директива %2(%3)").arg(time).arg(name).arg(show_values));
		res = srv2->dynamicCall(XMLReader::Instance().getCommands().value(name).toAscii(),args).toInt();
		time = srv2->time_stamp();
		instruments::makeProtocolMessage(QString("%1 %2(%3)").arg(time).arg(name).arg(show_values), res);
	}
	CATCH_EXCEPTION("mainExecThread::RemoteCallsrv2()");
}

void mainExecThread::signals_srv(Servers srv_num)
{
	try
	{
		QObject* srv_obj = (srv_num == SRV1) ? static_cast<QObject*>(srv.get()) : static_cast<QObject*>(srv2.get());
	
		connect(srv_obj, SIGNAL(QueryOption(QString, int&)),				  slot_obj.get(), SLOT(queryOption(QString, int&)), Qt::DirectConnection);
		connect(srv_obj, SIGNAL(emitRemoteCall(QString, QVariantList, int&)), this,			  SLOT(RemoteCallsrv(QString, QVariantList, int&)), Qt::DirectConnection);
		if (srv_num == SRV2)
			connect(srv2.get(), SIGNAL(timeStamp(QString&)), srv.get(), SIGNAL(timeStamp(QString&)));
		instruments::makeConnectsToServer(srv_obj, &ITCObject::Instance());
	}
	CATCH_EXCEPTION("mainExecThread::signals_srv()");
}

bool mainExecThread::findDirectiveInServer(const QString& head, const QString& msg_head, Servers& cur_srv)
{
	try
	{
		bool found1 = !srv->isNull() && srv_doc.contains(head);
		bool found2 = !srv2->isNull() && srv2_doc.contains(head);
		if(found1 && found2)
		{
			LOGSMODEL::Instance().addProtocol(msg_head +" обнаружена в ОБОИХ серверах!!!! Проверьте конфигурацию серверов");
			ITCObject::Instance().writeRes(1);
			return false;
		}
		if(!found1&&!found2)
		{
			LOGSMODEL::Instance().addProtocol(msg_head + " не найдена. Проверьте конфигурацию серверов");
			ITCObject::Instance().writeRes(1);
			return false;
		}
		cur_srv = found1 ? SRV1 : SRV2;
		return true;
	}
	CATCH_EXCEPTION("mainExecThread::findDirectiveInServer()");
	return false;
}

void DialogExecThread::run()
{	
	try
	{
		execute = true;
		while(execute)
		{
			WaitForSingleObject(ITCObject::Instance().dialogThreadExec,INFINITE);

			if(!execute) break;

			ITCObject::Instance().getMainExecThread()->exe();

			QMetaObject::invokeMethod(&ITCObject::Instance(),"execFinishDM");
		}
	}
	CATCH_EXCEPTION("DialogExecThread::run()");
}

void DialogExecThread::stopThread()
{
	execute = false;
	SetEvent(ITCObject::Instance().dialogThreadExec);
}






