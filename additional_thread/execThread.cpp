
#include "execThread.h"

#include "../common_functions/instruments.h"
#include <windows.h>
#include "../xmlreader/myxmlreader.h"
#include "../MKPA_state.h"


void mainExecThread::run()
{
		flag =true;
		
		::CoInitialize(0);
		comappLib::MApplication srv;

		instruments::makeConnectsToServer(&srv,&ITCObject::Instance());
		while(flag)
		{
			WaitForSingleObject(ITCObject::Instance().mainThreadStartExe,INFINITE);
			
			ResetEvent(ITCObject::Instance().mainThreadStartExe);
			
			if(!flag) break;

			QString name;
			QString head;
			QVariantList values;
			ITCObject::Instance().readStructure(name,head,values);

			QString log_str = instruments::commandToStr(name,values);
			LOGSMODEL::Instance().addProtocol("Выполняется директива "+log_str);

			QVariant res = srv.dynamicCall(head.toAscii(),values);
			instruments::makeProtocolMessage(log_str,res);
			ITCObject::Instance().writeRes(res,log_str);

			SetEvent(ITCObject::Instance().mainThreadStopExe);
		}
		::CoUninitialize();
		this->finished();
};

void mainExecThread::stopThread()
{
	flag = false;
	SetEvent(ITCObject::Instance().mainThreadStartExe);
}

void mainExecThread::exe()
{
	SetEvent(ITCObject::Instance().mainThreadStartExe);
	WaitForSingleObject(ITCObject::Instance().mainThreadStopExe,INFINITE);
	ResetEvent(ITCObject::Instance().mainThreadStopExe);
}

void UserExecThread::run()
{
	// При переходе из авт. режима в  диалоговый режим невыполненные команды добавляются в стек, а текущая очередь выполнения очищается

	comappLib::MApplication srv;
		
	::CoInitialize(0);

	instruments::makeConnectsToServer(&srv,&ITCObject::Instance());

	typedef QMap<QString,QString> str_map;
	flag =true;
	fs_map.insert("ДИАЛОГ",UserExecThread::toDialog);
	fs_map.insert("ВЫХОД",UserExecThread::exit);
	fs_map.insert("СТОП",UserExecThread::stop);
	fs_map.insert("ВЫПОЛНИТЬ",UserExecThread::execScript);
	fs_map.insert("ВВЕСТИ",UserExecThread::inInform);

	QScriptEngine eng;
	str_map com_map = XMLReader::Instance().getCommands();

	for(str_map::iterator i=com_map.begin();i!=com_map.end();i++)
	{
		if(fs_map.contains(i.key()))
			eng.globalObject().setProperty(i.key(),eng.newFunction(fs_map.value(i.key())),QScriptValue::ReadOnly);
		else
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
				curFileName = fileNameLIFO.takeFirst();
				curPath = curFileName.left(curFileName.lastIndexOf('/'));
			}
			if(mode==th_mode::AM) //при переходе в диалоговый режим из автоматического не посылать сигнал о завершении выполнения файла
				emit execFinish(stopped);
		}
		ResetEvent(ITCObject::Instance().userThreadExec);
	}
	::CoUninitialize();
	this->finished();
}
void UserExecThread::setMode(th_mode md)
{
	mode = md;
	if(md==th_mode::AM)
	{
		LOGSMODEL::Instance().addProtocol("Выполнение в автоматический режим");
		emit ITCObject::Instance().emitSignalChangeMode(instruments::autoPN());
	}
	else
	{
		LOGSMODEL::Instance().addProtocol("Выполнение в диалоговом режим");
		emit ITCObject::Instance().emitSignalChangeMode(instruments::dialPN());
	}
}

QScriptValue UserExecThread::toDialog(QScriptContext* ctx, QScriptEngine*eng)
{
	ITCObject::Instance().getUserExecThread()->delayCurrentCommand();
	ITCObject::Instance().getUserExecThread()->passCurProgram();
	ITCObject::Instance().getUserExecThread()->setMode(th_mode::DM);
	return true;
}
QScriptValue UserExecThread::exit(QScriptContext* ctx, QScriptEngine*eng)
{
	ITCObject::Instance().getUserExecThread()->passCurProgram();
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
	QString fileName = ITCObject::Instance().getUserExecThread()->getCurPath()+"/"+values.at(0).toString();
	ITCObject::Instance().getUserExecThread()->setCurPath(fileName.left(fileName.lastIndexOf('/')));
	ITCObject::Instance().getUserExecThread()->delayCurrentCommand();
	ITCObject::Instance().getUserExecThread()->setCurrentProgram(instruments::splitFile(fileName),fileName);
	LOGSMODEL::Instance().addProtocol("Выполняется файл "+fileName);
	return true;
}
QScriptValue UserExecThread::inInform(QScriptContext* ctx, QScriptEngine*eng)
{
	return true;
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

	ITCObject::Instance().getUserExecThread()->setLAutoModeLC(name,head,values);

	QVariant res = instruments::exe_com(name,head,values,log_str);

	if(res.isNull()||!res.toBool())
	{
		ITCObject::Instance().controlPanel(log_str);
		WaitForSingleObject(ITCObject::Instance().serverErrorEvent,INFINITE);
	}

	if(ITCObject::Instance().getUserExecThread()->getLastRes().isNull())
		ITCObject::Instance().getUserExecThread()->setLastRes(res);
	ResetEvent(ITCObject::Instance().serverErrorEvent);
	SetEvent(ITCObject::Instance().finishUserThreadExec);

	return ITCObject::Instance().getUserExecThread()->getLastRes().toBool();
}

void UserExecThread::connectDirectivesToEngine(QScriptEngine* eng,QString name,QString header)
{
	QScriptValue paramProto = eng->newObject();
	paramProto.setProperty("name",name);
	paramProto.setProperty("head",header);
	eng->globalObject().setProperty(name,eng->newFunction(UserExecThread::execFunction,paramProto),QScriptValue::ReadOnly);
}

void UserExecThread::stopEvaluate()
{
	stopped = true;
	LOGSMODEL::Instance().addProtocol("Прекращение выполнения текущего процесса и всех вызвавших его процессов");
	resume();
}
void UserExecThread::resume()
{
	SetEvent(ITCObject::Instance().serverErrorEvent);
}
void UserExecThread::restartLC()
{

	QString name = last_com.value("name").toString();
	QString head = last_com.value("head").toString();
	QVariantList values = last_com.value("values").toList();
	QString log_str;

	lastRes = instruments::exe_com(name,head,values,log_str);

	if(lastRes.isNull()||!lastRes.toBool())
		ITCObject::Instance().controlPanel(log_str);
	else 
		SetEvent(ITCObject::Instance().serverErrorEvent);
}

void UserExecThread::stopThread()
{
	flag = false;
	SetEvent(ITCObject::Instance().userThreadExec);
}



DataStructure::DataStructure(QObject*parent):QObject(parent),mainThreadStopExe(CreateEventA(0,true,false,"mainThreadStopExe")),mainThreadStartExe(CreateEventA(0,true,false,"mainThreadStartExe")),userThreadExec(CreateEventA(0,true,false,"UserExecThread")),serverErrorEvent(CreateEventA(0,false,false,"serverErrorEvent")),finishUserThreadExec(CreateEventA(0,true,false,"finishUserThreadExec"))
{
	statusLogFile = new QFile(QDir::currentPath()+"/StatusLogs/"+QDate::currentDate().toString("dd.MM.yyyy")+"_statusLog.txt");
	statusLogFile->open(QIODevice::Append | QIODevice::Text);

	u_th.start();
	main_th.start();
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


