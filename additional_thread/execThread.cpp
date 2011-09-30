
#include "execThread.h"

#include "../common_functions/instruments.h"
#include "../mod_testing/init_dialog.h"
#include <windows.h>
#include "../xmlreader/myxmlreader.h"
#include "../MKPA_state.h"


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

		comappLib::MApplication srv;

		QString con_str = ITCObject::Instance().readServerConnectParam() + "{b50a71db-c4a7-4551-8d14-49983566afee}";
		//while(srv.isNull())
		//{
		//	ask_reconnect a(0, "сервер");
		//	a.exec();
		//	if(a.result() == QDialog::Accepted)
		//		srv.setControl(con_str);
		//	if(a.result() == QDialog::Rejected)
		//		break;
		//	if(a.result() == 2)
		//		flag = false;
		//}
#ifdef FAST_CONNECT_SERVER
		srv.setControl(con_str);
#endif
		ITCObject::Instance().setServerConnectResult(!srv.isNull());

		instruments::makeConnectsToServer(&srv,&ITCObject::Instance());
		ITCObject::Instance().setModules(srv.Modules());
		ITCObject::Instance().setOptModules(srv.Modules());
		ITCObject::Instance().setDepModules(srv.Modules());
		ITCObject::Instance().acceptConnection();

		while(flag)
		{
			WaitForSingleObject(ITCObject::Instance().mainThreadStartExe,INFINITE);
			mutex.lock();
			ResetEvent(ITCObject::Instance().mainThreadStartExe);
			
			switch (mode)
			{
				case mth_exe_mode::TERMINATE:
					flag = false;
				break;
				case mth_exe_mode::TEST_MODULES:
					srv.TestModules(ITCObject::Instance().getOptModules());
				break;
				case mth_exe_mode::SET_DEP_MODULES:
					srv.SetDepModules(ITCObject::Instance().getDepModules());
				break;
				case mth_exe_mode::QUERY_MODULES_STATUS:
					srv.getStatus();
				break;
				case mth_exe_mode::UPDATE_MODULES_LIST:
				{
					ITCObject::Instance().setModules(srv.Modules());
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
						QString time = srv.time_stamp();
						LOGSMODEL::Instance().addProtocol(time + " Выполняется директива "+log_str);
						
						QVariant res = srv.dynamicCall(head.toAscii(),values);
						instruments::makeProtocolMessage(time+" "+log_str,res);
						ITCObject::Instance().writeRes(res,log_str);
					}
					SetEvent(ITCObject::Instance().mainThreadStopExe);
			
				}
			}	
			mode = mth_exe_mode::NORMAL;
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

void mainExecThread::exe()
{
	SetEvent(ITCObject::Instance().mainThreadStartExe);
	WaitForSingleObject(ITCObject::Instance().mainThreadStopExe,INFINITE);
	ResetEvent(ITCObject::Instance().mainThreadStopExe);
}
void mainExecThread::setMode(mth_exe_mode md)
{
	mutex.lock();

	mode = md;

	mutex.unlock();
}
void UserExecThread::run()
{
	typedef QMap<QString,QString> str_map;
	flag =true;
	fs_map.insert("ДИАЛОГ",UserExecThread::toDialog);
	fs_map.insert("ВЫХОД",UserExecThread::exit);
	fs_map.insert("СТОП",UserExecThread::stop);
	fs_map.insert("ВЫПОЛНИТЬ",UserExecThread::execScript);
	fs_map.insert("ВВЕСТИ",UserExecThread::inInform);
	fs_map.insert("ВЫВЕСТИ",UserExecThread::printText);
	fs_map.insert("ALT",UserExecThread::alternative);

	WaitForSingleObject(ITCObject::Instance().userThreadExec,INFINITE);
	ResetEvent(ITCObject::Instance().userThreadExec);
	
	QScriptEngine eng;
	str_map com_map = XMLReader::Instance().getCommands();
	for(str_fs_map::iterator i = fs_map.begin();i!=fs_map.end();i++)
		eng.globalObject().setProperty(i.key(),eng.newFunction(fs_map.value(i.key())),QScriptValue::ReadOnly);
	for(str_map::iterator i=com_map.begin();i!=com_map.end();i++)
	{
		if(!fs_map.contains(i.key()))
			connectDirectivesToEngine(&eng,i.key(),i.value());
	}
	while(flag)
	{
		WaitForSingleObject(ITCObject::Instance().userThreadExec,INFINITE);

		if(!flag) break;

		if(mode==th_mode::DM)//Исполнение в диалоговом режиме
		{
			mainExecThread::exe();
			emit execFinishDM();
		}
		else if(mode==th_mode::AM)//Исполнение в автоматическом режиме
		{
			stopped = false;
			if(commandLIFO.count()==0)
			{
				curFileName = curPath+"/"+ITCObject::Instance().getFileName()+".js";
				addProgramToStack(instruments::splitFile(curFileName),curFileName);
			}
			LOGSMODEL::Instance().addProtocol("Начато выполнение файла "+curFileName);
			while(commandLIFO.count()>0)
			{
				curFileName = fileNameLIFO.takeFirst();
				currentProgram = commandLIFO.takeFirst().toStringList();
				while(currentProgram.count()>0)
				{
					if(stopped)
					{
						commandLIFO.clear();
						eng.clearExceptions();
						eng.abortEvaluation();
						break;
					}
					eng.evaluate(currentProgram.takeFirst());
					ResetEvent(ITCObject::Instance().serverErrorEvent);
				}
				if(mode==th_mode::DM)//для выхода из автоматического режима при переходе в диалоговый
					break;
				LOGSMODEL::Instance().addProtocol("Завершено выполнение файла "+curFileName);
				curPath = curFileName.left(curFileName.lastIndexOf('/'));
			}
			if(mode==th_mode::AM) //при переходе в диалоговый режим из автоматического не посылать сигнал о завершении выполнения файла
				emit execFinishAM(stopped);
		}
		ResetEvent(ITCObject::Instance().userThreadExec);
	}
	::CoUninitialize();
	this->finished();
}

QScriptValue UserExecThread::toDialog(QScriptContext* ctx, QScriptEngine*eng)
{
	ITCObject::Instance().getUserExecThread()->delayCurrentCommand();
	ITCObject::Instance().getUserExecThread()->clearCurProgram();
	ITCObject::Instance().setUserThreadMode(th_mode::DM);
	instruments::changeModeMsg("Переход в диалоговый режим");
	QMetaObject::invokeMethod(&ITCObject::Instance(),"changemode",Qt::QueuedConnection,Q_ARG(QString,instruments::dialPN()));
	return true;
}
QScriptValue UserExecThread::exit(QScriptContext* ctx, QScriptEngine*eng)
{
	ITCObject::Instance().getUserExecThread()->clearCurProgram();
	return true;
}
QScriptValue UserExecThread::stop(QScriptContext* ctx, QScriptEngine*eng)
{
	ITCObject::Instance().getUserExecThread()->stopEvaluate();
	return true;
}

QScriptValue UserExecThread::execScript(QScriptContext* ctx, QScriptEngine*eng)
{
	QVariantList values;
	for(int i=0;i<ctx->argumentCount();i++)
		values.append(ctx->argument(i).toVariant());
	QString fileName = ITCObject::Instance().getUserExecThread()->getCurPath()+"/"+values.at(0).toString()+".js";
	ITCObject::Instance().getUserExecThread()->setCurPath(fileName.left(fileName.lastIndexOf('/')));
	ITCObject::Instance().getUserExecThread()->delayCurrentCommand();
	ITCObject::Instance().getUserExecThread()->setCurrentProgram(instruments::splitFile(fileName),fileName);
	LOGSMODEL::Instance().addProtocol("Выполняется файл "+fileName);
	return true;
}
QScriptValue UserExecThread::inInform(QScriptContext* ctx, QScriptEngine*eng)
{
	QVariant res;
	QVariantList values;
	for(int i=0;i<ctx->argumentCount();i++)
		values.append(ctx->argument(i).toVariant());
	while(values.count()<3)
		values.append(0);
	QMetaObject::invokeMethod(&ITCObject::Instance(),"inputValue",Qt::QueuedConnection,Q_ARG(QString, values.at(0).toString()),Q_ARG(QString, values.at(1).toString()),Q_ARG(QString, values.at(2).toString()));
	WaitForSingleObject(ITCObject::Instance().inputDataEvent,INFINITE);
	ResetEvent(ITCObject::Instance().inputDataEvent);
	ITCObject::Instance().readRes(res,QString());
	eng->globalObject().setProperty(ctx->argument(1).toString(),res.toString());
	
	return true;
}
QScriptValue UserExecThread::printText(QScriptContext *ctx, QScriptEngine *eng)
{
	LOGSMODEL::Instance().addProtocol(ctx->argument(0).toString());
	return QScriptValue();
}
QScriptValue UserExecThread::alternative(QScriptContext *ctx, QScriptEngine *eng)
{
	QVariant res;
	QString log_str;
	ITCObject::Instance().readRes(res,log_str);
	QMetaObject::invokeMethod(&ITCObject::Instance(),"serverError",Qt::QueuedConnection,Q_ARG(QString, "Ошибка оператора: "+log_str));
	WaitForSingleObject(ITCObject::Instance().serverErrorEvent,INFINITE);
	ResetEvent(ITCObject::Instance().serverErrorEvent);
	ITCObject::Instance().readRes(res,log_str);
	return res.toBool();
}

QScriptValue UserExecThread::execFunction(QScriptContext* ctx, QScriptEngine*eng)
{
	QScriptValue params = ctx->callee().property("prototype");
	QString name = params.property("name").toString();
	QString head = params.property("head").toString();
	QVariantList values;
	QString log_str;

	for(int i=0;i<ctx->argumentCount();i++)
		values.append(ctx->argument(i).toVariant());

	ITCObject::Instance().getUserExecThread()->setAutoModeLC(name,head,values);

	QVariant res = instruments::exe_com(name,head,values,log_str);

	return res.toBool();
}

void UserExecThread::setCurrentProgram(QStringList program,QString fileName)
{
	currentProgram = program;
	curFileName = fileName;
}

void UserExecThread::connectDirectivesToEngine(QScriptEngine* eng,QString name,QString header)
{
	QScriptValue paramProto = eng->newObject();
	paramProto.setProperty("name",name);
	paramProto.setProperty("head",header);
	eng->globalObject().setProperty(name,eng->newFunction(UserExecThread::execFunction,paramProto),QScriptValue::ReadOnly);
}

void UserExecThread::setAutoModeLC(QString name,QString head,QVariantList values)
{
	last_com.insert("name",name);
	last_com.insert("head",head);
	last_com.insert("values",values);
}

void UserExecThread::addProgramToStack(QStringList program,QString fileName)
{
	commandLIFO.push_front(program);
	fileNameLIFO.push_front(fileName);
}

void UserExecThread::stopEvaluate()
{
	stopped = true;
	LOGSMODEL::Instance().addProtocol("Прекращение выполнения текущего процесса и всех вызвавших его процессов");
	resume();
}

void UserExecThread::toDM()
{
	toDialog(0,0);
	resume();
}

void UserExecThread::resume()
{
	SetEvent(ITCObject::Instance().serverErrorEvent);
}
void UserExecThread::restartLC()
{
	QString log_str;

	instruments::exe_com(last_com.value("name").toString(),last_com.value("head").toString(),last_com.value("values").toList(),log_str);

	SetEvent(ITCObject::Instance().serverErrorEvent);
}

void UserExecThread::stopThread()
{
	flag = false;
	SetEvent(ITCObject::Instance().userThreadExec);
}

DataStructure::DataStructure(QObject*parent):QObject(parent),
											mainThreadStopExe(CreateEventA(0,true,false,"MThreadStopExe")),
											mainThreadStartExe(CreateEventA(0,true,false,"MThreadStartExe")),
											userThreadExec(CreateEventA(0,true,false,"UserExecThread")),
											serverErrorEvent(CreateEventA(0,false,false,"ErrorEvent")),
											devicesStatus(CreateEventA(0,true,false,"Status")),
											inputDataEvent(CreateEventA(0,true,false,"InputDataEvent")),
											allConnections(false)
{	

	QDir appDir(QCoreApplication::applicationDirPath());
	if(!appDir.exists("StatusLogs"))
		appDir.mkdir("StatusLogs");
	statusLogFile = new QFile(QCoreApplication::applicationDirPath()+"/StatusLogs/"+QDate::currentDate().toString("dd.MM.yyyy")+"_statusLog.txt");
	statusLogFile->open(QIODevice::Append | QIODevice::Text);
	
	u_th.start();
	main_th.start();
}

void DataStructure::setUserThreadMode(th_mode md)
{
	u_th.setMode(md);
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