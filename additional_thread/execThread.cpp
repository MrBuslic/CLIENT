
#include "execThread.h"

#include "../common_functions/instruments.h"
#include "../mod_testing/init_dialog.h"
#include "../xmlreader/myxmlreader.h"
#include <QScriptContextInfo>
#include <QScriptEngineAgent>

/*class MyAgent : public QScriptEngineAgent
{
public:
	MyAgent(QScriptEngine* eng) :QScriptEngineAgent(eng)
	{
		QString str = engine()->currentContext()->toString();
		QString hhh2 = QString::number(0);

	}
void functionEntry(qint64 scriptId ) 
{
	if (scriptId != -1)
	{
		QScriptContextInfo* ctx = new QScriptContextInfo(engine()->currentContext());
		QString hhh = QString::number(scriptId);
		QString hhh2 = QString::number(ctx->scriptId());
		id_func = scriptId;
		engine();
	}

		 //engine()->globalObject()
}
void contextPush()
{
	QString hh = engine()->currentContext()->toString();
	cont_list.push_back(hh);
}
void contextPop()
{
	QString hh = engine()->currentContext()->toString();
	cont_list.pop_back();
}

void functionExit(qint64 scriptId, const QScriptValue & returnValue)
{
	QScriptContext* ctx = engine()->currentContext();
	QScriptContextInfo info(ctx);
	QString h = info.fileName();
	QString hh = info.functionName();
	QString jj = ctx->toString();
	QString jh = returnValue.toString();
	QString jjf = "dsd";
}
private:
	qint64 id_func;
	QStringList cont_list;
};*/

MyMsg::MyMsg(QString _text):QMessageBox(QMessageBox::Information,"Смена режима работы",""),text(_text),i(3)
{
	
	updateTimer = new QTimer();
	setText(text+"\n будет выполнен через "+QString::number(i)+" секунды");
	setWindowFlags(Qt::SubWindow);
	setFont(instruments::firstFont());
	connect(updateTimer,SIGNAL(timeout()),this,SLOT(updateText()));
	updateTimer->start(1000);
}

void MyMsg::updateText()
{
	i--;
	if(i==0)
	{
		updateTimer->stop();
		accept();
	}
	else 
	{
		setText(text+"\n будет выполнен через "+QString::number(i)+" секунды");
		update();
	}
}

void mainExecThread::run()
{
		::CoInitialize(0);

		srv = boost::shared_ptr<comappLib::MApplication>(new comappLib::MApplication);
		QString srv_con_par = ITCObject::Instance().readServerConnectParam();
		QString con_str = srv_con_par + "{b50a71db-c4a7-4551-8d14-49983566afee}";	

		srv2 = boost::shared_ptr<comapp2Lib::MApplication>(new comapp2Lib::MApplication);
		QString srv2_con_par = ITCObject::Instance().readServer2ConnectParam();
		QString con_str2 = srv2_con_par + "{3158df8d-954e-407f-a6ab-ae135f387102}";	

		srv_con_par.chop(1);
		flag = true;
		while(flag)
		{
			WaitForSingleObject(ITCObject::Instance().mainThreadStartExe,INFINITE);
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
						Sleep(10);
						QApplication::processEvents(QEventLoop::EventLoopExec);
					}
				}
					break;
				case mth_exe_mode::CONNECT_SERVER:
				{
					int ask_code=-1;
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

					if(ask_code == QDialog::Rejected)
						break;
					if(ask_code != 2)
					{
						QMetaObject::invokeMethod(&LOGSMODEL::Instance(), "setImageText", Qt::DirectConnection, Q_ARG(QString," Подключение ко второму серверу..."));
						ask_code = -1;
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
					}
					if(ask_code == QDialog::Rejected)
						break;
					/* 
					 * Между QAxServer и QAxObject можно передавать только ссылки, а между разнмыи потоками только указатели.
					 * Т. к. окна создаются в потоке графики, сигналы на их создание нужно передать в другой поток, поэтому создан промежуточный объект slotObject
					 * Он принимает сигналы от QAxObject и перенаправляет их в поток графики в ITCObject с помощью QMetaObject::invokeMethod
					 */
					slotObject slot_obj;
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
						connect(srv.get(), SIGNAL(toProtocols(QString)),			 &LOGSMODEL::Instance(), SLOT(addProtocol(QString)));
						connect(srv.get(), SIGNAL(toLogs(QString)),					 &LOGSMODEL::Instance(), SLOT(addLog(QString)));
						connect(srv.get(), SIGNAL(toLogsList(QVariantList)),		 &LOGSMODEL::Instance(), SLOT(addLogList(QVariantList)));

						instruments::makeConnectsToServer(srv.get(),&ITCObject::Instance());
						LOGSMODEL::Instance().statusChangeToFile(srv->time_stamp());
						
						srv_doc = srv->generateDocumentation();
						
						if(!LOGSMODEL::Instance().isConsoleMode())
						{
							connect(srv.get(), SIGNAL(emitAskReconnect(QString, int&)),	&slot_obj,	SLOT(askReconnect(QString, int&)), Qt::DirectConnection);
							connect(srv.get(), SIGNAL(QueryOption(QString, int&)),		&slot_obj,	SLOT(queryOption(QString, int&)), Qt::DirectConnection);
							//Передача IP клиента серверу для репликации БД
							srv->add_client_IP(LOGSMODEL::Instance().getDBAddress());
					
							connect(srv.get(), SIGNAL(client_list_updated(QStringList)), &LOGSMODEL::Instance(), SLOT(reconfigRS(QStringList)));
	
							LOGSMODEL::Instance().Init(srv->get_client_IP_list());

							//false - если только пользователь подтвердил выход из программы, при ошибке подключения к монитору
						}
						else
							connect(srv.get(), SIGNAL(emitAskReconnect(QString, int&)), &ITCObject::Instance(), SLOT(trap(QString, int&)), Qt::DirectConnection);

						QMetaObject::invokeMethod(&LOGSMODEL::Instance(), "setImageText", Qt::DirectConnection, Q_ARG(QString," Подключение к монитору МКО..."));
						if(flag = srv->connect_to_monitor())
						{
							ITCObject::Instance().setModules(srv->Modules());
							ITCObject::Instance().setOptModules(srv->Modules());
							ITCObject::Instance().setDepModules(srv->Modules());
						}
					}

					if(!srv2->isNull())
					{
						connect(srv2.get(), SIGNAL(emitAskReconnect(QString, int&)),	&slot_obj,				 SLOT(askReconnect(QString, int&)), Qt::DirectConnection);
						connect(srv2.get(), SIGNAL(QueryOption(QString, int&)),		&slot_obj,				 SLOT(queryOption(QString, int&)), Qt::DirectConnection);

						connect(srv2.get(), SIGNAL(toProtocols(QString)),			 &LOGSMODEL::Instance(), SLOT(addProtocol(QString)));
						connect(srv2.get(), SIGNAL(toLogs(QString)),					 &LOGSMODEL::Instance(), SLOT(addLog(QString)));
						connect(srv2.get(), SIGNAL(toLogsList(QVariantList)),		 &LOGSMODEL::Instance(), SLOT(addLogList(QVariantList)));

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
					QString show_values = "";

					bool logging = false;
					ITCObject::Instance().readStructure(name, head, values, show_values, logging);

					if(head != "")
					{
						bool found1 = false;
						bool found2 = false;
						QString tmp_head = head;
						if (tmp_head.endsWith("()"))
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
							LOGSMODEL::Instance().addProtocol(time + " Директива не найдена. Проверьте конфигурацию серверов");
							SetEvent(ITCObject::Instance().mainThreadStopExe);
							break;
						}
						if(logging)
							LOGSMODEL::Instance().addProtocol(time + " Выполняется директива "+name+"("+show_values+")");
						QVariant res = found1 ? srv->dynamicCall(head.toAscii(),values) : srv2->dynamicCall(head.toAscii(),values);
						if(logging)
							instruments::makeProtocolMessage(time+" "+name+"("+show_values+")",res);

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
};

void mainExecThread::stopThread()
{
	event_flag = false;
	flag = false;
	SetEvent(ITCObject::Instance().mainThreadStartExe);
}

void mainExecThread::startEventLoop()
{
	event_flag = true;
	mode = mth_exe_mode::EVENT_LOOP;
	SetEvent(ITCObject::Instance().mainThreadStartExe);
}

void mainExecThread::exe()
{
	ITCObject::Instance().getMainExecThread()->setMode(mth_exe_mode::NORMAL);
	SetEvent(ITCObject::Instance().mainThreadStartExe);
	WaitForSingleObject(ITCObject::Instance().mainThreadStopExe,INFINITE);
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
	ITCObject::Instance().getMainExecThread()->setMode(mth_exe_mode::TIME_MARK);
	SetEvent(ITCObject::Instance().mainThreadStartExe);
	WaitForSingleObject(ITCObject::Instance().mainThreadStopExe,INFINITE);
	return srv_time;
}
void DialogExecThread::run()
{	
	flag =true;
	while(flag)
	{
		WaitForSingleObject(ITCObject::Instance().dialogThreadExec,INFINITE);

		if(!flag) break;

		ITCObject::Instance().getMainExecThread()->exe();

		QMetaObject::invokeMethod(&ITCObject::Instance(),"execFinishDM");
	}
}
void DialogExecThread::stopThread()
{
	flag = false;
	SetEvent(ITCObject::Instance().dialogThreadExec);
}

void AutoExecThread::run()
{
	flag = true;
	debug = false;
	user_ready = false;
	returnFromDialog = false;
	exception_msg = true;

	//Заполнение таблицы локальных операторов
	fs_map.insert("ДИАЛОГ",			AutoExecThread::toDialog);
	fs_map.insert("ВЫХОД",			AutoExecThread::exit);
	fs_map.insert("СТОП",			AutoExecThread::stop);
	fs_map.insert("ВЫПОЛНИТЬ",		AutoExecThread::execScript);
	fs_map.insert("ВВЕСТИ",			AutoExecThread::inInform);
	fs_map.insert("ВЫВЕСТИ",		AutoExecThread::printText);
	fs_map.insert("ALT",			AutoExecThread::alternative);
	fs_map.insert("ВЫВЕСТИ_В_ФАЙЛ",	AutoExecThread::textToFile);
	fs_map.insert("ОЖИДАНИЕ",		AutoExecThread::waitTime);
	fs_map.insert("ПРОПУСТИТЬ_НПК",	AutoExecThread::skipNPK);
	fs_map.insert("ПРЕОБРАЗОВАТЬ",	AutoExecThread::convertTime);
	fs_map.insert("ВОССТАНОВИТЬ",	AutoExecThread::restoreVars);
	fs_map.insert("ЗАПОМНИТЬ",		AutoExecThread::storeVars);

	
	//Ждем окончания чтения XML с директивами и получаем список директив
	////////////////////////////////////////////////////////////////////////
	//WaitForSingleObject(ITCObject::Instance().autoThreadExec,INFINITE);
	com_map = XMLReader::Instance().getCommands();
	////////////////////////////////////////////////////////////////////////
	//Чтение списка счетчиков наработки
	////////////////////////////////////////////////////////////////////////
	IndicatorsReader ind_reader;
	if(ind_reader.read(QCoreApplication::applicationDirPath()+"/indicators.xml"))
		indicators = ind_reader.getIndicators();

	/*if(!ind_reader.read(QCoreApplication::applicationDirPath()+"/indicators.xml"))
		LOGSMODEL::Instance().addProtocol("Ошибка чтения файла признаков!");
	else
		indicators = ind_reader.getIndicators();*/

	////////////////////////////////////////////////////////////////////////
	
	//Чтение значений сохраненных переменных
	vars_settings	= new QSettings(QCoreApplication::applicationDirPath()+"/values.vars",QSettings::IniFormat);

	time_map.insert("мс",	1);
	time_map.insert("с",	1000);
	time_map.insert("мин",	60000);
	time_map.insert("час",	1440000);
	
	while(flag)
	{
		//Ожидание запуска скрипта
		WaitForSingleObject(ITCObject::Instance().autoThreadExec,INFINITE);
		
		QScriptEngine local_engine;
		//local_engine.setAgent(new MyAgent(&local_engine));
		if(!flag) break;
		if(!debug) 
			setEngine(&local_engine);

		stopped = false;
		mutex.lock();
	
		evaluateFile(ITCObject::Instance().getFilePath(), engine);

		mutex.unlock();

		emit execFinishAM(stopped);
	}
}

void AutoExecThread::toDM()
{
	SetEvent(ITCObject::Instance().backToAM);
	toDialog(NULL,0);
}

void AutoExecThread::resume()
{
	debug ? userDialogClosed() : SetEvent(ITCObject::Instance().serverErrorEvent);
}
void AutoExecThread::restartLC()
{
	instruments::exe_com(last_com.value("name").toString(),last_com.value("head").toString(),last_com.value("values").toList(),last_com.value("show_values").toString(),true);
	resume();
}

void AutoExecThread::stopThread()
{
	flag = false;
	SetEvent(ITCObject::Instance().autoThreadExec);
}


void AutoExecThread::setAutoModeLC(QString name,QString head,QVariantList values,QString show_values)
{
	last_com.insert("name",			name);
	last_com.insert("head",			head);
	last_com.insert("values",		values);
	last_com.insert("show_values",	show_values);
}

void AutoExecThread::stopEvaluate()
{
	stopped = true;
	engine->clearExceptions();
	engine->abortEvaluation();
	LOGSMODEL::Instance().addProtocol("Прекращение выполнения текущего процесса и всех вызвавших его процессов");
	resume();
}

QScriptValue AutoExecThread::execFunction(QScriptContext* ctx, QScriptEngine*eng)
{
	QScriptValue params = ctx->callee().property("prototype");
	QString name = params.property("name").toString();
	QString head = params.property("head").toString();
	
	QVariantList values;
	QString show_values = "";
	
	//Чтение аргументов функции
	////////////////////////////////////////////////////////////////////////
	for(int i=0;i<ctx->argumentCount();i++)
	{
		values.append(ctx->argument(i).toVariant());
		show_values += (instruments::QScriptValueToString(ctx->argument(i))+",");
	}
	show_values.chop(1);
	////////////////////////////////////////////////////////////////////////

	//Сохранение имени команды и её параметров(как последней ушедшей на исполнение)
	ITCObject::Instance().getAutoExecThread().setAutoModeLC(name, head, values, show_values);

	QVariant res = instruments::exe_com(name, head, values, show_values, true);

	return res.toInt();
}

void AutoExecThread::connectFunctionToEngine(QScriptEngine* eng,QString name,QString header,QScriptEngine::FunctionSignature fs,const QScriptValue::PropertyFlags &flags)
{
	QScriptValue paramProto = eng->newObject();
	
	paramProto.setProperty("name",name);
	paramProto.setProperty("head",header);
	
	eng->globalObject().setProperty(name,eng->newFunction(fs,paramProto),flags);
}

void AutoExecThread::setVarValue(const QString& name,QVariant value)
{
	vars_settings->setValue(name,value);
	vars_settings->sync();
}

QVariant AutoExecThread::getVarValue(const QString& name,bool* ok)
{
	*ok = vars_settings->contains(name);
	return vars_settings->value(name);
}

QScriptValue AutoExecThread::execScript(QScriptContext* ctx, QScriptEngine*eng)
{
	if(ctx->argumentCount()== 0)
	{
		LOGSMODEL::Instance().addProtocol("Ошибка выполнения директивы: незадано имя файла.");
		return false;
	}
	ITCObject::Instance().getAutoExecThread().evaluateFile(QString("%1/%2.js").arg(ITCObject::Instance().getAutoExecThread().getCurPath()).arg(ctx->argument(0).toString()),eng);

	return true;
}

QScriptValue AutoExecThread::inInform(QScriptContext* ctx, QScriptEngine*eng)
{
	short n = ctx->argumentCount();
	/* Ожидается что будет введено:
	 * 1)имя переменной(которой будет присвоено значение)
	 * 2)введенное значение переменной
	 * 3)алгоритм проверки правильности введенного значения (может отсутствовать, при отсутствии все введенные значения считаются допустимыми)
	 */
	if(n<2||n>3)
	{
		LOGSMODEL::Instance().addProtocol(QString("Ошибка выполнения директивы: неверное количество входных параметров(%1 минимальное количество 2 без условия и 3 с условием)").arg(n));
		return false;  
	}        
	QString text = ctx->argument(0).toString();
	QString name = ctx->argument(1).toString();
	
	QString reg_limit = "";

	if(n!=3)
		reg_limit = "true;";
	else
		 reg_limit = ctx->argument(2).toString();

	LOGSMODEL::Instance().addProtocol(QString("Выполняется оператор ВВЕСТИ(\"%1\",\"%2\",\"%3\")").arg(text).arg(name).arg(reg_limit));
	if(LOGSMODEL::Instance().isConsoleMode())
	{
		LOGSMODEL::Instance().strToTestFile("Невозможно выполенение оператора выбора в консольном режиме");
		return false;
	}
	/* Вызов окна ввода данных и ожидание ввода данных пользователем.
	 * Это необходимо из-за невозможности вызова графических элементов вне основного потока приложения
	 */
	////////////////////////////////////////////////////////////////////////////////////////////////////
	QMetaObject::invokeMethod(&ITCObject::Instance(), "inputValue", Qt::QueuedConnection, Q_ARG(QString, text), Q_ARG(QString, name), Q_ARG(QString, reg_limit));
	ITCObject::Instance().getAutoExecThread().waitUser(ITCObject::Instance().inputDataEvent);
	////////////////////////////////////////////////////////////////////////////////////////////////////

	QVariant res = ITCObject::Instance().readRes();

	LOGSMODEL::Instance().addProtocol("Было введено " + res.toString());
	
	return instruments::QVariantToScriptValue(res, eng);
}


void AutoExecThread::waitUser(HANDLE hHandle, bool to_dialog_mode)
{


	if(!debug)
		WaitForSingleObject(hHandle, INFINITE);
	else
	{
		bool& flag = to_dialog_mode ? returnFromDialog : user_ready;
		while(!flag)
		{
			QCoreApplication::processEvents();
			Sleep(100);
		}
		flag = false;
	}
}

QScriptValue AutoExecThread::printText(QScriptContext *ctx, QScriptEngine *eng)
{
	LOGSMODEL::Instance().addProtocol(ctx->argument(0).toString());
	return QScriptValue();
}

QScriptValue AutoExecThread::alternative(QScriptContext *ctx, QScriptEngine *eng)
{
	if(LOGSMODEL::Instance().isConsoleMode())
	{
		LOGSMODEL::Instance().strToTestFile("Невозможно выполенение оператора выбора в консольном режиме");
		return false;
	}
	QVariantMap lc_map	= ITCObject::Instance().getAutoExecThread().getAutoModeLC();
	QString tmp_lc		= lc_map.value("name").toString()+"("+lc_map.value("show_values").toString()+")";
	
	//Вызов окна выбора альтернативы продолжения выполнения директивы
	QMetaObject::invokeMethod(&ITCObject::Instance(), "serverError", Qt::QueuedConnection, Q_ARG(QString, "Ошибка оператора: " + tmp_lc));
	
	ITCObject::Instance().getAutoExecThread().waitUser(ITCObject::Instance().serverErrorEvent);

	return ITCObject::Instance().readRes().toBool();
}

void AutoExecThread::evaluateFile(QString fileName, QScriptEngine* _engine)
{
	QString previousPath = getCurPath();
	setCurPath(fileName.left(fileName.lastIndexOf('/')));
	if(!QFile::exists(fileName))
		return LOGSMODEL::Instance().addProtocol(QString("Ошибка: не найден файл %1").arg(fileName));

	QString tmp_str = debug ? "отлаживание" : "выполнение";
	LOGSMODEL::Instance().addProtocol(QString("%1 Начато %2 файла %3").arg(ITCObject::Instance().getServerTime()).arg(tmp_str).arg(fileName));

	_engine->evaluate(instruments::readFile(fileName),fileName);
	if(!exception_msg)
		protocolEngineErrors(_engine);
	exception_msg = true;
	LOGSMODEL::Instance().addProtocol(QString("%1 Завершено %2 файла %3").arg(ITCObject::Instance().getServerTime()).arg(tmp_str).arg(fileName));

	setCurPath(previousPath);
}

QScriptValue AutoExecThread::toDialog(QScriptContext* ctx, QScriptEngine*eng)
{
	if(LOGSMODEL::Instance().isConsoleMode())
	{
		LOGSMODEL::Instance().strToTestFile("Невозможно выполенение оператора перехода в диалоговый режим в консольном режиме.");
		return false;
	}
	if(ITCObject::Instance().getAutoExecThread().isDebug())
		QMetaObject::invokeMethod(&ITCObject::Instance(),"setDebuggerBlock",Qt::QueuedConnection,Q_ARG(bool,true));

	QMetaObject::invokeMethod(&ITCObject::Instance(),"changemode",Qt::DirectConnection,Q_ARG(QString,instruments::dialPN()));
	ITCObject::Instance().getAutoExecThread().waitUser(ITCObject::Instance().backToAM,true);
	
	return true;
}

QScriptValue AutoExecThread::exit(QScriptContext* ctx, QScriptEngine*eng)
{
	if(LOGSMODEL::Instance().isConsoleMode())
		LOGSMODEL::Instance().strToTestFile("Оператор окончания процесса (остановки исполнения очереди) в консольном режиме игнорируется.");
	else
	{
		eng->clearExceptions();
		eng->abortEvaluation();
	}
	return true;
}

QScriptValue AutoExecThread::stop(QScriptContext* ctx, QScriptEngine*eng)
{
	ITCObject::Instance().getAutoExecThread().stopEvaluate();
	return true;
}

void AutoExecThread::connectVarsToEngine(QScriptEngine* _engine)
{
	_engine->globalObject().setProperty("НОРМА", 0, QScriptValue::ReadOnly);

	_engine->globalObject().setProperty("МКО_БУФЕР",_engine->newFunction(AutoExecThread::getMkoBuf),QScriptValue::PropertyGetter);

	//Подключение всех счетчиков наработки к МИИП для отображения и использования их в скриптах
	for(QMap<QString,QStringList>::iterator i = indicators.begin(); i!=indicators.end(); ++i)
	{
		QStringList tmp_list = indicators.value(i.key());
			connectFunctionToEngine(_engine,i.key(),tmp_list.takeFirst(),AutoExecThread::readProperty,QScriptValue::PropertyGetter);
	
		if(!tmp_list.isEmpty())
			connectFunctionToEngine(_engine,i.key(),tmp_list.takeFirst(),AutoExecThread::writeProperty,QScriptValue::PropertySetter);
	}
	
	//Подключение всех локальных директив к МИИП для использования их в скриптах
	for(str_fs_map::iterator i = fs_map.begin();i!=fs_map.end(); ++i)
		_engine->globalObject().setProperty(i.key(),_engine->newFunction(fs_map.value(i.key())),QScriptValue::ReadOnly);

	//Подключение всех не локальных директив к МИИП для использования их в скриптах
	for(str_map::iterator i=com_map.begin();i!=com_map.end(); ++i)
	{
		if(!fs_map.contains(i.key()))
			connectFunctionToEngine(_engine,i.key(),i.value(),AutoExecThread::execFunction,QScriptValue::ReadOnly);
	}
}
void AutoExecThread::setEngine(QScriptEngine* _engine)
{
	mutex.lock();
	
	connectVarsToEngine(_engine);
	
	engine = _engine;

	mutex.unlock();
}

QScriptValue AutoExecThread::getMkoBuf(QScriptContext* ctx, QScriptEngine*eng)
{
	return instruments::QVariantListToJsIntArray(instruments::exe_com("МКО_БУФЕР","MKO_buf()").toList(),eng);
}

QScriptValue AutoExecThread::readProperty(QScriptContext* ctx, QScriptEngine*eng)
{
	QScriptValue params = ctx->callee().property("prototype");
	return instruments::QVariantToScriptValue(instruments::exe_com(params.property("name").toString(),params.property("head").toString()),eng);
}

QScriptValue AutoExecThread::writeProperty(QScriptContext* ctx, QScriptEngine*eng)
{
	QScriptValue params = ctx->callee().property("prototype");
	QVariantList values;
	values.push_back(ctx->argument(0).toVariant());
	return instruments::QVariantToScriptValue(instruments::exe_com(params.property("name").toString(),params.property("head").toString()),eng);
}

QScriptValue AutoExecThread::textToFile(QScriptContext* ctx, QScriptEngine*eng)
{
	short n =ctx->argumentCount();
	/* Ожидается что будет введено:
	 * 1)имя файла протокола
	 * 2)текст протокола
	 */
	if(n!=2)
	{
		errorToProtocol(n);
		return false;
	}

	QString fname = ctx->argument(0).toString();

	QFile file(fname);
	QDir file_dir = QFileInfo(file).absoluteDir();
	if(!file_dir.exists())
		file_dir.mkpath(file_dir.path());
	if(!file.open(QIODevice::WriteOnly))
	{
		LOGSMODEL::Instance().addProtocol("Невозможно записать данные в файл.");
		return false;
	}
	file.write(ctx->argument(1).toString().toAscii());
	file.close();
	return true;
}

QScriptValue AutoExecThread::waitTime(QScriptContext* ctx, QScriptEngine*eng)
{
	short n =ctx->argumentCount();
	 /* Ожидается что будет введено:
	 * 1)время ожидания
	 * 2)размерность
	 */
	if(n!=2)
	{
		errorToProtocol(n);
		return false;
	}

	QMap<QString,int> map = ITCObject::Instance().getAutoExecThread().getTimeMap();
	QString k_str = ctx->argument(1).toString();
	if(!map.contains(k_str))
	{
		LOGSMODEL::Instance().addProtocol("Ошибка выполнения директивы: неправильно задан тип времени");
		return false;
	}
	int t = ctx->argument(0).toInt32();
	if(t<=0)
	{
		LOGSMODEL::Instance().addProtocol("Ошибка выполнения директивы: время не может быть отрицательным");
		return false;
	}
	Sleep(map.value(k_str)*t);
	return true;
}

QScriptValue AutoExecThread::convertTime(QScriptContext* ctx, QScriptEngine*eng)
{
	short n =ctx->argumentCount();
	/* Ожидается что будет введено:
	 * 1)имя входной переменной или минутного счетчика
	 * 2)имя выходной переменной 
	 */
	if(n!=2)
		errorToProtocol(n);
	else
	{
		QScriptValue sv_time = ctx->thisObject().property(ctx->argument(0).toString());
		if(sv_time.isNumber())
		{
			int time = sv_time.toInt32();
			return QTime(time/60,time%60).toString("hh час mm мин");
		}
		else
			LOGSMODEL::Instance().addProtocol("Ошибка выполнения директивы: несоответствии типа входной переменной.");
	}
	return "";
}

QScriptValue AutoExecThread::restoreVars(QScriptContext* ctx, QScriptEngine*eng)
{	
	QString param_values = "";

	short n = ctx->argumentCount();
	
	/* Ожидается что будет введено:
	 * 1)массив имен перевенных, значения которых подлежат загрузки из файла
	 */
	if(n!=1)
	{
		errorToProtocol(n);
		return false;
	}

	//Перевод данных файла с сохраненными значениями переменных в данные скрипта и запись их в именнованные переменные
	///////////////////////////////////////////////////////////////////////////////////////////////////////////////////

	foreach(QString name,ctx->argument(0).toVariant().toStringList())
	{
		bool ok = true;
		QVariant val = ITCObject::Instance().getAutoExecThread().getVarValue(name,&ok);
		if(!ok)
		{
			LOGSMODEL::Instance().addProtocol("Ошибка выполнения директивы: Нет переменной "+name+"");
			return false;
		}
		QScriptValue sc_val = instruments::QVariantToScriptValue(val,eng);
		eng->globalObject().setProperty(name,sc_val);
		param_values += QString("%1 = %2, ").arg(name).arg(instruments::QScriptValueToString(sc_val));
	}
	///////////////////////////////////////////////////////////////////////////////////////////////////////////////////

	param_values.chop(1);

	LOGSMODEL::Instance().addProtocol("Операция восстановления значений: "+param_values);
	return true;
}

QScriptValue AutoExecThread::storeVars(QScriptContext* ctx, QScriptEngine*eng)
{
	short n = ctx->argumentCount();
	
   /* Ожидается что будет введено:
	* 1)массив имен перевенных, значения которых подлежат сохранению в файл
	*/
	if(n!=1)
	{
		errorToProtocol(n);
		return false;
	}

	QString param_values = "";
	//Перевод данных скрипта с значениями переменных в данные файла
	///////////////////////////////////////////////////////////////////////////////////////////////////////////////////

	foreach(QString name, ctx->argument(0).toVariant().toStringList())
	{
		QScriptValue sc_val = ctx->thisObject().property(name);
		if(!sc_val.isValid())
			LOGSMODEL::Instance().addProtocol(QString("Отсутствует переменная с именем: %1. Операция сохранения значения переменной невозможна.").arg(name));
		else
		{
			ITCObject::Instance().getAutoExecThread().setVarValue(name,sc_val.toVariant());
			param_values+=QString("%1 = %2,").arg(name).arg(instruments::QScriptValueToString(sc_val));
		}
	}
	///////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	if(!param_values.isEmpty())
	{
		param_values.chop(1);
		LOGSMODEL::Instance().addProtocol("Операция сохранения значений: "+param_values);
	}
	return true;
}

QScriptValue AutoExecThread::skipNPK(QScriptContext* ctx, QScriptEngine*eng)
{
		return true;
}
void AutoExecThread::protocolEngineErrors(QScriptEngine* eng)
{
	if(eng->hasUncaughtException())
	{
		QScriptValue exp = eng->uncaughtException();
		LOGSMODEL::Instance().addProtocol(QString("Ошибка в файле %1 в строке %2;%3").arg(exp.property(QLatin1String("fileName")).toString())
																					 .arg(exp.property(QLatin1String("lineNumber")).toInt32())
																					 .arg(exp.property(QLatin1String("message")).toString()));
	}
}

void DataStructure::setUserThreadMode(th_mode md)
{
	if(md==th_mode::AM)
		LOGSMODEL::Instance().addProtocol("Текущий режим: автоматический.");
	else
		LOGSMODEL::Instance().addProtocol("Текущий режим: диалоговый.");
}

void DataStructure::writeStructure(QString _name, QString _head, QVariantList _values,QString _show_values,bool _logging)
{
	mutex.lock();
	
	name = _name;
	head = _head; 
	values = _values;
	show_values = _show_values;
	logging = _logging;

	mutex.unlock();
}

void DataStructure::readStructure(QString& _name,QString& _head, QVariantList& _values,QString& _show_values,bool& _logging)
{
	mutex.lock();
	
	_name			= name;
	_head			= head;
	_values			= values;
	_show_values	= show_values;
	_logging		= logging;

	mutex.unlock();
}

void DataStructure::changeDeviceStatus(QString device, QString Msg,QString time)
{
	emit makeToastMsg(device,Msg);
	MKPASTATE::Instance().SetModuleState(device, Msg);
	LOGSMODEL::Instance().statusChangeToFile(time);
}

void DataStructure::writeRes(QVariant _serverResult)
{
	mutex.lock();

	serverResult = _serverResult;

	mutex.unlock();
}

QVariant DataStructure::readRes()
{
	return serverResult;
}

void DataStructure::updateModuleList()
{
	main_th.setMode(mth_exe_mode::UPDATE_MODULES_LIST);
	SetEvent(ITCObject::Instance().mainThreadStartExe);
}

void DataStructure::testModules()
{
	main_th.setMode(mth_exe_mode::TEST_MODULES);
	SetEvent(ITCObject::Instance().mainThreadStartExe);
}

void DataStructure::getModulesStatus()
{
	main_th.setMode(mth_exe_mode::QUERY_MODULES_STATUS);
	SetEvent(ITCObject::Instance().mainThreadStartExe);
}

void DataStructure::sendDepModules()
{
	main_th.setMode(mth_exe_mode::SET_DEP_MODULES);
	SetEvent(ITCObject::Instance().mainThreadStartExe);
}

void DataStructure::setConnectToServer()
{
	main_th.setMode(mth_exe_mode::CONNECT_SERVER);
	SetEvent(ITCObject::Instance().mainThreadStartExe);
}

void DataStructure::acceptConnectionToServer(bool _result)
{
	allConnections	= true;
	scResult		= _result;
}

void slotObject::askReconnect(QString msg, int& code)
{
	code = 2;
	QMetaObject::invokeMethod(&ITCObject::Instance(),"askReconnect",Qt::DirectConnection,Q_ARG(int*,&code),Q_ARG(QString,msg));
	WaitForSingleObject(ITCObject::Instance().connectToServer,INFINITE);
}

void slotObject::queryOption(QString msg, int &flag)
{
	flag = 0;
	QMetaObject::invokeMethod(&ITCObject::Instance(),"userAccept",Qt::DirectConnection,Q_ARG(int*,&flag),Q_ARG(QString,msg));
	WaitForSingleObject(ITCObject::Instance().connectToServer,INFINITE);
}

