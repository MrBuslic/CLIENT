
#include "execThread.h"

#include "../common_functions/instruments.h"
#include <windows.h>
#include "../xmlreader/myxmlreader.h"
#include "../MKPA_state.h"


void DialogModeExecThread::run()
{
		flag =true;
		
		::CoInitialize(0);
		comappLib::MApplication srv;

		instruments::makeConnectsToServer(&srv,&ITCObject::Instance());
		while(flag)
		{
			WaitForSingleObject(ITCObject::Instance().dialogModeEvent,INFINITE);
			if(!flag) break;
			QString name;
			QString head;
			QVariantList values;
			ITCObject::Instance().readStructure(name,head,values);
			ResetEvent(ITCObject::Instance().dialogModeEvent);
			QString log_str = instruments::commandToStr(name,values);
			LOGSMODEL::Instance().addProtocol("Выполняется директива "+log_str);
			instruments::makeProtocolMessage(log_str,srv.dynamicCall(head.toAscii(),values));
			emit execFinish();
		}
		::CoUninitialize();
		this->finished();
};
void DialogModeExecThread::stopThread()
{
	flag = false;
	SetEvent(ITCObject::Instance().dialogModeEvent);
}


void AutoModeExecThread::run()
{
	connect(&ITCObject::Instance(),SIGNAL(startExeAMCommand(QString,QString,QVariantList)),this,SLOT(realExe(QString,QString,QVariantList)));
	::CoInitialize(0);

	instruments::makeConnectsToServer(&srv,&ITCObject::Instance());

	typedef QMap<QString,QString> str_map;
	flag =true;
	fs_map.insert("ДИАЛОГ",AutoModeExecThread::changeMode);
	fs_map.insert("ВЫХОД",AutoModeExecThread::exit);
	fs_map.insert("СТОП",AutoModeExecThread::stop);
	fs_map.insert("ВЫПОЛНИТЬ",AutoModeExecThread::execScript);
	fs_map.insert("ВВЕСТИ",AutoModeExecThread::inInform);


	QScriptEngine eng;
	str_map com_map = XMLReader::Instance().getCommands();
	for(str_map::iterator i=com_map.begin();i!=com_map.end();i++)
	{
		if(fs_map.contains(i.key()))
		{
			QString ss = i.key();
			eng.globalObject().setProperty(i.key(),eng.newFunction(fs_map.value(i.key())),QScriptValue::ReadOnly);
		}
		else
			connectDirectivesToEngine(&eng,i.key(),i.value());
	}
	
	while(flag)
	{
		WaitForSingleObject(ITCObject::Instance().autoModeEvent,INFINITE);

		stopped = false;
		paused = false;
		backToAM = false;

		if(!flag) break;
		curFileName = curPath+"/"+ITCObject::Instance().getFileName()+".js";
		addProgramToStack(instruments::splitFile(curFileName),curFileName);
		LOGSMODEL::Instance().addProtocol("Начато выполнение файла "+curFileName);
		while(commandLIFO.count()>0)
		{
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
				if(paused)
				{
					WaitForSingleObject(ITCObject::Instance().pauseAutoModeEvent,INFINITE);
					paused=false;
					ResetEvent(ITCObject::Instance().pauseAutoModeEvent);
					if(stopped)
						continue;
					if(backToAM)
					{
						LOGSMODEL::Instance().addProtocol("Переход в автоматический режим");
						ITCObject::Instance().emitSignalChangeMode(instruments::autoPN());
						backToAM=false;
					}
				}
				eng.evaluate(currentProgram.takeFirst());
				ResetEvent(ITCObject::Instance().serverErrorAMEvent);
			}
			LOGSMODEL::Instance().addProtocol("Завершено выполнение файла "+curFileName);
			curFileName = fileNameLIFO.takeFirst();
			curPath = curFileName.left(curFileName.lastIndexOf('/'));
		}
		ResetEvent(ITCObject::Instance().autoModeEvent);
		emit execFinish(stopped);
	}
	::CoUninitialize();
	this->finished();
}
QScriptValue AutoModeExecThread::changeMode(QScriptContext* ctx, QScriptEngine*eng)
{
	ResetEvent(ITCObject::Instance().pauseAutoModeEvent);
	ITCObject::Instance().getAutoModeThread()->pauseEvaluate();
	ITCObject::Instance().getAutoModeThread()->setBackToAM(true);
	ITCObject::Instance().emitSignalChangeMode(instruments::dialPN());
	LOGSMODEL::Instance().addProtocol("Переход в диалоговый режим");

	return true;
}
QScriptValue AutoModeExecThread::exit(QScriptContext* ctx, QScriptEngine*eng)
{
	ITCObject::Instance().getAutoModeThread()->passCurProgram();
	return true;
}
QScriptValue AutoModeExecThread::stop(QScriptContext* ctx, QScriptEngine*eng)
{
	ITCObject::Instance().getAutoModeThread()->stopEvaluate();
	return true;
}
QScriptValue AutoModeExecThread::execScript(QScriptContext* ctx, QScriptEngine*eng)
{
	ResetEvent(ITCObject::Instance().pauseAutoModeEvent);
	QVariantList values;
	for(int i=0;i<ctx->argumentCount();i++)
		values.append(ctx->argument(i).toVariant());
	QString fileName = ITCObject::Instance().getAutoModeThread()->getCurPath()+"/"+values.at(0).toString();
	ITCObject::Instance().getAutoModeThread()->setCurPath(fileName.left(fileName.lastIndexOf('/')));
	ITCObject::Instance().getAutoModeThread()->delayCurrentCommand();
	ITCObject::Instance().getAutoModeThread()->setCurrentProgram(instruments::splitFile(fileName),fileName);
	LOGSMODEL::Instance().addProtocol("Выполняется файл "+fileName);
	return true;
}
QScriptValue AutoModeExecThread::inInform(QScriptContext* ctx, QScriptEngine*eng)
{
	return true;
}
QScriptValue AutoModeExecThread::execFunction(QScriptContext* ctx, QScriptEngine*eng)
{
	QScriptValue params = ctx->callee().property("prototype");

	QString name = params.property("name").toString();
	QString head = params.property("head").toString();
	QVariantList values;
	for(int i=0;i<ctx->argumentCount();i++)
		values.append(ctx->argument(i).toVariant());
	
	ITCObject::Instance().exeCommand(name,head,values);

	return 	ITCObject::Instance().getAutoModeThread()->getLastRes().toBool();
}

void AutoModeExecThread::connectDirectivesToEngine(QScriptEngine* eng,QString name,QString header)
{
	QScriptValue paramProto = eng->newObject();
	paramProto.setProperty("name",name);
	paramProto.setProperty("head",header);
	eng->globalObject().setProperty(name,eng->newFunction(AutoModeExecThread::execFunction,paramProto),QScriptValue::ReadOnly);
}

void AutoModeExecThread::stopEvaluate()
{
	stopped = true;
	LOGSMODEL::Instance().addProtocol("Прекращение выполнения текущего процесса и всех вызвавших его процессов");
	SetEvent(ITCObject::Instance().pauseAutoModeEvent);
}
void AutoModeExecThread::resumeEvaluate()
{
	paused = false;
	SetEvent(ITCObject::Instance().pauseAutoModeEvent);
}

void AutoModeExecThread::restartLC()
{
	QString name =last_com.value("name").toString();
	QString head = last_com.value("head").toString();
	QVariantList params = last_com.value("params").toList();
	ITCObject::Instance().getAutoModeThread()->setLastRes(QVariant());
	QString log_str = instruments::commandToStr(name,params);
	LOGSMODEL::Instance().addProtocol("Выполняется директива "+log_str);

	QVariant res = srv.dynamicCall(head.toAscii(),params);
	
	instruments::makeProtocolMessage(log_str,res);

	if(res.isNull()||!res.toBool())
	{
		ITCObject::Instance().pauseWithError(log_str);
		WaitForSingleObject(ITCObject::Instance().serverErrorAMEvent,INFINITE);
	}

	lastRes = res;
}

void AutoModeExecThread::realExe(QString name,QString head,QVariantList values)
{
	lastRes = QVariant();

	setLAutoModeLC(name,head,values);

	QString log_str = instruments::commandToStr(name,values);
	LOGSMODEL::Instance().addProtocol("Выполняется директива "+log_str);

	QVariant res = srv.dynamicCall(head.toAscii(),values);
	instruments::makeProtocolMessage(log_str,res);

	if(res.isNull()||!res.toBool())
	{
		ITCObject::Instance().pauseWithError(log_str);
		WaitForSingleObject(ITCObject::Instance().serverErrorAMEvent,INFINITE);
	}
	if(lastRes.isNull())
		lastRes = res;
	paused = backToAM;
	SetEvent(ITCObject::Instance().autoModeFinishExecEvent);
}

void AutoModeExecThread::stopThread()
{
	flag = false;
	SetEvent(ITCObject::Instance().autoModeEvent);
}



DataStructure::DataStructure(QObject*parent):QObject(parent),dialogModeEvent(CreateEventA(0,true,false,"DialogModeExecThread")),autoModeEvent(CreateEventA(0,true,false,"AutoModeExecThread")),pauseAutoModeEvent(CreateEventA(0,true,false,"pauseAutoModeEvent")),serverErrorAMEvent(CreateEventA(0,false,false,"serverErrorAMEvent")),autoModeFinishExecEvent(CreateEventA(0,true,false,"autoModeFinishExecEvent"))
{
	statusLogFile = new QFile(QDir::currentPath()+"/StatusLogs/"+QDate::currentDate().toString("dd.MM.yyyy")+"_statusLog.txt");
	statusLogFile->open(QIODevice::Append | QIODevice::Text);

	a_th.start();
	d_th.start();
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
	if(msgBox.exec() != QDialog::Accepted)
		flag = true;
	else
		flag = false;
}
void DataStructure::statusChangeToFile(const QString& time)
{
	QTextStream out(statusLogFile);
	out<<"Дата: "+QDate::currentDate().toString("dd.MM.yyyy")+";Время: "+time+"\n";
	QString str;
	for(int i=0;i<MKPASTATE::Instance().rowCount(QModelIndex());i++)
		str+=MKPASTATE::Instance().data(MKPASTATE::Instance().index(i,0),0).toString()+"="+MKPASTATE::Instance().data(MKPASTATE::Instance().index(i,1),0).toString()+"|";
	str.chop(1);
	out<<str+"\n";
}


