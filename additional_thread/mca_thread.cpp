#include "itc_object.h"
#include "mca_thread.h"
///Ñäåëàòü ñèãíàë êîòîðûé â ïîòîê âîçâðàùàåò ðåçóëüòàò èñïîëíåíèÿ ïðîöåññà(ñêîðåå âñåãî ïåðåêëþ÷èòüñÿ ñ ðåæèìà îæèäàíèÿ ñèãíàëîâ)

void getTest1005State(PMSG_PUOP mca_puop)
{
	MCAThread mca_thread = ITCObject::Instance().getMCAThread();
	QMetaObject::invokeMethod(&mca_thread, "remoteState");
	QTimer::singleShot(3000, &mca_thread, SLOT(getTest1005StateReturn()));
}

void getTest1005StateReturn()
{
	MCAThread mca_thread = ITCObject::Instance().getMCAThread();
	typedef DWORD (*StatusPuop)(PSTATUS_PUOP status);
	StatusPuop status_puop = (StatusPuop)GetProcAddress(mca_thread.MCA_LIB, "StatusPUOP");
	PSTATUS_PUOP cur_status;
	cur_status->wStatus = ITCObject::Instance().getTest1005State();
	cur_status->error = ITCObject::Instance().readRes().toInt();
	status_puop(cur_status);
}

void showMsg(PMSG_PUOP mca_puop)
{
	QString msg_str;
	MCAThread mca_thread = ITCObject::Instance().getMCAThread();
	MSG_PUOP msg_puop = *mca_puop;
	std::copy(msg_puop.MsgOp.kop, msg_puop.MsgOp.kop + msg_puop.MsgOp.len, msg_str.begin()); 
	LOGSMODEL::Instance().addProtocol(msg_str);
}

void setTestNum(PMSG_PUOP mca_puop)
{
	MCAThread mca_thread = ITCObject::Instance().getMCAThread();
	QMap<int, QString> test_map;
	MSG_PUOP msg_puop = *mca_puop;
	int timeDelay = 0;
	QString path = test_map.value(msg_puop.Ntest);
	QMetaObject::invokeMethod(&mca_thread, "remoteAddProcess", Q_ARG(QString, path), Q_ARG(int, timeDelay));
	QTimer::singleShot(2000, &mca_thread, SLOT(setTestNumReturn()));
}

void setTestNumReturn()
{
	getTest1005StateReturn();
}

void setTest1005ResetState(PMSG_PUOP mca_puop)
{
	MCAThread mca_thread = ITCObject::Instance().getMCAThread();
	QMetaObject::invokeMethod(&mca_thread, "remoteResetState");
	QTimer::singleShot(3000, &mca_thread, SLOT(setTestNumReturn()));
};

void setTest1005ResetStateReturn()
{
	getTest1005StateReturn();
}

void startTest(PMSG_PUOP mca_puop)
{
	MCAThread mca_thread = ITCObject::Instance().getMCAThread();
	QMetaObject::invokeMethod(&mca_thread, "remoteStartExec");
	QTimer::singleShot(3000, &mca_thread, SLOT(startTestReturn()));
};

void startTestReturn()
{
	getTest1005StateReturn();
}

void pauseTest(PMSG_PUOP mca_puop)
{
	MCAThread mca_thread = ITCObject::Instance().getMCAThread();
	QMetaObject::invokeMethod(&mca_thread, "remotePauseExec");
	QTimer::singleShot(3000, &mca_thread, SLOT(pauseTestReturn()));
};

void pauseTestReturn()
{
	getTest1005StateReturn();
}

void continueTest(PMSG_PUOP mca_puop)
{
	MCAThread mca_thread = ITCObject::Instance().getMCAThread();
	QMetaObject::invokeMethod(&mca_thread, "remoteContinueExec");
	QTimer::singleShot(3000, &mca_thread, SLOT(continueTestReturn()));
};

void continueTestReturn()
{
	getTest1005StateReturn();
}

void stopTest(PMSG_PUOP mca_puop)
{
	MCAThread mca_thread = ITCObject::Instance().getMCAThread();
	QMetaObject::invokeMethod(&mca_thread, "remoteStopExec");
	QTimer::singleShot(3000, &mca_thread, SLOT(stopTestReturn()));
};

void stopTestReturn()
{
	getTest1005StateReturn();
}

void sendKPI(PMSG_PUOP mca_puop)
{
	MCAThread mca_thread = ITCObject::Instance().getMCAThread();
	MSG_PUOP msg_puop = *mca_puop;
	/*if(ITCObject::Instance().getAutoExecThread().getMode() != AutoExecThread::EVENT_LOOP)
				return 1;*/
			
	QString program = QString("ÂÛÄÀÒÜ_ÊÏÈ(%1, %2, %3, %4);")
		.arg(msg_puop.kpi.dwKPI[0])
		.arg(msg_puop.kpi.dwKPI[1])
		.arg(msg_puop.kpi.dwKPI[2])
		.arg(msg_puop.kpi.dwKPI[3]);

	QMetaObject::invokeMethod(&mca_thread, "execRemoteCommand", Q_ARG(QString, program));
	QTimer::singleShot(10000, &mca_thread, SLOT(sendKPIReturn()));
}

void sendKPIReturn()
{
	MCAThread mca_thread = ITCObject::Instance().getMCAThread();
	
	typedef DWORD (*SendKPI)(BYTE result);
	SendKPI send_kpi_res = (SendKPI)GetProcAddress(mca_thread.MCA_LIB, "FinSendKPI");
	int res = ITCObject::Instance().readRes().toInt();
	send_kpi_res(res);
	getTest1005StateReturn();
}


void loadPO(PMSG_PUOP mca_puop)
{
	MCAThread mca_thread = ITCObject::Instance().getMCAThread();
	MSG_PUOP msg_puop = *mca_puop;
	/*if(ITCObject::Instance().getAutoExecThread().getMode() != AutoExecThread::EVENT_LOOP)
				return 1;*/
			
	QString str_name;
	std::copy(msg_puop.POcbk.name, msg_puop.POcbk.name + 255, str_name.begin());
	QString vm = msg_puop.POcbk.vm ? "ÂÌ" + msg_puop.POcbk.vm : "ÂÌ1, ÂÌ2, ÂÌ3, ÂÌ4";
	QString program = QString("ÂÂÎÄ_ÖÁÊ(%1, %2, [%3]);").arg(msg_puop.POcbk.type).arg(str_name).arg(vm);

	QMetaObject::invokeMethod(&mca_thread, "execRemoteCommand", Q_ARG(QString, program));
	QTimer::singleShot(10000, &mca_thread, SLOT(loadPOReturn()));
}

void loadPOReturn()
{
	MCAThread mca_thread = ITCObject::Instance().getMCAThread();

	typedef DWORD (*SetPO)(BYTE result);
	SetPO set_po_res = (SetPO)GetProcAddress(mca_thread.MCA_LIB, "FinSetPO");
	int res = ITCObject::Instance().readRes().toInt();
	set_po_res(res);
	getTest1005StateReturn();
}

void comparePO(PMSG_PUOP mca_puop)
{
	MCAThread mca_thread = ITCObject::Instance().getMCAThread();
	MSG_PUOP msg_puop = *mca_puop;
	QString str_name;
	std::copy(msg_puop.POcbk.name, msg_puop.POcbk.name + 255, str_name.begin());
	QString vm = msg_puop.POcbk.vm ? "ÂÌ" + msg_puop.POcbk.vm : "ÂÌ1, ÂÌ2, ÂÌ3, ÂÌ4";
	QString program = QString("ÑÐÀÂÍÈÒÜ_ÖÁÊ(%1, %2, [%3]);").arg(msg_puop.POcbk.type).arg(str_name).arg(vm);

	QMetaObject::invokeMethod(&mca_thread, "execRemoteCommand", Q_ARG(QString, program));
	QTimer::singleShot(10000, &mca_thread, SLOT(comparePOResult()));
}

void comparePOResult()
{
	MCAThread mca_thread = ITCObject::Instance().getMCAThread();

	typedef DWORD (*CompPO)(BYTE result);
	CompPO comp_po_res = (CompPO)GetProcAddress(mca_thread.MCA_LIB, "FinCmpPO");
	int res = ITCObject::Instance().readRes().toInt();
	comp_po_res(res);
	getTest1005StateReturn();
}

void getPRDState()
{

}

void kprdSendSign(PMSG_PUOP mca_puop)
{
	MCAThread mca_thread = ITCObject::Instance().getMCAThread();
	MSG_PUOP msg_puop = *mca_puop;
	QString signal="";
	std::copy(msg_puop.b, msg_puop.b + 3, signal.begin());
	QString program = QString("ÂÛÄÀÒÜ_ÊÏÐÄ(%1);").arg(signal);
	
	QMetaObject::invokeMethod(&mca_thread, "execRemoteCommand", Q_ARG(QString, program));
	QTimer::singleShot(10000, &mca_thread, SLOT(kprdSendSignReturn()));
}

void kprdSendSignReturn()
{
	MCAThread mca_thread = ITCObject::Instance().getMCAThread();
	typedef DWORD (*Status_PRD)(PSTATUS_PRD status);
	Status_PRD status_prd_res = (Status_PRD)GetProcAddress(mca_thread.MCA_LIB, "StatusPRD");
	int res = ITCObject::Instance().readRes().toInt();
	PSTATUS_PRD cur_prd_status;
	status_prd_res(cur_prd_status);
	getTest1005StateReturn();
	getPRDState();
}

void kprdGetSign(PMSG_PUOP mca_puop)
{
	MCAThread mca_thread = ITCObject::Instance().getMCAThread();
	MSG_PUOP msg_puop = *mca_puop;
	QString program = QString("ÊÎÍÒÐÎËÜ_Ðâûõ_ÊÏÐÄ(\"test_prd_signal\");");
	
	QMetaObject::invokeMethod(&mca_thread, "execRemoteCommand", Q_ARG(QString, program));
	QTimer::singleShot(10000, &mca_thread, SLOT(kprdGetSignReturn()));
}

void kprdGetSignReturn()
{
	MCAThread mca_thread = ITCObject::Instance().getMCAThread();
	QVariantList ret_params = ITCObject::Instance().getAutoExecThread().getParam(AutoExecThread::RETURN_PARAMS).toList();
	STATUS_PRD status;
	status.Pout = ret_params.first().toFloat();

	typedef DWORD (*STATUS_PRD)(PSTATUS_PRD status);
	STATUS_PRD status_prd = (STATUS_PRD)GetProcAddress(mca_thread.MCA_LIB, "StatusPRD");
	status_prd(&status);
	getTest1005StateReturn();
	getPRDState();
}

void kprdSetPowerOSN(PMSG_PUOP mca_puop)
{
	MCAThread mca_thread = ITCObject::Instance().getMCAThread();
	MSG_PUOP msg_puop = *mca_puop;
	QString program = QString("ÓÑÒÀÍÎÂÈÒÜ_ÌÎÙÍÎÑÒÜ_ÊÏÐÄ(%1);").arg(msg_puop.power);
	
	QMetaObject::invokeMethod(&mca_thread, "execRemoteCommand", Q_ARG(QString, program));
	QTimer::singleShot(10000, &mca_thread, SLOT(kprdSetPowerOSNReturn()));
}

void kprdSetPowerOSNReturn()
{
	getTest1005StateReturn();
	getPRDState();
}

void kprdSetAntenna(PMSG_PUOP mca_puop)
{
	MCAThread mca_thread = ITCObject::Instance().getMCAThread();
	MSG_PUOP msg_puop = *mca_puop;
	QString program = QString("ÏÎÄÊËÞ×ÈÒÜ_ÊÏÐÄ_ÂÕÎÄ(%1);").arg(msg_puop.aerial);
	
	QMetaObject::invokeMethod(&mca_thread, "execRemoteCommand", Q_ARG(QString, program));
	QTimer::singleShot(10000, &mca_thread, SLOT(kprdSetAntennaReturn()));
}

void kprdSetAntennaReturn()
{
	getTest1005StateReturn();
	getPRDState();
}

void kprdSetDiskLit(PMSG_PUOP mca_puop)
{
	MCAThread mca_thread = ITCObject::Instance().getMCAThread();
	MSG_PUOP msg_puop = *mca_puop;
	QString program = QString("ÏÎÄÊËÞ×ÈÒÜ_ÊÏÐÄ_ÂÕÎÄ(%1);").arg(msg_puop.aerial);
	
	QMetaObject::invokeMethod(&mca_thread, "execRemoteCommand", Q_ARG(QString, program));
	QTimer::singleShot(10000, &mca_thread, SLOT(kprdSetAntennaReturn()));
}

void kprdSetDiskLitReturn()
{
	getTest1005StateReturn();
	getPRDState();
}

void kprdSetLitRast(PMSG_PUOP mca_puop)
{
	MCAThread mca_thread = ITCObject::Instance().getMCAThread();
	MSG_PUOP msg_puop = *mca_puop;
	QString program = QString("ÓÑÒÀÍÎÂÈÒÜ_ÊÏÐÄ_×ÀÑÒÎÒÀ(%1, %2);").arg(msg_puop.setLitKPRD.numLit).arg(msg_puop.setLitKPRD.rasstr);
	
	QMetaObject::invokeMethod(&mca_thread, "execRemoteCommand", Q_ARG(QString, program));
	QTimer::singleShot(10000, &mca_thread, SLOT(kprdSetAntennaReturn()));
}

void kprdSetLitRastReturn()
{
	getTest1005StateReturn();
	getPRDState();
}

MCAThread::MCAThread(QObject* parent) 
		: MyExecThread(parent), signalFinish(CreateEventA(0, false, false, "signalFinish")), MCA_LIB(NULL)
{
};


void MCAThread::connectCallBacks(HMODULE hLib)
{
	typedef DWORD (*ptrAssignHandler)(OPER op, PtrToFunc ptr);

	ptrAssignHandler a_handler = (ptrAssignHandler)GetProcAddress(hLib, "AssignHandler");
	a_handler(OP_SHOWMSG, 
}

void MCAThread::run()
{
		//::CoInitialize(0);
		QString mca_dll_path = QCoreApplication::applicationDirPath() + "/MCAPUOP.dll";
		MCA_LIB = LoadLibrary(mca_dll_path.toStdWString().c_str());
		int event_loop_time_delay = op->get(ClientOptions::SYS_EVENT_LOOP_DEL).toInt();

		
		//Test remote
		/*LOGSMODEL::Instance().addProtocol("BEFORE_START!");
		int res = 0;
		int btn_ind = -1;
			
		remoteShowMsgSlot("test msg?", QStringList() << "yes" << "no", btn_ind, res);
		LOGSMODEL::Instance().addProtocol(QString("remoteShowMsg btn_ind = %1; res = %2").arg(btn_ind).arg(res ? "NORMA" : "NO NORMA"));

		QString state = "nothing";
		//remoteStateSlot(state, res);
		LOGSMODEL::Instance().addProtocol(QString("remoteState state = %1; res = %2").arg(state).arg(res ? "NORMA" : "NO NORMA"));
			
		Sleep(3000);

		//remoteResetStateSlot(res);
		LOGSMODEL::Instance().addProtocol(QString("remoteResetState res = %1").arg(res ? "NORMA" : "NO NORMA"));

		Sleep(3000);

		QString path = QCoreApplication::applicationDirPath() + "/processes/test_remote_pause.js";
		remoteAddProcessSlot(path, 3, res);
		LOGSMODEL::Instance().addProtocol(QString("remoteAddProcess path = %1; res = %2").arg(path).arg(res ? "NORMA" : "NO NORMA"));

		Sleep(5000);
		remoteStartExecSlot(res);
		LOGSMODEL::Instance().addProtocol(QString("remoteStartExec res = %1").arg(res ? "NORMA" : "NO NORMA"));

		Sleep(5000);
		remotePauseExecSlot(res);
		LOGSMODEL::Instance().addProtocol(QString("remotePauseExec res = %1").arg(res ? "NORMA" : "NO NORMA"));

		Sleep(10000);
		remoteContinueExecSlot(res);
		LOGSMODEL::Instance().addProtocol(QString("remoteContinueExec res = %1").arg(res ? "NORMA" : "NO NORMA"));

		Sleep(15000);
		remoteStopExecSlot(res);
		LOGSMODEL::Instance().addProtocol(QString("remoteStopExec res = %1").arg(res ? "NORMA" : "NO NORMA"));

		Sleep(5000);
		//remoteLoadPoCBKSlot("", "", "", res);
		LOGSMODEL::Instance().addProtocol(QString("remoteLoadPoCBK res = %1").arg(res ? "NORMA" : "NO NORMA"));

		Sleep(3000);
		//remoteComparePoCBKSlot("", "", "", res);
		LOGSMODEL::Instance().addProtocol(QString("remoteComparePoCBK res = %1").arg(res ? "NORMA" : "NO NORMA"));*/
		//Finish test
		while(execute)
		{
			Sleep(event_loop_time_delay);
			QApplication::processEvents(QEventLoop::EventLoopExec);
		}
		//::CoUninitialize();
		FreeLibrary(MCA_LIB);
}
