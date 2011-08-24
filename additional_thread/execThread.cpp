
#include "execThread.h"
#include "../AppServer.h"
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
			WaitForSingleObject(ITCObject::Instance().getDialogModeEvent(),INFINITE);
			if(!flag) break;
			QString name;
			QString head;
			QVariantList values;
			ITCObject::Instance().readStructure(name,head,values);
			ResetEvent(ITCObject::Instance().getDialogModeEvent());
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
	SetEvent(ITCObject::Instance().getDialogModeEvent());
}


void AutoModeExecThread::run()
{
	typedef QMap<QString,QString> str_map;
	flag =true;

	QScriptEngine eng;
	str_map com_map = XMLReader::Instance().getCommands();
	for(str_map::iterator i=com_map.begin();i!=com_map.end();i++)
	{
		if(i.key()=="ДИАЛОГ")
			eng.globalObject().setProperty(i.key(),eng.newFunction(AutoModeExecThread::changeMode),QScriptValue::ReadOnly);
		else
			connectDirectivesToEngine(&eng,i.key(),i.value());
	}
	
	while(flag)
	{
		WaitForSingleObject(ITCObject::Instance().getAutoModeEvent(),INFINITE);

		stopped = false;
		paused = false;

		if(!flag) break;
		
		QString fileName = ITCObject::Instance().getFilePath();
		QFile file(fileName);
		if (!file.open(QIODevice::ReadOnly))
			return;
		QTextStream in(&file);
		in.setCodec("UTF-8");
		QStringList program = in.readAll().split("\n");
		while(program.count()>0)
		{
			if(paused)
			{
				WaitForSingleObject(ITCObject::Instance().getAutoModePauseEvent(),INFINITE);
				if(stopped)
				{
					eng.clearExceptions();
					eng.abortEvaluation();
					break;
				}
				if(backToAM)
				{
					LOGSMODEL::Instance().addProtocol("Переход в автоматический режим");
					ITCObject::Instance().emitSignalChangeMode(instruments::autoPN());
				}
				paused=false;
				backToAM=false;
				ResetEvent(ITCObject::Instance().getAutoModePauseEvent());
			}	
			eng.evaluate(program.takeFirst(),fileName);
		}
		file.close();
		ResetEvent(ITCObject::Instance().getAutoModeEvent());
		emit execFinish(stopped);
	}

	this->finished();
}

QScriptValue AutoModeExecThread::execFunction(QScriptContext* ctx, QScriptEngine*eng)
{
	QScriptValue params = ctx->callee().property("prototype");

	QString name = params.property("name").toString();
	QString head = params.property("head").toString();
	QVariantList values;
	for(int i=0;i<ctx->argumentCount();i++)
		values.append(ctx->argument(i).toVariant());
	
	ITCObject::Instance().setLAutoModeLC(name,head,values);

	exCom(name,head,values);
	return eng->undefinedValue();
}
void AutoModeExecThread::exCom(const QString& name,const QString& head,const QVariantList& params)
{
	::CoInitialize(0);

	comappLib::MApplication srv;
	instruments::makeConnectsToServer(&srv,&ITCObject::Instance());

	QString log_str = instruments::commandToStr(name,params);
	LOGSMODEL::Instance().addProtocol("Выполняется директива "+log_str);

	QVariant res = srv.dynamicCall(head.toAscii(),params);
	instruments::makeProtocolMessage(log_str,res);

	if(res.isNull()||!res.toBool())
		ITCObject::Instance().pauseWithError(log_str);

	::CoUninitialize();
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
	SetEvent(ITCObject::Instance().getAutoModePauseEvent());
}
void AutoModeExecThread::resumeEvaluate()
{
	paused = false;
	SetEvent(ITCObject::Instance().getAutoModePauseEvent());
}

void AutoModeExecThread::stopThread()
{
	flag = false;
	SetEvent(ITCObject::Instance().getAutoModeEvent());
}
QScriptValue AutoModeExecThread::changeMode(QScriptContext* ctx, QScriptEngine*eng)
{
	ITCObject::Instance().emitSignalChangeMode(instruments::dialPN());
	LOGSMODEL::Instance().addProtocol("Переход в диалоговый режим");
	ITCObject::Instance().pausedAutoThread();

	return QScriptValue();
}
void AutoModeExecThread::toDM()
{
	changeMode(0,0);
}
void AutoModeExecThread::restartLC()
{
	exCom(last_com.value("name").toString(),last_com.value("head").toString(),last_com.value("params").toList());
}

DataStructure::DataStructure(QObject*parent):QObject(parent),dialogModeEvent(CreateEventA(0,true,false,"DialogModeExecThread")),autoModeEvent(CreateEventA(0,true,false,"AutoModeExecThread")),pauseAutoModeEvent(CreateEventA(0,true,false,"pauseAutoModeEvent"))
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
