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
									npkWaitUser(CreateEventA(0, false, false, "npkWaitUser")),
									updateDebuggerEvent(CreateEventA(0, false, false, "updateDebuggerEvent")),
									allConnections(false), 
									unblock_gui(false),
									user_wait_time(50),
									user_ready(false)
{}


void DataStructure::writeServerConnectParam(QString serverParam, ServerController::Servers srv_num)
{
	srv_ip_map.insert(srv_num, serverParam);
}

void DataStructure::writeMonitorConnectParam(QString monitorParam)
{
	monitorConnectParam = monitorParam;
}

QString DataStructure::readServerConnectParam(ServerController::Servers srv_num)
{
	return srv_ip_map.value(srv_num);
}

QString DataStructure::readMonitorConnectParam()
{
	return monitorConnectParam;
}

void DataStructure::changeDeviceStatus(QString device, QString Msg, QString time)
{
	try
	{
		emit makeToastMsg(device,Msg);
		MKPASTATE::Instance().SetMKPAModuleState(device, Msg);
		LOGSMODEL::Instance().statusChangeToFile(time);
	}
	CATCH_EXCEPTION("DataStructure::changeDeviceStatus()");
}

void DataStructure::changeIbepStatus(QString device, QString Msg, bool show)
{
	try
	{
		if(show)
			emit makeToastMsg(device,Msg);
		MKPASTATE::Instance().SetMKPAModuleState(device, Msg);
		LOGSMODEL::Instance().statusChangeToFile(getTime(true));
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
		QApplication::setOverrideCursor(QCursor(Qt::WaitCursor));
		QApplication::processEvents();
		a_th.addMode(AutoExecThread::UPDATE_MODULES_LIST);
		WaitForSingleObject(ITCObject::Instance().updateModules, INFINITE);
		QApplication::restoreOverrideCursor();
	}
	CATCH_EXCEPTION("DataStructure::updateModuleList()");
}

void DataStructure::evalFile(QString fileName)
{
	filePath = fileName;
	a_th.addMode(AutoExecThread::NORMAL);
}

void DataStructure::testModules()
{
	try
	{
		a_th.addMode(AutoExecThread::TEST_MODULES);
	}
	CATCH_EXCEPTION("DataStructure::testModules()");
}

void DataStructure::getModulesStatus()
{
	try
	{
		a_th.addMode(AutoExecThread::QUERY_MODULES_STATUS);
	}
	CATCH_EXCEPTION("DataStructure::getModulesStatus()");
}

void DataStructure::sendDepModules()
{
	try
	{
		a_th.addMode(AutoExecThread::SET_DEP_MODULES);
	}
	CATCH_EXCEPTION("DataStructure::sendDepModules()");
}

void DataStructure::reconfigModules()
{
	try
	{
		a_th.addMode(AutoExecThread::RECONFIG_MODULES);
	}
	CATCH_EXCEPTION("DataStructure::reconfigModules()");
}

void DataStructure::setConnectToServer()
{
	a_th.addMode(AutoExecThread::CONNECT_SERVER);
}

void DataStructure::acceptConnectionToServer(bool _result)
{
	allConnections	= true;
	scResult		= _result;
}

void DataStructure::stopThreads()
{	
	if(a_th.isRunning())
		a_th.stopThread();

	/*if(mca_th.isRunning())
		mca_th.stopThread();*/
}

void DataStructure::startExecThread()
{
	a_th.start();
}

/*void DataStructure::startMCAThread()
{
	mca_th.start();
}*/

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
	//mca_th.setOptions(options);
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
	writeExecStr(program);
	a_th.addMode(AutoExecThread::NORMAL);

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

void DataStructure::writeExecStr(QString exeStr)
{
	mutex.lock();
	exe_str = exeStr;
	mutex.unlock();
}

QString DataStructure::readExecStr()
{
	mutex.lock();
	QString tmp =  exe_str;
	mutex.unlock();
	return tmp;
}

void DataStructure::setGuiFlag(bool unblockGui)
{
	mutex.lock();
	unblock_gui = unblockGui;
	mutex.unlock();
}

bool DataStructure::getGuiFlag()
{
	mutex.lock();
	bool tmp = unblock_gui;
	mutex.unlock();
	return tmp;
}

QString DataStructure::getServerTime(bool remote_eng)
{	
	if(remote_eng)
	{
		a_th.addMode(AutoExecThread::TIME_MARK);
		while(unblock_gui)
		{
			Sleep(20);
			QApplication::processEvents();
		}
		return a_th.getSrvTime();
	}
	else
	{
		bool ok = true;
		return a_th.getEvaluator()->srv_controller->getTimeMark(ok);
		if(!ok)
			qApp->quit();
	}
}

QVariant DataStructure::execCommand(QString str)
{
	ITCObject::Instance().setEvalParam(Evaluator::DIRECTIVE_SIGNAL, false);
	cur_th_mode = ExecParams::DM;
	writeExecStr(str);
	a_th.addMode(AutoExecThread::NORMAL);
	while(unblock_gui)
	{
		Sleep(20);
		QApplication::processEvents();
	}
	ITCObject::Instance().setEvalParam(Evaluator::DIRECTIVE_SIGNAL, true);
	return ITCObject::Instance().readRes();
}

QString DataStructure::getTime(bool shorten)
{
	QString ret_str = "";
	bool need_set = ITCObject::Instance().getGuiFlag();

	ITCObject::Instance().setGuiFlag(!need_set);
	ret_str = ITCObject::Instance().getServerTime(true);
	ITCObject::Instance().setGuiFlag(need_set);
	if(shorten)
	{
		if(ret_str.count() > 9)
			ret_str.chop(9);

		ret_str.replace(':','.');
	}
	return ret_str;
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
}

void slotObject::connectToServers(QObject* srv)
{
	connect(srv, SIGNAL(emitAskReconnect(QString, int&)), this, SLOT(askReconnect(QString, int&)), Qt::DirectConnection);
	connect(srv, SIGNAL(QueryOption(QString, int&)),	  this, SLOT(queryOption(QString, int&)),  Qt::DirectConnection);
}

