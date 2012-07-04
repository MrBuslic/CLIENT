
#include "mainThread.h"
#include "execThread.h"
#include "../xmlreader/myxmlreader.h"

bool mainExecThread::connect_srv1()
{
	QString srv_con_par = ITCObject::Instance().readServerConnectParam();
	QString con_str = srv_con_par + "{b50a71db-c4a7-4551-8d14-49983566afee}";
	#ifdef FAST_CONNECT_SERVER
		srv->setControl(con_str);
	#else
		if ((ITCObject::Instance().readServerConnectParam() != QString()))
			srv->setControl(con_str);
	#endif

	//Пытаемся подключиться к серверу
	//////////////////////////////////////////////////////////////////
	while(srv->isNull())
	{
		if(LOGSMODEL::Instance().isConsoleMode())//Если режим из консоли продолжаем без подключения
		{
			LOGSMODEL::Instance().strToTestFile("Первый сервер недоступен");
			ask_code = 2;
			break;
		}
		QMetaObject::invokeMethod(&ITCObject::Instance(),"askReconnect",Qt::DirectConnection,Q_ARG(int*,&ask_code),Q_ARG(QString,"сервер"));
		WaitForSingleObject(ITCObject::Instance().connectToServer,INFINITE);
						
		//Спросить о дальнийших действиях у пользователя, при отсутствии подключения к серверу
		if(!(flag =  (ask_code != QDialog::Rejected)))
			break;
		//Продолжить работу без подключения к серверу
		if(ask_code == 2)
			break;

		srv->setControl(con_str);
	}
	//////////////////////////////////////////////////////////////////
	return !srv->isNull();
}
bool mainExecThread::connect_srv2()
{
	QString srv2_con_par = ITCObject::Instance().readServer2ConnectParam();
	QString con_str2 = srv2_con_par + "{3158df8d-954e-407f-a6ab-ae135f387102}";	

	#ifdef FAST_CONNECT_SERVER2
		srv2->setControl(con_str2);
	#else
		if ((ITCObject::Instance().readServer2ConnectParam() != QString()))
			srv2->setControl(con_str2);
	#endif

	//Пытаемся подключиться к серверу
	//////////////////////////////////////////////////////////////////
	while(srv2->isNull())
	{
		if(LOGSMODEL::Instance().isConsoleMode())//Если режим из консоли продолжаем без подключения
		{
			LOGSMODEL::Instance().strToTestFile("Второй сервер недоступен");
			break;
		}
		QMetaObject::invokeMethod(&ITCObject::Instance(),"askReconnect",Qt::DirectConnection,Q_ARG(int*,&ask_code),Q_ARG(QString,"вторым сервер"));
		WaitForSingleObject(ITCObject::Instance().connectToServer,INFINITE);
						
		//Спросить о дальнийших действиях у пользователя, при отсутствии подключения к серверу
		if(!(flag =  (ask_code != QDialog::Rejected)))
			break;
		//Продолжить работу без подключения к серверу
		if(ask_code == 2)
			break;
				
		srv2->setControl(con_str2);
	}
	//////////////////////////////////////////////////////////////////
	return !srv2->isNull();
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

		flag = true;
		while(flag)
		{
			WaitForSingleObject(ITCObject::Instance().mainThreadStartExe, INFINITE);
			mutex.lock();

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
				case mth_exe_mode::EVENT_LOOP:
				{
					while(event_flag)
					{
						Sleep(event_loop_time_delay);
						QApplication::processEvents(QEventLoop::EventLoopExec);
					}
				}
					break;
				case mth_exe_mode::CONNECT_SERVER:
				{
					ask_code=-1;

					if(!LOGSMODEL::Instance().isConsoleMode())
						connect(srv.get(), SIGNAL(emitAskReconnect(QString, int&)),	slot_obj.get(),	SLOT(askReconnect(QString, int&)), Qt::DirectConnection);
					else
						connect(srv.get(), SIGNAL(emitAskReconnect(QString, int&)), &ITCObject::Instance(), SLOT(trap(QString, int&)), Qt::DirectConnection);

					connect_srv1();

					if(ask_code == QDialog::Rejected)
						break;
					if(ask_code != 2)
					{
						QMetaObject::invokeMethod(&LOGSMODEL::Instance(), "setImageText", Qt::DirectConnection, Q_ARG(QString," Подключение ко второму серверу..."));
						ask_code = -1;
						connect_srv2();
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
						
						slot_obj->srv1_keep_alive.setInterval(10000);
						connect(srv.get(), SIGNAL(keepAlive()), slot_obj.get(), SLOT(keepAlive1()), Qt::DirectConnection);
						//slot_obj->srv1_keep_alive.start();

						instruments::makeConnectsToServer(srv.get(),&ITCObject::Instance());
						LOGSMODEL::Instance().statusChangeToFile(srv->time_stamp());
						
						srv_doc = srv->generateDocumentation();
						
						if(!LOGSMODEL::Instance().isConsoleMode())
						{
							//connect(srv.get(), SIGNAL(emitAskReconnect(QString, int&)),	&slot_obj,	SLOT(askReconnect(QString, int&)), Qt::DirectConnection);
							connect(srv.get(), SIGNAL(QueryOption(QString, int&)),		slot_obj.get(),	SLOT(queryOption(QString, int&)), Qt::DirectConnection);
							bool ffgg =connect(srv.get(), SIGNAL(exception(int, QString, QString, QString)), slot_obj.get(), SLOT(exeption1(int, QString, QString, QString)), Qt::DirectConnection);
							//Передача IP клиента серверу для репликации БД
							srv->add_client_IP(LOGSMODEL::Instance().getDBAddress());
					
							connect(srv.get(), SIGNAL(client_list_updated(QStringList)), &LOGSMODEL::Instance(), SLOT(reconfigRS(QStringList)));
	
							LOGSMODEL::Instance().Init(srv->get_client_IP_list());

							//false - если только пользователь подтвердил выход из программы, при ошибке подключения к монитору
						}
						//else
						//	connect(srv.get(), SIGNAL(emitAskReconnect(QString, int&)), &ITCObject::Instance(), SLOT(trap(QString, int&)), Qt::DirectConnection);

						ITCObject::Instance().setModules(srv->Modules());
						ITCObject::Instance().setOptModules(srv->Modules());
						ITCObject::Instance().setDepModules(srv->Modules());
					}

					if(!srv2->isNull())
					{
						connect(srv2.get(), SIGNAL(emitAskReconnect(QString, int&)),	slot_obj.get(),				 SLOT(askReconnect(QString, int&)), Qt::DirectConnection);
						connect(srv2.get(), SIGNAL(QueryOption(QString, int&)),		slot_obj.get(),				 SLOT(queryOption(QString, int&)), Qt::DirectConnection);
						connect(srv.get(), SIGNAL(exception(int, const QString &, const QString &, const QString &)), slot_obj.get(), SLOT(exeption2(int, const QString &, const QString &, const QString &)), Qt::DirectConnection);
						connect(srv2.get(), SIGNAL(emitRemoteCall(QString, QVariantList, int&)),		 this, SLOT(RemoteCallsrv(QString, QVariantList, int&)), Qt::DirectConnection);

						slot_obj->srv2_keep_alive.setInterval(10000);
						connect(srv2.get(), SIGNAL(keepAlive()), slot_obj.get(), SLOT(keepAlive2()), Qt::DirectConnection);
						//slot_obj->srv2_keep_alive.start();

						instruments::makeConnectsToServer(srv2.get(),&ITCObject::Instance());
						srv2_doc = srv2->generateDocumentation();

						QVariantList first_list = ITCObject::Instance().getModulesAsVariantList(); //устройства от 1-го
						QVariantList second_list = srv2->Modules();                                //устройства от 2-го
						for (int i = 0; i < second_list.count(); ++i)
						{
							QVariantList& second_m_list = second_list.at(i).toList();
							QVariantList& second_devices_list = second_m_list.at(1).toList();

							QVariantList tmp_list;
							QVariantList tmp_list2;
							tmp_list2 << QVariant() << QVariant();
							int k=0;
							for (; k<first_list.count(); k++)
								if (second_m_list.at(0).toString() == first_list.at(k).toList().at(0).toString())
								{
									tmp_list = first_list.at(k).toList().at(1).toList();
									tmp_list2 = first_list.at(k).toList();
									break;
								}
							for (int j=0; j<second_devices_list.count(); j++)
							{
								tmp_list << QVariant(second_devices_list.at(j).toList());
							}
							
							tmp_list2[1] = QVariant(tmp_list);
							
							if (k != first_list.count())
								first_list[k] = tmp_list2;
							else
								first_list << tmp_list2;
						}
						ITCObject::Instance().setModules(first_list);
						ITCObject::Instance().setOptModules(first_list);
						ITCObject::Instance().setDepModules(first_list);
					}

					ITCObject::Instance().acceptConnectionToServer(!srv->isNull());
				}
				break;
				case mth_exe_mode::TEST_MODULES:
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
				case mth_exe_mode::SET_DEP_MODULES:
					srv->SetDepModules(ITCObject::Instance().getDepModules());
					if (!srv2->isNull())
						srv2->SetDepModules(ITCObject::Instance().getDepModules());
				break;
				case mth_exe_mode::QUERY_MODULES_STATUS:
					srv->getStatus();
					if (!srv2->isNull())
						srv2->getStatus();
				break;
				case mth_exe_mode::UPDATE_MODULES_LIST:
				{
					ITCObject::Instance().setModules(srv->Modules());
					SetEvent(ITCObject::Instance().mainThreadStopExe);	
				}
				break;
				case mth_exe_mode::TIME_MARK:
				{
					srv_time = srv->time_stamp();
					SetEvent(ITCObject::Instance().mainThreadStopExe);
				}
				break;
				case mth_exe_mode::NORMAL:
				{
					QString name = "";
					QString head = "";
					QVariantList values;
					QStringList show_values;

					bool logging = false;
					ITCObject::Instance().readStructure(name, head, values, show_values, logging);

					if(head != "")
					{
						bool found1 = false;
						bool found2 = false;
						QString tmp_head =head;
						if (tmp_head.contains("()"))
							tmp_head.chop(2);
						QString time = srv->time_stamp();
						found1 = !srv->isNull()&&srv_doc.contains(tmp_head);
						found2 = !srv2->isNull()&&srv2_doc.contains(tmp_head);
						////////////////////////////////////////////////
						//if (found1)
						//{
						//	LOGSMODEL::Instance().addProtocol(time + " первый");
						//	SetEvent(ITCObject::Instance().mainThreadStopExe);
						//	break;
						//}
						//if (found2)
						//{
						//	LOGSMODEL::Instance().addProtocol(time + " второй");
						//	SetEvent(ITCObject::Instance().mainThreadStopExe);
						//	break;
						//}
						////////////////////////////////////////////////
						
						if(found1 && found2)
						{
							LOGSMODEL::Instance().addProtocol(time + " Директива обнаружена в ОБОИХ серверах!!!! Проверьте конфигурацию серверов");
							SetEvent(ITCObject::Instance().mainThreadStopExe);
							break;
						}
						if(!found1&&!found2)
						{
							LOGSMODEL::Instance().addProtocol(time + QString(" Директива %1 не найдена. Проверьте конфигурацию серверов").arg(name));
							SetEvent(ITCObject::Instance().mainThreadStopExe);
							break;
						}
						if(logging)
							LOGSMODEL::Instance().addProtocol(QString("%1 Выполняется директива  %2(%3)").arg(time).arg(name).arg(show_values.join(",")));
						QVariant res = found1 ? srv->dynamicCall(head.toAscii(),values) : srv2->dynamicCall(head.toAscii(),values);
						time = srv->time_stamp();
						if(logging)
							instruments::makeProtocolMessage(QString("%1 %2(%3)").arg(time).arg(name).arg(show_values.join(",")),res);

						ITCObject::Instance().writeRes(res);
					}
					SetEvent(ITCObject::Instance().mainThreadStopExe);
				}
				break;
				default:
				{
					LOGSMODEL::Instance().addProtocol("Неизвестный режим работы ГПИД");
					QMessageBox::critical(0,"Ошибка","Неизвестный режим работы ГПИД");
				}
			}//end switch

			//Переходим на обработку сообщений
			startEventLoop();
			mutex.unlock();

		}//end while

		disconnect(srv.get(), SIGNAL(client_list_updated(QStringList)), &LOGSMODEL::Instance(), SLOT(reconfigRS(QStringList)));
		srv->remove_client_IP(LOGSMODEL::Instance().getDBAddress());
		
		::CoUninitialize();
	}
	CATCH_EXCEPTION("mainExecThread::run()");
};

void mainExecThread::stopThread()
{
	try
	{
		event_flag = false;
		flag = false;
		SetEvent(ITCObject::Instance().mainThreadStartExe);
	}
	CATCH_EXCEPTION("mainExecThread::stopThread()");
}

void mainExecThread::startEventLoop()
{
	try
	{
		event_flag = true;
		mode = mth_exe_mode::EVENT_LOOP;
		SetEvent(ITCObject::Instance().mainThreadStartExe);
	}
	CATCH_EXCEPTION("mainExecThread::startEventLoop()");
}

void mainExecThread::exe()
{
	try
	{
		ITCObject::Instance().getMainExecThread()->setMode(mth_exe_mode::NORMAL);
		SetEvent(ITCObject::Instance().mainThreadStartExe);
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
		ITCObject::Instance().getMainExecThread()->setMode(mth_exe_mode::TIME_MARK);
		SetEvent(ITCObject::Instance().mainThreadStartExe);
		WaitForSingleObject(ITCObject::Instance().mainThreadStopExe,INFINITE);
		return srv_time;
	}
	CATCH_EXCEPTION("mainExecThread::getTimeMark()");
	return "";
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

void DialogExecThread::run()
{	
	try
	{
		flag = true;
		while(flag)
		{
			WaitForSingleObject(ITCObject::Instance().dialogThreadExec,INFINITE);

			if(!flag) break;

			ITCObject::Instance().getMainExecThread()->exe();

			QMetaObject::invokeMethod(&ITCObject::Instance(),"execFinishDM");
		}
	}
	CATCH_EXCEPTION("DialogExecThread::run()");
}

void DialogExecThread::stopThread()
{
	flag = false;
	SetEvent(ITCObject::Instance().dialogThreadExec);
}


void slotObject::timerTimeout1()
{
	if (!alive1)
	{
		int code = 2;
		QString msg = "Соединение с первым сервером потеряно. Переподключиться?";
		QMetaObject::invokeMethod(&ITCObject::Instance(), "userAccept", Qt::DirectConnection, Q_ARG(int*, &code), Q_ARG(QString, msg));
		WaitForSingleObject(ITCObject::Instance().connectToServer, INFINITE);
		srv1_keep_alive.stop();
		if (code != QDialog::Accepted)
		{
			mainExecThread* m_th = ITCObject::Instance().getMainExecThread();
			if(m_th->connect_srv1())
			{
				m_th->signals_srv1();
				srv1_keep_alive.start();
			}
			
		}
	}
	alive1 = false;
}
void slotObject::timerTimeout2()
{
	if (!alive2)
	{
		int code = 2;
		QString msg = "Соединение со вторым сервером потеряно. Переподключиться?";
		QMetaObject::invokeMethod(&ITCObject::Instance(), "userAccept", Qt::DirectConnection, Q_ARG(int*, &code), Q_ARG(QString, msg));
		WaitForSingleObject(ITCObject::Instance().connectToServer, INFINITE);
		srv2_keep_alive.stop();
		if (code != QDialog::Accepted)
		{
			mainExecThread* m_th = ITCObject::Instance().getMainExecThread();
			if(m_th->connect_srv2())
			{
				m_th->signals_srv2();
				srv2_keep_alive.start();
			}
		}
	}
	alive2 = false;
}

void slotObject::exeption1(int code, const QString & source, const QString & desc, const QString & help)
{
	int flag = 2;
	QString msg = QString::number(code)+";;"+source + ";;"+ desc+";;"+help+";;"+"Исключение на первом сервере.";
	QMetaObject::invokeMethod(&ITCObject::Instance(), "userAccept", Qt::DirectConnection, Q_ARG(int*, &flag), Q_ARG(QString, msg));
	WaitForSingleObject(ITCObject::Instance().connectToServer, INFINITE);
	//if (flag != QDialog::Accepted)
	//{
	//	mainExecThread* m_th = ITCObject::Instance().getMainExecThread();
	//	if(m_th->connect_srv1())
	//	{
	//		m_th->signals_srv1();
	//	}
	//}
}
void slotObject::exeption2(int code, const QString & source, const QString & desc, const QString & help)
{
	int flag = 2;
	QString msg = QString::number(code)+";;"+source + ";;"+ desc+";;"+help+";;"+"Исключение на втором сервере.";
	QMetaObject::invokeMethod(&ITCObject::Instance(), "userAccept", Qt::DirectConnection, Q_ARG(int*, &flag), Q_ARG(QString, msg));
	WaitForSingleObject(ITCObject::Instance().connectToServer, INFINITE);
	//if (flag != QDialog::Accepted)
	//{
	//	mainExecThread* m_th = ITCObject::Instance().getMainExecThread();
	//	if(m_th->connect_srv2())
	//	{
	//		m_th->signals_srv2();
	//	}
	//}
}

void mainExecThread::signals_srv1()
{
	connect(srv.get(), SIGNAL(QueryOption(QString, int&)),		slot_obj.get(),				 SLOT(queryOption(QString, int&)), Qt::DirectConnection);
	connect(srv.get(), SIGNAL(emitRemoteCall(QString, QVariantList, int&)),		 this, SLOT(RemoteCallsrv(QString, QVariantList, int&)), Qt::DirectConnection);

	connect(srv.get(), SIGNAL(keepAlive()), slot_obj.get(), SLOT(keepAlive1()), Qt::DirectConnection);

	instruments::makeConnectsToServer(srv.get(),&ITCObject::Instance());
}
void mainExecThread::signals_srv2()
{
	connect(srv2.get(), SIGNAL(QueryOption(QString, int&)),		slot_obj.get(),				 SLOT(queryOption(QString, int&)), Qt::DirectConnection);
	connect(srv2.get(), SIGNAL(emitRemoteCall(QString, QVariantList, int&)),		 this, SLOT(RemoteCallsrv(QString, QVariantList, int&)), Qt::DirectConnection);

	connect(srv2.get(), SIGNAL(keepAlive()), slot_obj.get(), SLOT(keepAlive2()), Qt::DirectConnection);

	instruments::makeConnectsToServer(srv2.get(),&ITCObject::Instance());
}

