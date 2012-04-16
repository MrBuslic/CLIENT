
#include "execThread.h"

#include "../common_functions/instruments.h"
#include "../MKPA_state.h"
//#include "../mod_testing/init_dialog.h"
//#include "../xmlreader/myxmlreader.h"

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
	AutoExecThread& a_th = ITCObject::Instance().getAutoExecThread();
	if(a_th.getEngine()->isEvaluating() || a_th.isDebug())
		return;	
	QMetaObject::invokeMethod(&ITCObject::Instance(),"userAccept",Qt::DirectConnection,Q_ARG(int*,&flag),Q_ARG(QString,msg));
	WaitForSingleObject(ITCObject::Instance().connectToServer,INFINITE);
}

