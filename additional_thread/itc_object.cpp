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
	Trace T("MyMsg::updateText");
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
									allConnections(false), 
									unblock_gui(false),
									user_wait_time(50),
									user_ready(false),
									time_ready(false),
									property_ready(false),
									bkupi_on(false)
{}


void DataStructure::writeServerConnectParam(QString serverParam, ServerController::Servers srv_num)
{
	Trace T(QString("DataStructure::writeServerConnectParam serverParam %1 srv_num %2").arg(serverParam).arg(srv_num).toStdString());
	srv_ip_map.insert(srv_num, serverParam);
}

void DataStructure::writeMonitorConnectParam(QString monitorParam)
{
	Trace T(QString("DataStructure::writeMonitorConnectParam monitorParam %1").arg(monitorParam).toStdString());
	monitorConnectParam = monitorParam;
}

QString DataStructure::readServerConnectParam(ServerController::Servers srv_num)
{
	Trace T(QString("DataStructure::readServerConnectParam srv_num %1").arg(srv_num).toStdString());
	return srv_ip_map.value(srv_num);
}

QString DataStructure::readMonitorConnectParam()
{
	Trace T("DataStructure::readMonitorConnectParam");
	return monitorConnectParam;
}


void DataStructure::changeDeviceStatus(QString device, QString Msg, QString time, bool show_msg)
{
	try
	{
		Trace T(QString("DataStructure::changeDeviceStatus device %1 Msg %2 time %3").arg(device).arg(Msg).arg(time).toStdString());
		if(show_msg)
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
		Trace T(QString("DataStructure::clearDeviceStatus device %1").arg(device).toStdString());
		MKPASTATE::Instance().ClearBKUPIDevicesModuleState(device);
	}
	CATCH_EXCEPTION("DataStructure::changeDeviceStatus()");
}

void DataStructure::writeRes(QVariant _serverResult)
{
	try
	{
		Trace T("DataStructure::writeRes");
		mutex.lock();
		serverResult = _serverResult;
		mutex.unlock();
	}
	CATCH_EXCEPTION("DataStructure::writeRes()");
}

QVariant DataStructure::readRes()
{
	Trace T("DataStructure::readRes");
	return serverResult;
}

void DataStructure::updateModuleList()
{
	try
	{
		Trace T("DataStructure::updateModuleList");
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
	Trace T(QString("DataStructure::evalFile fileName %1").arg(fileName).toStdString());
	filePath = fileName;
	a_th.addMode(AutoExecThread::NORMAL);
}

void DataStructure::testModules()
{
	try
	{
		Trace T("DataStructure::testModules");
		a_th.addMode(AutoExecThread::TEST_MODULES);
	}
	CATCH_EXCEPTION("DataStructure::testModules()");
}

void DataStructure::getModulesStatus()
{
	try
	{
		Trace T("DataStructure::getModulesStatus");
		a_th.addMode(AutoExecThread::QUERY_MODULES_STATUS);
	}
	CATCH_EXCEPTION("DataStructure::getModulesStatus()");
}

void DataStructure::sendDepModules()
{
	try
	{
		Trace T("DataStructure::sendDepModules");
		a_th.addMode(AutoExecThread::SET_DEP_MODULES);
	}
	CATCH_EXCEPTION("DataStructure::sendDepModules()");
}

void DataStructure::reconfigModules()
{
	try
	{
		Trace T("DataStructure::reconfigModules");
		a_th.addMode(AutoExecThread::RECONFIG_MODULES);
	}
	CATCH_EXCEPTION("DataStructure::reconfigModules()");
}

void DataStructure::setConnectToServer()
{
	Trace T("DataStructure::setConnectToServer");
	a_th.addMode(AutoExecThread::CONNECT_SERVER);
}

void DataStructure::acceptConnectionToServer(bool _result)
{
	allConnections	= true;
	scResult		= _result;
}

void DataStructure::stopThreads()
{	
	Trace T("DataStructure::stopThreads");
	a_th.stopThread();
	user_ready = true;
}

void DataStructure::startThreads()
{
	Trace T("DataStructure::startThreads");
	a_th.start();
}

QVariant DataStructure::getEvalParam(Evaluator::PARAMS atev_prop)
{
	Trace T("DataStructure::getEvalParam");
	return a_th.getEvaluator()->getParam(atev_prop);
}

void DataStructure::setEvalParam(Evaluator::PARAMS atev_prop, QVariant val)
{
	Trace T("DataStructure::setEvalParam");
	a_th.getEvaluator()->setParam(atev_prop, val);
}

QScriptEngine* DataStructure::getEngine()
{
	Trace T("DataStructure::getEngine");
	return a_th.getEvaluator()->getEngine();
}

void DataStructure::setOptions(const ClientOptions* options)
{
	Trace T("DataStructure::setOptions");
	op = options;
	user_wait_time = op->get(ClientOptions::SYS_WAIT_USER_DEL).toInt();

	a_th.setOptions(options);
}

void DataStructure::directEvalFile(QString fileName, QScriptEngine* engine)
{
	Trace T(QString("DataStructure::directEvalFile fileName %1").arg(fileName).toStdString());
	filePath = fileName;
	a_th.getEvaluator()->evaluateFile(fileName, engine, true);
	setEvalParam(Evaluator::STOP_EVALUATE, false);
}

void DataStructure::waitUser(HANDLE hHandle)
{
	try
	{
		Trace T("DataStructure::waitUser");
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

	//SetEvent(autoThreadExec);
}
void DataStructure::urgentEval(QString exec_str)
{
	QScriptEngine* eng = ITCObject::Instance().getEngine();
	if(eng && eng->isEvaluating())
	{
		CmdAgent* cmd_ag = static_cast<CmdAgent*>(eng->agent());
		cmd_ag->addCommand(exec_str);
	}
	else
		emit needExecAloneCommand(exec_str);
}

void DataStructure::userReady()
{
	Trace T("DataStructure::userReady");
	user_ready = true;
}

bool DataStructure::connectSrv(ServerController::Servers srv_num)
{
	Trace T(QString("DataStructure::connectSrv srv_num %1").arg(srv_num).toStdString());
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
	Trace T("DataStructure::readExecStr");
	mutex.lock();
	QString tmp =  exe_str;
	mutex.unlock();
	return tmp;
}

void DataStructure::setGuiFlag(bool unblockGui)
{
	Trace T(QString("DataStructure::setGuiFlag unblockGui %1").arg(unblockGui).toStdString());
	mutex.lock();
	unblock_gui = unblockGui;
	mutex.unlock();
}

bool DataStructure::getGuiFlag()
{
	Trace T("DataStructure::getGuiFlag");
	mutex.lock();
	bool tmp = unblock_gui;
	mutex.unlock();
	return tmp;
}

void DataStructure::setPropertyFlag(bool properyReady)
{
	Trace T(QString("DataStructure::setPropertyFlag properyReady %1").arg(properyReady).toStdString());
	property_ready = properyReady;
}

bool DataStructure::getPropertyFlag()
{
	Trace T("DataStructure::getPropertyFlag");
	return property_ready;
}

void DataStructure::setTimeFlag(bool timeReady)
{
	Trace T(QString("DataStructure::setTimeFlag timeReady %1").arg(timeReady).toStdString());
	time_ready = timeReady;
}

bool DataStructure::getTimeFlag()
{
	Trace T("DataStructure::getTimeFlag");
	return time_ready;
}

QString DataStructure::getServerTime(bool remote_eng)
{	
	Trace T(QString("DataStructure::getServerTime remote_eng %1").arg(remote_eng).toStdString());
	if(remote_eng)
	{
		time_ready = true;
		a_th.addMode(AutoExecThread::TIME_MARK);
		while(time_ready)
		{
			Sleep(20);
			QApplication::processEvents();
		}
		return a_th.getSrvTime();
	}
	else
	{
		bool ok;
		return a_th.getEvaluator()->srv_controller->getTimeMark(ok);
	}
}

/*QVariant DataStructure::execCommand(QString str)
{
	Trace T(QString("DataStructure::execCommand str %1").arg(str).toStdString());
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
}*/

QVariant DataStructure::execCommand(QString command, QVariantList& ret_params)
{
setEvalParam(Evaluator::DIRECTIVE_SIGNAL, false);
cur_th_mode = ExecParams::DM;
/*
Флаг этот я использовал для отладчика чтобы он в графике ждал окончание исполнение директивы, чтобы корректно ждало тут, надо блочить исполнение в графике всех кнопок и редактора
*/
unblock_gui = true;//обязательно
writeExecStr(command);
a_th.addMode(AutoExecThread::NORMAL);

while(unblock_gui)
{
Sleep(20);
QApplication::processEvents();
}
setEvalParam(Evaluator::DIRECTIVE_SIGNAL, true);
ret_params = getAutoExecThread().getParam(AutoExecThread::RETURN_PARAMS).toList();//сам не сразу нашел :) потом в функции увидел что в отладчик возвращаю параметры так
return serverResult;
}

QString DataStructure::getTime(bool shorten)
{
	Trace T(QString("DataStructure::getTime shorten %1").arg(shorten).toStdString());
	QString ret_str = "";
	ret_str = ITCObject::Instance().getServerTime(true);
	if(shorten)
	{
		if(ret_str.count() > 9)
			ret_str.chop(9);

		ret_str.replace(':','.');
	}
	return ret_str;
}

QVariant DataStructure::getProperty(QString _name)
{
	Trace T(QString("DataStructure::getProperty name %1").arg(_name).toStdString());
	AutoExecThread& aet = ITCObject::Instance().getAutoExecThread();
	QString head = aet.getEvaluator()->getIndicatorHead(_name);
	if (head == "")
		return QVariant();
	if(aet.getParam(AutoExecThread::REMOTE_ENGINE).toBool())
	{
		T << "remote property call" << std::endl;
		
		ITCObject::Instance().setPropertyFlag(true);
		aet.setParam(AutoExecThread::LAST_IND_NAME, head);
		aet.addMode(AutoExecThread::PROPERTY);
		T << "start wait property call" << std::endl;
		while(ITCObject::Instance().getPropertyFlag())
		{
			Sleep(20);
			QApplication::processEvents();
		}
		T << "finish wait property call" << std::endl;
		return ITCObject::Instance().readRes();
	}
	else
	{
		T << "direct property call" << std::endl;
		int srv_num = 0;
		QAxObject* obj = aet.getEvaluator()->srv_controller->getServerContainsDirective(head, head, srv_num, true);
		T << "finish direct property call" << std::endl;
		return obj ? obj->property(head.toLocal8Bit()) : QVariant();
	}
}

void slotObject::askReconnect(QString msg, int& code)
{
	Trace T(QString("slotObject::askReconnect msg %1 code %2").arg(msg).arg(code).toStdString());
	code = 2;
	QMetaObject::invokeMethod(&ITCObject::Instance(), "askReconnect", Qt::DirectConnection, Q_ARG(int*, &code), Q_ARG(QString, msg));
	WaitForSingleObject(ITCObject::Instance().connectToServer, INFINITE);
}

void slotObject::queryOption(QString msg, int& flag)
{
	try
	{
		Trace T(QString("slotObject::queryOption msg %1 flag %2").arg(msg).arg(flag).toStdString());
		if(ITCObject::Instance().getCurrentThreadMode() != ExecParams::DM)
			return;	

		QMetaObject::invokeMethod(&ITCObject::Instance(), "userAccept", Qt::DirectConnection, Q_ARG(int*, &flag), Q_ARG(QString, msg));
		WaitForSingleObject(ITCObject::Instance().connectToServer, INFINITE);
	}
	CATCH_EXCEPTION("slotObject::queryOption()");
}

void slotObject::server_reconnect(ServerController::Servers srv_num)
{
	Trace T(QString("slotObject::server_reconnect srv_num %1").arg(srv_num).toStdString());
	ITCObject::Instance().connectSrv(srv_num);
}

/*void slotObject::connectToServers(QObject* srv)
{
	Trace T("slotObject::connectToServers");
	connect(srv, SIGNAL(emitAskReconnect(QString, int&)), this, SLOT(askReconnect(QString, int&)), Qt::DirectConnection);
	connect(srv, SIGNAL(QueryOption(QString, int&)),	  this, SLOT(queryOption(QString, int&)),  Qt::DirectConnection);
}*/

