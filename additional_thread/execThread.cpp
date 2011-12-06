
#include "execThread.h"

#include "../common_functions/instruments.h"
#include "../mod_testing/init_dialog.h"
#include "../xmlreader/myxmlreader.h"
#include "../MKPA_state.h"
#include <QScriptContextInfo>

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
		flag =true;
		::CoInitialize(0);
		//HRESULT hr = ::CoInitializeEx(0,COINIT_MULTITHREADED);

		srv = boost::shared_ptr<comappLib::MApplication>(new comappLib::MApplication);
		QString con_str = ITCObject::Instance().readServerConnectParam() + "{b50a71db-c4a7-4551-8d14-49983566afee}";
		while(flag)
		{
			WaitForSingleObject(ITCObject::Instance().mainThreadStartExe,INFINITE);
			mutex.lock();
			
			switch (mode)
			{
				case mth_exe_mode::EVENT_LOOP:
				{
					while(event_flag)
					{
						Sleep(200);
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
						if ((ITCObject::Instance().readServerConnectParam() != QString()) && (srv->isNull()))
							srv->setControl(con_str);
					#endif

					while(srv->isNull())
					{
						QMetaObject::invokeMethod(&ITCObject::Instance(),"askReconnect",Qt::DirectConnection,Q_ARG(int*,&ask_code),Q_ARG(QString,"сервер"));
						WaitForSingleObject(ITCObject::Instance().connectToServer,INFINITE);
						if(ask_code == QDialog::Rejected)
						{
							flag = false;
							break;
						}
						if(ask_code == 2)
						{
							ITCObject::Instance().acceptConnectionToServer(false);
							break;
						}
				
						srv->setControl(con_str);
					}
					if(flag&&ask_code!=2)
					{
						slotObject slot_obj;
						connect(srv.get(), SIGNAL(emitAskReconnect(QString, int&)),&slot_obj,SLOT(askReconnect(QString, int&)), Qt::DirectConnection);
						connect(srv.get(), SIGNAL(QueryOption(QString, bool&)),&slot_obj,SLOT(queryOption(QString, bool&)), Qt::DirectConnection);

						connect(srv.get(),SIGNAL(toProtocols(QString)),&LOGSMODEL::Instance(),SLOT(addProtocol(QString)));
						connect(srv.get(),SIGNAL(toLogs(QString)),&LOGSMODEL::Instance(),SLOT(addLog(QString)));
						instruments::makeConnectsToServer(srv.get(),&ITCObject::Instance());
						connect(srv.get(),SIGNAL(client_list_updated(QStringList)),LOGSMODEL::Instance().db,SLOT(reconfigRS(QStringList)));
						srv->add_client_IP(LOGSMODEL::Instance().db->getIP());
						if(flag = srv->connect_to_monitor())
						{
							ITCObject::Instance().setModules(srv->Modules());
							ITCObject::Instance().setOptModules(srv->Modules());
							ITCObject::Instance().setDepModules(srv->Modules());
							ITCObject::Instance().acceptConnectionToServer(!srv->isNull());
						}
					}
				}
				break;
				case mth_exe_mode::TEST_MODULES:
				{		
					try
					{
						srv->TestModules(ITCObject::Instance().getOptModules());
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
				break;
				case mth_exe_mode::QUERY_MODULES_STATUS:
					srv->getStatus();
				break;
				case mth_exe_mode::UPDATE_MODULES_LIST:
				{
					ITCObject::Instance().setModules(srv->Modules());
					SetEvent(ITCObject::Instance().mainThreadStopExe);	
				}
				break;
				case mth_exe_mode::BINDBUFFER:
				{
					ITCObject::Instance().writeRes(srv->MKO_buf(),"");
					SetEvent(ITCObject::Instance().mainThreadStopExe);
				}
				break;
				default:
				{
					QString name;
					QString head;
					QVariantList values;
					ITCObject::Instance().readStructure(name,head,values);
					if(head!="")
					{
						QString log_str = instruments::commandToStr(name,values);
						QString time = srv->time_stamp();
						LOGSMODEL::Instance().addProtocol(time + " Выполняется директива "+log_str);
						
						QVariant res = srv->dynamicCall(head.toAscii(),values);
						instruments::makeProtocolMessage(time+" "+log_str,res);
						ITCObject::Instance().writeRes(res,log_str);
					}
					SetEvent(ITCObject::Instance().mainThreadStopExe);
				}
			}	
			startEventLoop();
			mutex.unlock();
		}
		disconnect(srv.get(),SIGNAL(client_list_updated(QStringList)),LOGSMODEL::Instance().db,SLOT(reconfigRS(QStringList)));
		srv->remove_client_IP(LOGSMODEL::Instance().db->getIP());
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

void DialogExecThread::run()
{	
	flag =true;
	while(flag)
	{
		WaitForSingleObject(ITCObject::Instance().dialogThreadExec,INFINITE);

		if(!flag) break;

		mainExecThread::exe();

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
	
	flag =true;
	debug = false;
	com_map = XMLReader::Instance().getCommands();
	fs_map.insert("ДИАЛОГ",AutoExecThread::toDialog);
	fs_map.insert("ВЫХОД",AutoExecThread::exit);
	fs_map.insert("СТОП",AutoExecThread::stop);
	fs_map.insert("ВЫПОЛНИТЬ",AutoExecThread::execScript);
	fs_map.insert("ВВЕСТИ",AutoExecThread::inInform);
	fs_map.insert("ВЫВЕСТИ",AutoExecThread::printText);
	fs_map.insert("ALT",AutoExecThread::alternative);
	fs_map.insert("ВЫВЕСТИ_В_ФАЙЛ",AutoExecThread::textToFile);
	fs_map.insert("ОЖИДАНИЕ",AutoExecThread::waitTime);
	WaitForSingleObject(ITCObject::Instance().autoThreadExec,INFINITE);
	com_map = XMLReader::Instance().getCommands();
	this_engine = new QScriptEngine() ;
	setEngine(this_engine);
	
	time_map.insert("мс",1);
	time_map.insert("с",1000);
	time_map.insert("мин",60000);
	time_map.insert("час",1440000);

	while(flag)
	{
		WaitForSingleObject(ITCObject::Instance().autoThreadExec,INFINITE);
		mutex.lock();
		
		if(!flag) break;

		if(!debug) engine = this_engine;
		
		stopped = false;
		evaluateFile(ITCObject::Instance().getFilePath());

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
	SetEvent(ITCObject::Instance().serverErrorEvent);
}
void AutoExecThread::restartLC()
{
	QString log_str;
	instruments::exe_com(last_com.value("name").toString(),last_com.value("head").toString(),last_com.value("values").toList(),log_str);
	resume();
}

void AutoExecThread::stopThread()
{
	flag = false;
	SetEvent(ITCObject::Instance().autoThreadExec);
}


void AutoExecThread::setAutoModeLC(QString name,QString head,QVariantList values)
{
	last_com.insert("name",name);
	last_com.insert("head",head);
	last_com.insert("values",values);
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
	QString log_str;

	for(int i=0;i<ctx->argumentCount();i++)
		values.append(ctx->argument(i).toVariant());

	ITCObject::Instance().getAutoExecThread()->setAutoModeLC(name,head,values);

	QVariant res = instruments::exe_com(name,head,values,log_str);

	return res.toBool();
}

void AutoExecThread::connectDirectivesToEngine(QScriptEngine* eng,QString name,QString header)
{
	QScriptValue paramProto = eng->newObject();
	paramProto.setProperty("name",name);
	paramProto.setProperty("head",header);
	eng->globalObject().setProperty(name,eng->newFunction(AutoExecThread::execFunction,paramProto),QScriptValue::ReadOnly);
}

QScriptValue AutoExecThread::execScript(QScriptContext* ctx, QScriptEngine*eng)
{
	int n =ctx->argumentCount();
	if(n==0)
	{
		LOGSMODEL::Instance().addProtocol("Ошибка выполнения директивы: незадано имя файла.");
		return false;
	}
	evaluateFile(ITCObject::Instance().getAutoExecThread()->getCurPath()+"/"+ctx->argument(0).toString()+".js");
	return true;
}
QScriptValue AutoExecThread::inInform(QScriptContext* ctx, QScriptEngine*eng)
{
	int n =ctx->argumentCount();
	if(n!=3)
	{
		LOGSMODEL::Instance().addProtocol("Ошибка выполнения директивы: неверное количество входных параметров("+QString::number(n)+" вместо 3)");
		return false;
	}
	QMetaObject::invokeMethod(&ITCObject::Instance(),"inputValue",Qt::QueuedConnection,Q_ARG(QString, ctx->argument(0).toString()),Q_ARG(QString, ctx->argument(1).toString()),Q_ARG(QString, ctx->argument(2).toString()));
	WaitForSingleObject(ITCObject::Instance().inputDataEvent,INFINITE);
	ctx->thisObject().setProperty(ctx->argument(1).toString(),ITCObject::Instance().readRes(QString()).toString());
	//eng->globalObject().setProperty(ctx->argument(1).toString(),res.toString());
	
	return true;
}
QScriptValue AutoExecThread::printText(QScriptContext *ctx, QScriptEngine *eng)
{
	LOGSMODEL::Instance().addProtocol(ctx->argument(0).toString());
	return QScriptValue();
}
QScriptValue AutoExecThread::alternative(QScriptContext *ctx, QScriptEngine *eng)
{
	QString log_str;
	ITCObject::Instance().readRes(log_str);
	QMetaObject::invokeMethod(&ITCObject::Instance(),"serverError",Qt::QueuedConnection,Q_ARG(QString, "Ошибка оператора: "+log_str));
	WaitForSingleObject(ITCObject::Instance().serverErrorEvent,INFINITE);
	return ITCObject::Instance().readRes(log_str).toBool();
}

void AutoExecThread::evaluateFile(QString fileName)
{
	QString priviousPath = ITCObject::Instance().getAutoExecThread()->getCurPath();
	ITCObject::Instance().getAutoExecThread()->setCurPath(fileName.left(fileName.lastIndexOf('/')));
	LOGSMODEL::Instance().addProtocol("Начато выполнение файла "+fileName);
	ITCObject::Instance().getAutoExecThread()->getEngine()->evaluate(instruments::readFile(fileName),fileName);
	LOGSMODEL::Instance().addProtocol("Завершено выполнение файла "+fileName);
	ITCObject::Instance().getAutoExecThread()->setCurPath(priviousPath);
}
QScriptValue AutoExecThread::toDialog(QScriptContext* ctx, QScriptEngine*eng)
{
	if(ITCObject::Instance().getAutoExecThread()->isDebug())
		QMetaObject::invokeMethod(&ITCObject::Instance(),"setDebuggerBlock",Qt::QueuedConnection,Q_ARG(bool,true));
	QMetaObject::invokeMethod(&ITCObject::Instance(),"changemode",Qt::QueuedConnection,Q_ARG(QString,instruments::dialPN()));
	WaitForSingleObject(ITCObject::Instance().backToAM,INFINITE);
	return true;
}
QScriptValue AutoExecThread::exit(QScriptContext* ctx, QScriptEngine*eng)
{
	ITCObject::Instance().getAutoExecThread()->getEngine()->clearExceptions();
	ITCObject::Instance().getAutoExecThread()->getEngine()->abortEvaluation();

	return true;
}
QScriptValue AutoExecThread::stop(QScriptContext* ctx, QScriptEngine*eng)
{
	ITCObject::Instance().getAutoExecThread()->stopEvaluate();
	return true;
}
void AutoExecThread::setEngine(QScriptEngine* _engine)
{
	mutex.lock();

	_engine->globalObject().setProperty("МКО_БУФЕР",_engine->newFunction(AutoExecThread::getMkoBuf),QScriptValue::PropertyGetter);

	for(str_fs_map::iterator i = fs_map.begin();i!=fs_map.end();i++)
		_engine->globalObject().setProperty(i.key(),_engine->newFunction(fs_map.value(i.key())),QScriptValue::ReadOnly);

	for(str_map::iterator i=com_map.begin();i!=com_map.end();i++)
	{
		if(!fs_map.contains(i.key()))
			connectDirectivesToEngine(_engine,i.key(),i.value());
	}
	engine = _engine;

	mutex.unlock();
}

QScriptValue AutoExecThread::getMkoBuf(QScriptContext* ctx, QScriptEngine*eng)
{
	ITCObject::Instance().getMainExecThread()->setMode(mth_exe_mode::BINDBUFFER);
	SetEvent(ITCObject::Instance().mainThreadStartExe);
	WaitForSingleObject(ITCObject::Instance().mainThreadStopExe,INFINITE);
	return instruments::QVariantListToJsIntArray(ITCObject::Instance().readRes(QString()).toList(),
			ITCObject::Instance().getAutoExecThread()->getEngine());

}
QScriptValue AutoExecThread::textToFile(QScriptContext* ctx, QScriptEngine*eng)
{
	int n =ctx->argumentCount();
	if(n!=2)
	{
		LOGSMODEL::Instance().addProtocol("Ошибка выполнения директивы: неверное количество входных параметров("+QString::number(n)+" вместо 2)");
		return false;
	}
	QString fname = ctx->argument(0).toString().replace("/","\\");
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
	int n =ctx->argumentCount();
	if(n!=2)
	{
		LOGSMODEL::Instance().addProtocol("Ошибка выполнения директивы: неверное количество входных параметров("+QString::number(n)+" вместо 2)");
		return false;
	}

	QMap<QString,int> map = ITCObject::Instance().getAutoExecThread()->getTimeMap();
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
DataStructure::DataStructure(QObject*parent):QObject(parent),
											mainThreadStopExe(CreateEventA(0,false,false,"MThreadStopExe")),
											mainThreadStartExe(CreateEventA(0,false,false,"MThreadStartExe")),
											autoThreadExec(CreateEventA(0,false,false,"AutoExecThread")),
											dialogThreadExec(CreateEventA(0,false,false,"DialogExecThread")),
											serverErrorEvent(CreateEventA(0,false,false,"ErrorEvent")),
											devicesStatus(CreateEventA(0,false,false,"Status")),
											inputDataEvent(CreateEventA(0,false,false,"InputDataEvent")),
											backToAM(CreateEventA(0,false,false,"BackToAM")),
											connectToServer(CreateEventA(0,false,false,"connectToServer")),
											allConnections(false)

{	

	QDir appDir(QCoreApplication::applicationDirPath());
	if(!appDir.exists("StatusLogs"))
		appDir.mkdir("StatusLogs");
	statusLogFile = new QFile(QCoreApplication::applicationDirPath()+"/StatusLogs/"+QDate::currentDate().toString("dd.MM.yyyy")+"_statusLog.txt");
	statusLogFile->open(QIODevice::Append | QIODevice::Text);
}

void DataStructure::setUserThreadMode(th_mode md)
{
	if(md==th_mode::AM)
		LOGSMODEL::Instance().addProtocol("Текущий режим: автоматический.");
	else
		LOGSMODEL::Instance().addProtocol("Текущий режим: диалоговый.");
}

void DataStructure::writeStructure(QString _name, QString _head, QVariantList _values)
{
	mutex.lock();
	
	name = _name;
	head = _head; 
	values = _values;

	mutex.unlock();
}
void DataStructure::readStructure(QString& _name,QString& _head, QVariantList& _values)
{
	mutex.lock();
	
	_name = name;
	_head = head;
	_values = values;

	mutex.unlock();
}

void DataStructure::changeDeviceStatus(QString device, QString Msg,QString time)
{
	emit makeToastMsg(device,Msg);
	MKPASTATE::Instance().SetModuleState(device, Msg);
	statusChangeToFile(time);
}
void DataStructure::statusChangeToFile(const QString& time)
{
	QTextStream out(statusLogFile);
	out<<"Дата: "+QDate::currentDate().toString("dd.MM.yyyy")+";Время: "+time+"\n";
	QString str;
	for(int i=0;i<MKPASTATE::Instance().rowCount(QModelIndex());i++)
		str+=MKPASTATE::Instance().data(MKPASTATE::Instance().index(i,0),0).toString()
			+"="+MKPASTATE::Instance().data(MKPASTATE::Instance().index(i,1),0).toString()+"|";
	str.chop(1);
	out<<str+"\n";
}

void DataStructure::writeRes(QVariant _serverResult, QString _log_str)
{
	mutex.lock();

	serverResult = _serverResult;
	logStr = _log_str;

	mutex.unlock();
}
QVariant DataStructure::readRes(QString& _log_str)
{
	mutex.lock();

	_log_str = logStr;

	mutex.unlock();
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
	allConnections = true;
	scResult = _result;
}

void slotObject::askReconnect(QString msg, int& code)
{
	code = 2;
	QMetaObject::invokeMethod(&ITCObject::Instance(),"askReconnect",Qt::DirectConnection,Q_ARG(int*,&code),Q_ARG(QString,msg));
	WaitForSingleObject(ITCObject::Instance().connectToServer,INFINITE);
}
void slotObject::queryOption(QString msg, bool &flag)
{
	QMetaObject::invokeMethod(&ITCObject::Instance(),"userAccept",Qt::DirectConnection,Q_ARG(bool*,&flag),Q_ARG(QString,msg));
	WaitForSingleObject(ITCObject::Instance().connectToServer,INFINITE);
}