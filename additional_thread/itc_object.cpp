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
	//Trace T("MyMsg::updateText");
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
									//autoThreadExec(CreateEventA(0, false, false, "AutoExecThread")),
									serverErrorEvent(CreateEventA(0, false, false, "ErrorEvent")),
									devicesStatus(CreateEventA(0, false, false, "Status")),
									//inputDataEvent(CreateEventA(0, false, false, "InputDataEvent")),
									connectToServer(CreateEventA(0, false, false, "connectToServer")),
									updateModules(CreateEventA(0, false, false, "updateModules")),
									npkWaitUser(CreateEventA(0, false, false, "npkWaitUser")),
									allConnections(false), 
									unblock_gui(false),
									user_wait_time(50),
									user_ready(false),
									time_ready(false),
									property_ready(false),
									bkupi_on(false),
									client_started(false),
									ki142_process(false),
									canExec(true)
{
	connect(&ibep,	 SIGNAL(toLog(QString)),	&LOGSMODEL::Instance(), SLOT(addProtocol(QString)));
	connect(&ibep_timer, SIGNAL(timeout()),			this, SLOT(sendIbepData()));

        image_start_timer.setSingleShot(true);
        connect(&image_start_timer, &QTimer::timeout, &load_img, &MyLoadImage::start);
#if _MSC_VER > 1800
		mc_tm_writer = std::make_unique<MCA_TM_Db_Writer>();
		connect(this, &DataStructure::write_ibep_info_db, mc_tm_writer.get(), &MCA_TM_Db_Writer::add_message_list_db);
		mc_tm_writer->start();
#endif
	//connect(&ibep,	 SIGNAL(overPowerError()),	this, SLOT(SetOverPowerError()));
}

void DataStructure::writeServerConnectAddr(QString serverParam, ServerController::Servers srv_num)
{
	//Trace T(QString("DataStructure::writeServerConnectParam serverParam %1 srv_num %2").arg(serverParam).arg(srv_num).toStdString());
	srv_ip_map.insert(srv_num, serverParam);
}

void DataStructure::writeServerConnectSlotPort(int serverPort, ServerController::Servers srv_num)
{
	//Trace T(QString("DataStructure::writeServerConnectParam serverParam %1 srv_num %2").arg(serverPort).arg(srv_num).toStdString());
	srv_slot_port_map.insert(srv_num, serverPort);
}

void DataStructure::writeServerConnectSignalPort(int serverPort, ServerController::Servers srv_num)
{
	//Trace T(QString("DataStructure::writeServerConnectParam serverParam %1 srv_num %2").arg(serverPort).arg(srv_num).toStdString());
	srv_signal_port_map.insert(srv_num, serverPort);
}

void DataStructure::writeMonitorConnectAddr(QString monitorParam)
{
	//Trace T(QString("DataStructure::writeMonitorConnectParam monitorParam %1").arg(monitorParam).toStdString());
	monitorConnectAddr = monitorParam;
}

void DataStructure::writeMonitorConnectSlotPort(int monitorParam)
{
	//Trace T(QString("DataStructure::writeMonitorConnectParam monitorParam %1").arg(monitorParam).toStdString());
	monitorConnectSlotPort = monitorParam;
}

void DataStructure::writeMonitorConnectSignalPort(int monitorParam)
{
	//Trace T(QString("DataStructure::writeMonitorConnectParam monitorParam %1").arg(monitorParam).toStdString());
	monitorConnectSignalPort = monitorParam;
}

QString DataStructure::readServerConnectAddr(ServerController::Servers srv_num)
{
	//Trace T(QString("DataStructure::readServerConnectAddr srv_num %1").arg(srv_num).toStdString());
	return srv_ip_map.value(srv_num);
}

int DataStructure::readServerConnectSlotPort(ServerController::Servers srv_num)
{
	//Trace T(QString("DataStructure::readServerConnectParam srv_num %1").arg(srv_num).toStdString());
	return srv_slot_port_map.value(srv_num);
}

int DataStructure::readServerConnectSignalPort(ServerController::Servers srv_num)
{
	//Trace T(QString("DataStructure::readServerConnectParam srv_num %1").arg(srv_num).toStdString());
	return srv_signal_port_map.value(srv_num);
}

QString DataStructure::readMonitorConnectAddr()
{
	//Trace T("DataStructure::readMonitorConnectParam");
	return monitorConnectAddr;
}

int DataStructure::readMonitorConnectSlotPort()
{
	//Trace T("DataStructure::readMonitorConnectParam");
	return monitorConnectSlotPort;
}

int DataStructure::readMonitorConnectSignalPort()
{
	//Trace T("DataStructure::readMonitorConnectParam");
	return monitorConnectSignalPort;
}


void DataStructure::changeDeviceStatus(QString device, QString Msg, QString time, bool show_msg)
{
	try
	{
		//Trace T(QString("DataStructure::changeDeviceStatus device %1 Msg %2 time %3").arg(device).arg(Msg).arg(time).toStdString());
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
		//Trace T(QString("DataStructure::clearDeviceStatus device %1").arg(device).toStdString());
		MKPASTATE::Instance().ClearBKUPIDevicesModuleState(device);
	}
	CATCH_EXCEPTION("DataStructure::changeDeviceStatus()");
}

void DataStructure::writeRes(QVariant _serverResult)
{
	try
	{
		//Trace T("DataStructure::writeRes");
		mutex.lock();
		serverResult = _serverResult;
		mutex.unlock();
	}
	CATCH_EXCEPTION("DataStructure::writeRes()");
}

QVariant DataStructure::readRes()
{
	//Trace T("DataStructure::readRes");
	return serverResult;
}

void DataStructure::updateModuleList()
{
	try
	{
		//Trace T("DataStructure::updateModuleList");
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
	//Trace T(QString("DataStructure::evalFile fileName %1").arg(fileName).toStdString());
	filePath = fileName;
	a_th.addMode(AutoExecThread::NORMAL);
}

void DataStructure::testModules()
{
	try
	{
		//Trace T("DataStructure::testModules");
		a_th.addMode(AutoExecThread::TEST_MODULES);
	}
	CATCH_EXCEPTION("DataStructure::testModules()");
}

void DataStructure::getModulesStatus()
{
	try
	{
		//Trace T("DataStructure::getModulesStatus");
		a_th.addMode(AutoExecThread::QUERY_MODULES_STATUS);
	}
	CATCH_EXCEPTION("DataStructure::getModulesStatus()");
}

void DataStructure::sendDepModules()
{
	try
	{
		//Trace T("DataStructure::sendDepModules");
		a_th.addMode(AutoExecThread::SET_DEP_MODULES);
	}
	CATCH_EXCEPTION("DataStructure::sendDepModules()");
}

void DataStructure::reconfigModules()
{
	try
	{
		//Trace T("DataStructure::reconfigModules");
		a_th.addMode(AutoExecThread::RECONFIG_MODULES);
	}
	CATCH_EXCEPTION("DataStructure::reconfigModules()");
}

void DataStructure::setConnectToServer()
{
	//Trace T("DataStructure::setConnectToServer");
	a_th.addMode(AutoExecThread::CONNECT_SERVER);
}

void DataStructure::acceptConnectionToServer(bool _result)
{
	allConnections	= true;
	scResult		= _result;
}

void DataStructure::stopThreads()
{	
	//Trace T("DataStructure::stopThreads");
	LOGSMODEL::Instance().stopThreads();
	a_th.stopThread();
	user_ready = true;
	ibep.disconnectFromIbep();
}

void DataStructure::startThreads()
{
	//Trace T("DataStructure::startThreads");
	a_th.start();
}

QVariant DataStructure::getEvalParam(Evaluator::PARAMS atev_prop)
{
	//Trace T("DataStructure::getEvalParam");
	return a_th.getEvaluator()->getParam(atev_prop);
}

void DataStructure::setEvalParam(Evaluator::PARAMS atev_prop, QVariant val)
{
	//Trace T("DataStructure::setEvalParam");
	a_th.getEvaluator()->setParam(atev_prop, val);
}

QScriptEngine* DataStructure::getEngine()
{
	//Trace T("DataStructure::getEngine");
	return a_th.getEvaluator()->getEngine();
}

void DataStructure::setOptions(const ClientOptions* options)
{
	//Trace T("DataStructure::setOptions");
	op = options;
	user_wait_time = op->get(ClientOptions::SYS_WAIT_USER_DEL).toInt();
	IBEPClass::CTRL_TYPE ibep_type = static_cast<IBEPClass::CTRL_TYPE>(
																		op->get(ClientOptions::IBEP_TYPE).toUInt());
	ibep.setController(op, ibep_type);

	a_th.setOptions(options);
}

void DataStructure::directEvalFile(QString fileName, QScriptEngine* engine)
{
	//Trace T(QString("DataStructure::directEvalFile fileName %1").arg(fileName).toStdString());
	filePath = fileName;
	a_th.getEvaluator()->evaluateFile(fileName, engine, true);
	setEvalParam(Evaluator::STOP_EVALUATE, false);
}

void DataStructure::waitUser(/*HANDLE hHandle*/)
{
	try
	{
		//Trace T("DataStructure::waitUser");
		/*if(!a_th.getEvaluator()->getParam(Evaluator::DEBUG).toBool())
		{
			WaitForSingleObject(hHandle, INFINITE);
			//ResetEvent(hHandle);
		}
		else
		{*/
			while(!user_ready)
			{
				QCoreApplication::processEvents(QEventLoop::EventLoopExec);
				Sleep(1);
			}
			user_ready = false;
		//}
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
	if(a_th.getCurrentMode() != AutoExecThread::EVENT_LOOP)
	{
		QMutexLocker locker(&mutex);
		urgent_exec_queue.push_back(exec_str);
	}
	/*QScriptEngine* eng = ITCObject::Instance().getEngine();
	if(eng && eng->isEvaluating())
	{
		CmdAgent* cmd_ag = static_cast<CmdAgent*>(eng->agent());
		cmd_ag->addCommand(exec_str);
	}*/
	else
		emit needExecAloneCommand(exec_str);
}

void DataStructure::userReady()
{
	//Trace T("DataStructure::userReady");
	user_ready = true;
}

void DataStructure::writeExecStr(QString exeStr)
{
	mutex.lock();
	exe_str += exeStr;
	mutex.unlock();
}

QString DataStructure::readExecStr()
{
	//Trace T("DataStructure::readExecStr");
	mutex.lock();
	QString tmp =  exe_str;
	exe_str = "";
	mutex.unlock();
	return tmp;
}

void DataStructure::setGuiFlag(bool unblockGui)
{
	//Trace T(QString("DataStructure::setGuiFlag unblockGui %1").arg(unblockGui).toStdString());
	mutex.lock();
	unblock_gui = unblockGui;
	mutex.unlock();
}

bool DataStructure::getGuiFlag()
{
	//Trace T("DataStructure::getGuiFlag");
	mutex.lock();
	bool tmp = unblock_gui;
	mutex.unlock();
	return tmp;
}

void DataStructure::setPropertyFlag(bool properyReady)
{
	//Trace T(QString("DataStructure::setPropertyFlag properyReady %1").arg(properyReady).toStdString());
	property_ready = properyReady;
}

bool DataStructure::getPropertyFlag()
{
	//Trace T("DataStructure::getPropertyFlag");
	return property_ready;
}

QString DataStructure::getServerTime()
{	
	if(!LOGSMODEL::Instance().monitorThreadIsRunning())
		return QTime::currentTime().toString("HH:mm:ss.zzz ");
	time_ready = false;
	QMetaObject::invokeMethod(&LOGSMODEL::Instance(), "needTimeMark");
	while(!time_ready)
	{
		Sleep(1);
		QApplication::processEvents(QEventLoop::EventLoopExec);
	}
	return srv_time;
}

QVariant DataStructure::monitorExec(QString exec_str, QVariantList params, bool is_property)
{
	mon_exec_ready = false;
	QMetaObject::invokeMethod(&LOGSMODEL::Instance(), "needMonitorExec", Q_ARG(QString, exec_str), Q_ARG(QVariantList, params), Q_ARG(bool, is_property));
	while(!mon_exec_ready)
	{
		Sleep(1);
		QApplication::processEvents(QEventLoop::EventLoopExec);
	}
	return mon_exec_res;
}

/*QVariant DataStructure::execCommand(QString str)
{
	//Trace T(QString("DataStructure::execCommand str %1").arg(str).toStdString());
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

void DataStructure::sendIUKP(QString cmd_name, int msg_id, int bvsMode, int uvParam)
{
	iukp_msg = 0;
	emit sendIUKP_SIGNAL(cmd_name, msg_id, bvsMode, uvParam);
}

void DataStructure::set_IUKP_msg(int _msg)
{
	iukp_msg = _msg;
}

int DataStructure::get_IUKP_msg()
{
	return iukp_msg;
}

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
	QString ret_str = "";
	ret_str = ITCObject::Instance().getServerTime();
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
	//Trace T(QString("DataStructure::getProperty name %1").arg(_name).toStdString());
	AutoExecThread& aet = ITCObject::Instance().getAutoExecThread();
	QString head = aet.getEvaluator()->getIndicatorHead(_name);
	if (head == "")
		return QVariant();
	//T << "remote property call" << std::endl;
		
	ITCObject::Instance().setPropertyFlag(true);
	aet.setParam(AutoExecThread::LAST_IND_NAME, head);
	aet.addMode(AutoExecThread::PROPERTY);
	//T << "start wait property call" << std::endl;
	while(ITCObject::Instance().getPropertyFlag())
	{
		Sleep(20);
		QApplication::processEvents();
	}
	//T << "finish wait property call" << std::endl;
	return ITCObject::Instance().readRes();
}

void slotObject::askReconnect(QString msg, int& code)
{
	//Trace T(QString("slotObject::askReconnect msg %1 code %2").arg(msg).arg(code).toStdString());
	code = 2;
	QMetaObject::invokeMethod(&ITCObject::Instance(), "askReconnect", Qt::DirectConnection, 
			Q_ARG(int*, &code), Q_ARG(QString, msg), Q_ARG(int, ask_reconnect::bfAll));
	WaitForSingleObject(ITCObject::Instance().connectToServer, INFINITE);
	ResetEvent(ITCObject::Instance().connectToServer);
	if(!code)//если нажали выход из программы
		qApp->quit();
}

void slotObject::queryOption(QString msg, int& flag)
{
	try
	{
		//Trace T(QString("slotObject::queryOption msg %1 flag %2").arg(msg).arg(flag).toStdString());
		if(ITCObject::Instance().getCurrentThreadMode() != ExecParams::DM)
			return;	

		QMetaObject::invokeMethod(&ITCObject::Instance(), "userAccept", Qt::DirectConnection, Q_ARG(int*, &flag), Q_ARG(QString, msg));
		WaitForSingleObject(ITCObject::Instance().connectToServer, INFINITE);
	}
	CATCH_EXCEPTION("slotObject::queryOption()");
}

bool DataStructure::servesContainsDirective(const QString& str) const
{
	for(auto itr(srvs_dir_map.begin()), end(srvs_dir_map.end()); itr != end; ++itr)
	{
		if(itr.value().contains(str))
			return true;
	}
	return false;
}

void DataStructure::addServersDirectives(int srv_num, const QString& str)
{
	srvs_dir_map.insert(srv_num, str);
}

QStringList DataStructure::getUrgentList()
{
	QStringList tmp;
	mutex.lock();
	tmp.swap(urgent_exec_queue);
	mutex.unlock();
	return tmp;
}

void DataStructure::sendIbepData()
{
	float U = 0.0, I = 0.0, P = 0.0;
	double Rplus = resist.getRplus(), Rmin = resist.getRmin();
	ibep.getCurrentData(U, I, P);
	ibep.checkLimits();

#if _MSC_VER > 1800
	std::vector<MsgFromTMDB> tmp_msg_vector;
	MsgFromTMDB tmp_msg;
	tmp_msg.dt = (long long)(QDateTime::currentMSecsSinceEpoch());
	tmp_msg.tm_code = 4;
	tmp_msg.value = double(U);
	tmp_msg_vector.push_back(tmp_msg);
	tmp_msg.tm_code = 5;
	tmp_msg.value = double(I);
	tmp_msg_vector.push_back(tmp_msg);
	emit write_ibep_info_db(tmp_msg_vector);
#endif
	emit changeIbep(IBEPClass::strByParams(U, I, P));
	/*QMetaObject::invokeMethod(&resist, "resistChanged",
		Q_ARG(QString, ResistClass::strByParams(Rplus, Rmin, resist.getCurEtalon())));*/

	QString state_str = QString("U=%1|I=%2|P=%3").arg(U).arg(I).arg(P);
	
	if ((resist.getRminEt() > 0.1) && (resist.getRplusEt() > 0.1))
		state_str += QString("|Rplus = %1|Rmin=%2").arg(Rplus).arg(Rmin);
	else
		state_str += QString("|Rplus=нет инф|Rmin=нет инф").arg(Rplus).arg(Rmin);

	MKPASTATE::Instance().setIbepState(state_str);
	LOGSMODEL::Instance().saveIbepState(state_str);
}

void DataStructure::updateResist(double Rplus, double Rmin, 
									double et_p, double et_m)
{
	resist.setData(Rplus, Rmin, et_p, et_m);
}

QStringList DataStructure::getProcessList()
{
        QStringList p_list;
        emit needProcessList(&p_list);
        return p_list;
}

void DataStructure::showWaitingImage(QString text, int time_for_start)
{
        load_img.setLabelText(text);
        if (!load_img.isVisible())
        {
                image_start_timer.start(time_for_start);
                QCoreApplication::processEvents();
        }
        else
                QCoreApplication::processEvents();
}

void DataStructure::hideWaitingImage()
{
        image_start_timer.stop();
        load_img.stop();
}

void DataStructure::setCanExec(bool flag)
{
	canExec = flag;
}

bool DataStructure::getCanExec()
{
	return canExec;
}

void DataStructure::updateFlagResistCtrl(bool flag)
{
	QString exec_str = "";
	if (flag)
		exec_str = QString("РАЗРЕШ_КОНТРОЛЬ_СОПР_УТЕЧКИ(true);");
	else
		exec_str = QString("РАЗРЕШ_КОНТРОЛЬ_СОПР_УТЕЧКИ(false);"\
								"ОТКЛ_КОНТРОЛЬ_СОПР_УТЕЧКИ();");

	if (getEngine() && getEngine()->isEvaluating())
		urgentEval(exec_str);
	else
		evalProgram(exec_str);
}


void DataStructure::updateFlagUCtrl(bool flag)
{
	QString exec_str = "";
	if (flag)
		exec_str = QString("РАЗРЕШ_КОНТРОЛЬ_НАПР_УТЕЧКИ(true);");
	else
		exec_str = QString("РАЗРЕШ_КОНТРОЛЬ_НАПР_УТЕЧКИ(false);"\
		"ОТКЛ_КОНТРОЛЬ_НАПР_УТЕЧКИ();");

	if (getEngine() && getEngine()->isEvaluating())
		urgentEval(exec_str);
	else
		evalProgram(exec_str);
}
void DataStructure::startBAOTempCtrl(bool flag)
{
	QString exec_str = "";
	if (flag)
		exec_str = QString("КОНТРОЛЬ_ТД_БАО(1);");
	else
		exec_str = QString("КОНТРОЛЬ_ТД_БАО(0);");

	if (getEngine() && getEngine()->isEvaluating())
		urgentEval(exec_str);
	else
		evalProgram(exec_str);
}

void DataStructure::setBAOType(bool bao_type)
{
	QString exec_str = "";
	if (bao_type)
		exec_str = QString("ЗАДАТЬ_ТИП_БАО(\"БАО_ПрИ\");");
	else
		exec_str = QString("ЗАДАТЬ_ТИП_БАО(\"БАО_400\");");

	if (getEngine() && getEngine()->isEvaluating())
		urgentEval(exec_str);
	else
		evalProgram(exec_str);
	emit type_BAO_signal(bao_type);
}

void DataStructure::startAnalogTdCtrl(bool flag)
{
	QString exec_str = "";
	if (flag)
		exec_str = QString("КОНТРОЛЬ_АНАЛОГОВЫХ_ТД(1);");
	else
		exec_str = QString("КОНТРОЛЬ_АНАЛОГОВЫХ_ТД(0);");

	if (getEngine() && getEngine()->isEvaluating())
		urgentEval(exec_str);
	else
		evalProgram(exec_str);
}

bool DataStructure::resistCtrlFlag() const
{
	return op->get(ClientOptions::CTRL_I_UTECHKI).toBool();
}

bool DataStructure::getBAOTempCtrlFlag() const
{
	return op->get(ClientOptions::TEMP_CONTROL_BAO).toBool();
}

bool DataStructure::getBAOType() const
{
	return op->get(ClientOptions::BAO_TYPE).toBool();
}

bool DataStructure::getAalogTdCtrlFlag() const
{
	return op->get(ClientOptions::ANALOG_TD_CTRL).toBool();
}

void DataStructure::getBAOFlags(bool& flag, bool& warm)
{
	flag = op->get(ClientOptions::RES_CONTROL_BAO).toBool();
	warm = op->get(ClientOptions::warm_CONTROL_BAO).toBool();
}

void DataStructure::setBAOFlags(bool flag, bool warm)
{
	emit setBAOFlagsSignal(flag, warm);
}

bool DataStructure::UCtrlFlag() const
{
	return op->get(ClientOptions::CTRL_U_UTECHKI).toBool();
}


void DataStructure::hasnewtdata(QVariantList data)
{
	emit hasnewtdata_signal(data);
}
