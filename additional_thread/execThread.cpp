
#include "execThread.h"

#include "../common_functions/instruments.h"
#include "../mod_testing/init_dialog.h"
#include <windows.h>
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
					#ifdef FAST_CONNECT_SERVER
						srv->setControl(con_str);
					#else
						if ((ITCObject::Instance().readServerConnectParam() != QString()) && (srv->isNull()))
							srv->setControl(con_str);
					#endif

						
					bool cancel_flag;
					while(srv->isNull())
					{
				
						//QMetaObject::invokeMethod(&ITCObject::Instance(),"askReconnect",Qt::DirectConnection,Q_ARG(int, ask_code),Q_ARG(QString, "сервер"));
						//WaitForSingleObject(ITCObject::Instance().connectToServer,INFINITE);
						int ask_code = ITCObject::Instance().emitAskReconnect("сервер");
						if(ask_code != QDialog::Accepted)
							break;
						//if(ask_code == 2)
						//	ITCObject::Instance().setCancelFlag();
				
						srv->setControl(con_str);
					}
					instruments::makeConnectsToServer(srv.get(),&ITCObject::Instance());
					if (!srv->connect_to_monitor())
						ITCObject::Instance().setCancelFlag();
					ITCObject::Instance().setModules(srv->Modules());
					ITCObject::Instance().setOptModules(srv->Modules());
					ITCObject::Instance().setDepModules(srv->Modules());
					ITCObject::Instance().acceptConnectionToServer(!srv->isNull());
					startEventLoop();
				break;
				case mth_exe_mode::TERMINATE:
					flag = false;
				break;
				case mth_exe_mode::TEST_MODULES:
					srv->TestModules(ITCObject::Instance().getOptModules());
					startEventLoop();
				break;
				case mth_exe_mode::SET_DEP_MODULES:
					srv->SetDepModules(ITCObject::Instance().getDepModules());
					startEventLoop();
				break;
				case mth_exe_mode::QUERY_MODULES_STATUS:
					srv->getStatus();
					startEventLoop();
				break;
				case mth_exe_mode::UPDATE_MODULES_LIST:
				{
					ITCObject::Instance().setModules(srv->Modules());
					SetEvent(ITCObject::Instance().mainThreadStopExe);	
					startEventLoop();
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
					startEventLoop();
				}
			}	
			mode = mth_exe_mode::EVENT_LOOP;
			mutex.unlock();
		}
		::CoUninitialize();
		this->finished();
};

void mainExecThread::stopThread()
{
	mode = mth_exe_mode::TERMINATE;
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
	this->finished();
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
	WaitForSingleObject(ITCObject::Instance().autoThreadExec,INFINITE);
	com_map = XMLReader::Instance().getCommands();
	this_engine = new QScriptEngine() ;
	setEngine(this_engine);
	
	while(flag)
	{
		WaitForSingleObject(ITCObject::Instance().autoThreadExec,INFINITE);
		mutex.lock();
		if(!flag) break;

		if(!debug)
			engine = this_engine;

		stopped = false;
		if(commandLIFO.count()==0)
			loadProgram();
		LOGSMODEL::Instance().addProtocol("Начато выполнение файла "+curFileName);
		while(commandLIFO.count()>0)
		{
			curFileName = fileNameLIFO.takeFirst();
			curPath = curFileName.left(curFileName.lastIndexOf('/'));
			currentProgram = commandLIFO.takeFirst().toStringList();
			while(currentProgram.count()>0)
			{
				if(stopped)
					break;
				engine->evaluate(currentProgram.takeFirst(),curFileName);
			}
			LOGSMODEL::Instance().addProtocol("Завершено выполнение файла "+curFileName);
		}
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

void AutoExecThread::addProgramToStack(QStringList program,QString fileName)
{
	commandLIFO.push_front(program);
	fileNameLIFO.push_front(fileName);
}
void AutoExecThread::clearCommandStack()
{
	commandLIFO.clear();
}

void AutoExecThread::stopEvaluate()
{
	stopped = true; 
	engine->clearExceptions();
	engine->abortEvaluation();
	clearCommandStack();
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

void AutoExecThread::setCurrentProgram(QStringList program,QString fileName)
{
	currentProgram = program;
	curFileName = fileName;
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
	QVariantList values;
	for(int i=0;i<n;i++)
		values.append(ctx->argument(i).toVariant());
	QString fileName = ITCObject::Instance().getAutoExecThread()->getCurPath()+"/"+values.at(0).toString()+".js";
	ITCObject::Instance().getAutoExecThread()->delayCurrentCommand();
	ITCObject::Instance().getAutoExecThread()->setCurrentProgram(instruments::splitFile(fileName),fileName);
	LOGSMODEL::Instance().addProtocol("Выполняется файл "+fileName);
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
	QVariant res;
	QVariantList values;
	for(int i=0;i<n;i++)
		values.append(ctx->argument(i).toVariant());
	QMetaObject::invokeMethod(&ITCObject::Instance(),"inputValue",Qt::QueuedConnection,Q_ARG(QString, values.at(0).toString()),Q_ARG(QString, values.at(1).toString()),Q_ARG(QString, values.at(2).toString()));
	WaitForSingleObject(ITCObject::Instance().inputDataEvent,INFINITE);
	ITCObject::Instance().readRes(res,QString());
	ctx->thisObject().setProperty(ctx->argument(1).toString(),res.toString());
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
	ResetEvent(ITCObject::Instance().serverErrorEvent);
	QVariant res;
	QString log_str;
	ITCObject::Instance().readRes(res,log_str);
	QMetaObject::invokeMethod(&ITCObject::Instance(),"serverError",Qt::QueuedConnection,Q_ARG(QString, "Ошибка оператора: "+log_str));
	WaitForSingleObject(ITCObject::Instance().serverErrorEvent,INFINITE);
	ITCObject::Instance().readRes(res,log_str);
	return res.toBool();
}

void AutoExecThread::loadProgram()
{
	curFileName = ITCObject::Instance().getFilePath();
	if(!debug)
		addProgramToStack(instruments::splitFile(curFileName),curFileName);
	else
	{
		QStringList tmp_list;
		tmp_list.append(instruments::readFile(curFileName));
		addProgramToStack(tmp_list,curFileName);
	}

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
	ITCObject::Instance().getAutoExecThread()->clearCurProgram();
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
											allConnections(false),
											cancelFlag(false)

{	

	QDir appDir(QCoreApplication::applicationDirPath());
	if(!appDir.exists("StatusLogs"))
		appDir.mkdir("StatusLogs");
	statusLogFile = new QFile(QCoreApplication::applicationDirPath()+"/StatusLogs/"+QDate::currentDate().toString("dd.MM.yyyy")+"_statusLog.txt");
	statusLogFile->open(QIODevice::Append | QIODevice::Text);
	bool sdas = connect(this, SIGNAL(askReconnect(bool, QString)), this, SLOT(slotAskReconnect(bool, QString)), Qt::DirectConnection);
	a_th.start();
	d_th.start();
	main_th.start();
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
void DataStructure::userAccept(QString Msg, bool& flag)
{
	QMessageBox msgBox;
	msgBox.addButton("Да",QMessageBox::AcceptRole);
	msgBox.addButton("Нет",QMessageBox::RejectRole);
	msgBox.setText(Msg);
	msgBox.setFont(instruments::firstFont());
	flag = (bool)msgBox.exec();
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
void DataStructure::readRes(QVariant& _serverResult, QString& _log_str)
{
	mutex.lock();

	_serverResult = serverResult;
	_log_str = logStr;

	mutex.unlock();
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

void DataStructure::slotAskReconnect(bool ret_code, QString service_name)
{
	ask_reconnect a(0, service_name);
	return_code  = a.exec();
	//SetEvent(connectToServer);
}
void DataStructure::slotAskReconnectFromServer(int &return_code, QString service_name)
{
	//QMetaObject::invokeMethod(this,"askReconnect",Qt::QueuedConnection,Q_ARG(int, return_code),Q_ARG(QString, "сервер"));
}
