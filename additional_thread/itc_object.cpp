#include "../common_functions/instruments.h"
#include "itc_object.h"
#include "../MKPA_state.h"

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

DataStructure::DataStructure(QObject* parent) : QObject(parent),
									autoThreadExec(CreateEventA(0, false, false, "AutoExecThread")),
									serverErrorEvent(CreateEventA(0, false, false, "ErrorEvent")),
									devicesStatus(CreateEventA(0, false, false, "Status")),
									inputDataEvent(CreateEventA(0, false, false, "InputDataEvent")),
									connectToServer(CreateEventA(0, false, false, "connectToServer")),
									updateModules(CreateEventA(0, false, false, "updateModules")),
									allConnections(false), 
									unblock_gui(false),
									user_wait_time(50),
									user_ready(false)
{}


void DataStructure::writeServerConnectParam(QString serverParam, ServerController::Servers srv_num)
{
	((srv_num == ServerController::SRV1) ? serverConnectParam : server2ConnectParam) = serverParam;
}

void DataStructure::writeMonitorConnectParam(QString monitorParam)
{
	monitorConnectParam = monitorParam;
}

QString DataStructure::readServerConnectParam(ServerController::Servers srv_num)
{
	return (srv_num == ServerController::SRV1) ? serverConnectParam : server2ConnectParam;
}

QString DataStructure::readMonitorConnectParam()
{
	return monitorConnectParam;
}


void DataStructure::changeDeviceStatus(QString device, QString Msg,QString time)
{
	try
	{
		emit makeToastMsg(device,Msg);
		MKPASTATE::Instance().SetMKPAModuleState(device, Msg);
		LOGSMODEL::Instance().statusChangeToFile(time);
	}
	CATCH_EXCEPTION("DataStructure::changeDeviceStatus()");
}

void DataStructure::clearDeviceStatus(QString device)
{
	try
	{
		MKPASTATE::Instance().ClearBKUPIDevicesModuleState(device);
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
		a_th.setMode(AutoExecThread::UPDATE_MODULES_LIST);
		SetEvent(ITCObject::Instance().autoThreadExec);
		WaitForSingleObject(ITCObject::Instance().updateModules, INFINITE);
	}
	CATCH_EXCEPTION("DataStructure::updateModuleList()");
}

void DataStructure::evalFile(QString fileName)
{
	filePath = fileName;
	a_th.setMode(AutoExecThread::NORMAL);
	SetEvent(ITCObject::Instance().autoThreadExec);
}

void DataStructure::testModules()
{
	try
	{
		a_th.setMode(AutoExecThread::TEST_MODULES);
		SetEvent(ITCObject::Instance().autoThreadExec);
	}
	CATCH_EXCEPTION("DataStructure::testModules()");
}

void DataStructure::getModulesStatus()
{
	try
	{
		a_th.setMode(AutoExecThread::QUERY_MODULES_STATUS);
		SetEvent(ITCObject::Instance().autoThreadExec);
	}
	CATCH_EXCEPTION("DataStructure::getModulesStatus()");
}

void DataStructure::sendDepModules()
{
	try
	{
		a_th.setMode(AutoExecThread::SET_DEP_MODULES);
		SetEvent(ITCObject::Instance().autoThreadExec);
	}
	CATCH_EXCEPTION("DataStructure::sendDepModules()");
}

void DataStructure::setConnectToServer()
{
	a_th.setMode(AutoExecThread::CONNECT_SERVER);
	SetEvent(ITCObject::Instance().autoThreadExec);
}

void DataStructure::acceptConnectionToServer(bool _result)
{
	allConnections	= true;
	scResult		= _result;
}

void DataStructure::stopThreads()
{	
	a_th.stopThread();
}

void DataStructure::startThreads()
{
	a_th.start();
}

QVariant DataStructure::getEvalParam(Evaluator::PARAMS atev_prop)
{
	return a_th.getEvaluator()->getParam(atev_prop);
}

void DataStructure::setEvalParam(Evaluator::PARAMS atev_prop, QVariant val)
{
	a_th.getEvaluator()->setParam(atev_prop, val);
}

QScriptEngine* DataStructure::getEngine()
{
	return a_th.getEvaluator()->getEngine();
}

void DataStructure::setOptions(const ClientOptions* options)
{
	op = options;
	user_wait_time = op->get(ClientOptions::SYS_WAIT_USER_DEL).toInt();

	a_th.setOptions(options);
}

void DataStructure::directEvalFile(QString fileName, QScriptEngine* engine)
{
	filePath = fileName;
	a_th.getEvaluator()->evaluateFile(fileName, engine, true);
}

void DataStructure::waitUser(HANDLE hHandle)
{
	try
	{
		if(!a_th.getEvaluator()->getParam(Evaluator::DEBUG).toBool())
		{
			WaitForSingleObject(hHandle, INFINITE);
			//ResetEvent(hHandle);
		}
		else
		{
			while(!user_ready)
			{
				QCoreApplication::processEvents();
				Sleep(user_wait_time);
			}
			user_ready = false;
		}
	}
	CATCH_EXCEPTION("AutoExecThread::waitUser()");
}

void DataStructure::evalProgram(QString program)
{
	cur_th_mode = ExecParams::DM;
	if(a_th.getMode() != AutoExecThread::NORMAL)
		a_th.setMode(AutoExecThread::NORMAL);
	writeExecStr(program);

	SetEvent(autoThreadExec);
}

void DataStructure::userReady()
{
	user_ready = true;
}

bool DataStructure::connectSrv(ServerController::Servers srv_num)
{
	return a_th.getEvaluator()->srv_controller->connect_srv(srv_num);
}

void DataStructure::signalsSrv(ServerController::Servers srv_num)
{
	a_th.getEvaluator()->srv_controller->signals_srv(srv_num);
}

void DataStructure::writeExecStr(QString exeStr)
{
	exe_str = exeStr;
}

QString DataStructure::readExecStr()
{
	return exe_str;
}

void DataStructure::setGuiFlag(bool unblockGui)
{
	unblock_gui = unblockGui;
}

bool DataStructure::getGuiFlag()
{
	return unblock_gui;
}

QString DataStructure::getServerTime(bool remote_eng)
{	
	if(remote_eng)
	{
		a_th.setMode(AutoExecThread::TIME_MARK);
		SetEvent(ITCObject::Instance().autoThreadExec);
		while(unblock_gui)
		{
			Sleep(20);
			QApplication::processEvents();
		}
		return a_th.getSrvTime();
	}
	else
		return a_th.getEvaluator()->srv_controller->getTimeMark();
}

void slotObject::askReconnect(QString msg, int& code)
{
	code = 2;
	QMetaObject::invokeMethod(&ITCObject::Instance(), "askReconnect", Qt::DirectConnection, Q_ARG(int*, &code), Q_ARG(QString, msg));
	WaitForSingleObject(ITCObject::Instance().connectToServer, INFINITE);
}

void slotObject::queryOption(QString msg, int& flag)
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

void slotObject::server_reconnect(ServerController::Servers srv_num)
{
	ITCObject::Instance().connectSrv(srv_num);
	ITCObject::Instance().signalsSrv(srv_num);
}

void slotObject::connectToServers(QObject* srv)
{
	connect(srv, SIGNAL(emitAskReconnect(QString, int&)), this, SLOT(askReconnect(QString, int&)), Qt::DirectConnection);
	connect(srv, SIGNAL(QueryOption(QString, int&)),	  this, SLOT(queryOption(QString, int&)),  Qt::DirectConnection);
}
