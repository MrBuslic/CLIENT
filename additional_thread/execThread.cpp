
#include "execThread.h"
#include "../AppServer.h"
#include "../common_functions/instruments.h"
#include <windows.h>
#include "../xmlreader/myxmlreader.h"

extern HANDLE dialogModeEvent;
extern HANDLE autoModeEvent;

DataStructure::DataStructure(QObject*parent):QObject(parent)
{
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

QScriptValue DataStructure::changeMode(QScriptContext* ctx, QScriptEngine*eng)
{
	extern HANDLE backToAutoModeEvent;
	extern AutoModeExecThread a_th;
	
	a_th.emitSignalChangeMode("Диалог");
	LOGSMODEL::Instance().addProtocol("Переход в диалоговый режим");
	WaitForSingleObject(backToAutoModeEvent,INFINITE);
	LOGSMODEL::Instance().addProtocol("Переход в автоматический режим");
	a_th.emitSignalChangeMode("Автомат");
	ResetEvent(backToAutoModeEvent);
	return eng->undefinedValue();
}

void DialogModeExecThread::run()
{
		extern DataStructure dataStructure;
		flag =true;

		::CoInitialize(0);
		comappLib::MApplication srv;
		while(flag)
		{
			WaitForSingleObject(dialogModeEvent,INFINITE);
			if(!flag) break;
			QString name;
			QString head;
			QVariantList values;
			MyStructure::Instance().readStructure(name,head,values);
			ResetEvent(dialogModeEvent);
			instruments::makeProtocolMessage(name,values,srv.dynamicCall(head.toAscii(),values));
			emit execFinish();
		}
		::CoUninitialize();
		this->finished();
};
void DialogModeExecThread::stopThread()
{
	flag = false;
	SetEvent(dialogModeEvent);
}


void AutoModeExecThread::run()
{
	typedef QMap<QString,QString> str_map;
	flag =true;

	::CoInitialize(0);
	comappLib::MApplication srv;

	QScriptEngine eng;
	str_map com_map = XMLReader::Instance().getCommands();
	for(str_map::iterator i=com_map.begin();i!=com_map.end();i++)
	{
		if(i.key()=="ДИАЛОГ")
			eng.globalObject().setProperty(i.key(),eng.newFunction(MyStructure::Instance().changeMode),QScriptValue::ReadOnly);
		else
			connectDirectivesToEngine(&eng,i.key(),i.value());
	}
	
	while(flag)
	{
		WaitForSingleObject(autoModeEvent,INFINITE);
		if(!flag) break;
		instruments::evaluateFile(&eng,MyStructure::Instance().getFilePath());
		ResetEvent(autoModeEvent);
		emit execFinish();
	}
	::CoUninitialize();
	this->finished();
}

QScriptValue AutoModeExecThread::execFunction(QScriptContext* ctx, QScriptEngine*eng)
{
	comappLib::MApplication srv;

	QScriptValue params = ctx->callee().property("prototype");

	QString name = params.property("name").toString();
	QString head = params.property("head").toString();
	QVariantList values;
	for(int i=0;i<ctx->argumentCount();i++)
		values.append(ctx->argument(i).toVariant());
	instruments::makeProtocolMessage(name,values,srv.dynamicCall(head.toAscii(),values));
	
	return eng->undefinedValue();
}
void AutoModeExecThread::connectDirectivesToEngine(QScriptEngine* eng,QString name,QString header)
{
	QScriptValue paramProto = eng->newObject();
	paramProto.setProperty("name",name);
	paramProto.setProperty("head",header);
	eng->globalObject().setProperty(name,eng->newFunction(AutoModeExecThread::execFunction,paramProto),QScriptValue::ReadOnly);
}
void AutoModeExecThread::stopThread()
{
	flag = false;
	SetEvent(autoModeEvent);
}