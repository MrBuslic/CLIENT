
#include "execThread.h"

#include "../common_functions/instruments.h"
#include "../MKPA_state.h"
//#include "../mod_testing/init_dialog.h"
//#include "../xmlreader/myxmlreader.h"

MyMsg::MyMsg(QString _text):QMessageBox(QMessageBox::Information, "Смена режима работы", ""), text(_text), i(3)
{
	
	updateTimer = new QTimer();
	setText(QString("%1 \n будет выполнен через %2 секунды").arg(text).arg(i));
	setWindowFlags(Qt::SubWindow);
	setFont(instruments::mainFont());
	connect(updateTimer, SIGNAL(timeout()), this, SLOT(updateText()));
	updateTimer->start(1000);
}

void MyMsg::updateText()
{
	--i;
	if(i == 0)
	{
		updateTimer->stop();
		accept();
	}
	else 
	{
		setText(QString("%1 \n будет выполнен через %2 секунды").arg(text).arg(i));
		update();
	}
}

void DataStructure::writeServerConnectParam(QString serverParam, mainExecThread::Servers srv_num)
{
	((srv_num == mainExecThread::SRV1) ? serverConnectParam : server2ConnectParam) = serverParam;
}

QString DataStructure::readServerConnectParam(mainExecThread::Servers srv_num)
{
	return (srv_num == mainExecThread::SRV1) ? serverConnectParam : server2ConnectParam;
}


void DataStructure::writeStructure(ExecParams exe_params)
{
	try
	{
		mutex.lock();
		e_params = exe_params;
		mutex.unlock();
	}
	CATCH_EXCEPTION("DataStructure::writeStructure()");
}

void DataStructure::readStructure(ExecParams& exe_params)
{
	try
	{
		mutex.lock();
		exe_params = e_params;
		mutex.unlock();
	}
	CATCH_EXCEPTION("DataStructure::readStructure()");
}

void DataStructure::changeDeviceStatus(QString device, QString Msg,QString time)
{
	try
	{
		emit makeToastMsg(device,Msg);
		MKPASTATE::Instance().SetModuleState(device, Msg);
		LOGSMODEL::Instance().statusChangeToFile(time);
	}
	CATCH_EXCEPTION("DataStructure::changeDeviceStatus()");
}

void DataStructure::clearDeviceStatus(QString device)
{
	try
	{
		MKPASTATE::Instance().ClearModuleState(device);
	}
	CATCH_EXCEPTION("DataStructure::changeDeviceStatus()");
}

void DataStructure::writeRes(QVariant _serverResult)
{
	try
	{
		mutex.lock();
		serverResult = _serverResult;
		mutex.unlock();
	}
	CATCH_EXCEPTION("DataStructure::writeRes()");
}

QVariant DataStructure::readRes()
{
	return serverResult;
}

void DataStructure::updateModuleList()
{
	try
	{
		main_th.setMode(UPDATE_MODULES_LIST);
		SetEvent(ITCObject::Instance().mainThreadStartExe);
		WaitForSingleObject(ITCObject::Instance().updateModules, INFINITE);
	}
	CATCH_EXCEPTION("DataStructure::updateModuleList()");
}

void DataStructure::testModules()
{
	try
	{
		main_th.setMode(TEST_MODULES);
		SetEvent(ITCObject::Instance().mainThreadStartExe);
	}
	CATCH_EXCEPTION("DataStructure::testModules()");
}

void DataStructure::getModulesStatus()
{
	try
	{
		main_th.setMode(QUERY_MODULES_STATUS);
		SetEvent(ITCObject::Instance().mainThreadStartExe);
	}
	CATCH_EXCEPTION("DataStructure::getModulesStatus()");
}

void DataStructure::sendDepModules()
{
	try
	{
		main_th.setMode(SET_DEP_MODULES);
		SetEvent(ITCObject::Instance().mainThreadStartExe);
	}
	CATCH_EXCEPTION("DataStructure::sendDepModules()");
}

void DataStructure::setConnectToServer()
{
	main_th.setMode(CONNECT_SERVER);
	SetEvent(ITCObject::Instance().mainThreadStartExe);
}

void DataStructure::acceptConnectionToServer(bool _result)
{
	allConnections	= true;
	scResult		= _result;
}

void DataStructure::stopThreads()
{	
	a_th.stopThread();
	d_th.stopThread();
	main_th.stopThread();
}

void DataStructure::startThreads()
{
	a_th.start();
	d_th.start();
	main_th.start();
}

void slotObject::askReconnect(QString msg, int& code)
{
	code = 2;
	QMetaObject::invokeMethod(&ITCObject::Instance(), "askReconnect", Qt::DirectConnection, Q_ARG(int*, &code), Q_ARG(QString, msg));
	WaitForSingleObject(ITCObject::Instance().connectToServer, INFINITE);
}

void slotObject::queryOption(QString msg, int &flag)
{
	try
	{
		if(ITCObject::Instance().getCurrentThreadMode() != ExecParams::DM)
			return;	

		QMetaObject::invokeMethod(&ITCObject::Instance(), "userAccept", Qt::DirectConnection, Q_ARG(int*, &flag), Q_ARG(QString, msg));
		WaitForSingleObject(ITCObject::Instance().connectToServer, INFINITE);
	}
	CATCH_EXCEPTION("slotObject::queryOption()");
}


void slotObject::server_reconnect(mainExecThread::Servers srv_num)
{
	mainExecThread* m_th = ITCObject::Instance().getMainExecThread();
	m_th->connect_srv(srv_num);
	m_th->signals_srv(srv_num);
}

void slotObject::excp_cacher(int code, const QString & source, const QString & desc, const QString & help)
{
	int flag = 2;
	QString msg = QString("Код исключения: %1. Сервер: %2. Описание: %3 %4").arg(code).arg(source).arg(desc).arg(help);
	QMetaObject::invokeMethod(&ITCObject::Instance(), "userAccept", Qt::DirectConnection, Q_ARG(int*, &flag), Q_ARG(QString, msg));
	WaitForSingleObject(ITCObject::Instance().connectToServer, INFINITE);

}