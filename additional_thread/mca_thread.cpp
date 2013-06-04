#include "itc_object.h"
#include "mca_thread.h"
///Ñäåëàòü ñèãíàë êîòîðûé â ïîòîê âîçâðàùàåò ðåçóëüòàò èñïîëíåíèÿ ïðîöåññà(ñêîðåå âñåãî ïåðåêëþ÷èòüñÿ ñ ðåæèìà îæèäàíèÿ ñèãíàëîâ)
DWORD monsterFunc(PMSG_PUOP mca_puop)
{
	MCAThread mca_thread = ITCObject::Instance().getMCAThread();
	int res = 1;
	MSG_PUOP msg_puop = *mca_puop;
	switch(msg_puop.kop)
	{
		case OP_GETSTTEST1005 :
		{
			typedef DWORD (*StatusPuop)(PSTATUS_PUOP status);
			StatusPuop status_puop = (StatusPuop)GetProcAddress(mca_thread.MCA_LIB, "StatusPUOP");
			int int_state = 0;
			QMetaObject::invokeMethod(&mca_thread, "remoteState", Q_ARG(int&, int_state), Q_ARG(int*, &res));
			PSTATUS_PUOP cur_status;
			status_puop(cur_status);
		}
		break;
		break;
		case OP_SHOWMSG :
		{	
			std::string msg_str;
			std::copy(msg_puop.MsgOp.kop, msg_puop.MsgOp.kop + msg_puop.MsgOp.len, msg_str.begin()); 
			QString msg = QString().fromStdString(msg_str);
			QStringList btnsText;
			int btnClickedIndex = -1;
			QMetaObject::invokeMethod(&mca_thread, "remoteShowMsg", Q_ARG(QString, msg), Q_ARG(QStringList, btnsText), Q_ARG(int*, &btnClickedIndex), Q_ARG(int*, &res));
			WaitForSingleObject(ITCObject::Instance().getMCAThread().signalFinish, INFINITE);
		}
		break;
		case OP_SETTESTNUM:
		{
			QString path;
			int timeDelay;
			QMetaObject::invokeMethod(&mca_thread, "remoteAddProcess", Q_ARG(QString, path), Q_ARG(int, timeDelay), Q_ARG(int, res));
		}
		break;
		case OP_LOADPO:
		{
			if(ITCObject::Instance().getAutoExecThread().getMode() != AutoExecThread::EVENT_LOOP)
				return 1;

			QString str_name;
			std::copy(msg_puop.POcbk.name, msg_puop.POcbk.name + 255, str_name.begin());
			QString vm = msg_puop.POcbk.vm ? "ÂÌ" + msg_puop.POcbk.vm : "ÂÌ1, ÂÌ2, ÂÌ3, ÂÌ4";
			QString program = QString("ÂÂÎÄ_ÖÁÊ(%1, %2, [%3]);").arg(msg_puop.POcbk.type).arg(str_name).arg(vm);
			
			typedef DWORD (*SetPO)(BYTE result);
			SetPO set_po_res = (SetPO)GetProcAddress(mca_thread.MCA_LIB, "FinSetPO");
			res = ITCObject::Instance().execCommand(program).toInt();
			set_po_res(res);
		}
		break;
		case OP_COMPAREPO:
		{
			if(ITCObject::Instance().getAutoExecThread().getMode() != AutoExecThread::EVENT_LOOP)
				return 1;

			QString str_name;
			std::copy(msg_puop.POcbk.name, msg_puop.POcbk.name + 255, str_name.begin());
			QString vm = msg_puop.POcbk.vm ? "ÂÌ" + msg_puop.POcbk.vm : "ÂÌ1, ÂÌ2, ÂÌ3, ÂÌ4";
			QString program = QString("ÑÐÀÂÍÈÒÜ_ÖÁÊ(%1, %2, [%3]);").arg(msg_puop.POcbk.type).arg(str_name).arg(vm);
			

			typedef DWORD (*CompPO)(BYTE result);
			CompPO comp_po_res = (CompPO)GetProcAddress(mca_thread.MCA_LIB, "FinCmpPO");
			res = ITCObject::Instance().execCommand(program).toInt();
			comp_po_res(res);
		}
		break;
		case OP_KPRD_SENDKPI:
		{
			if(ITCObject::Instance().getAutoExecThread().getMode() != AutoExecThread::EVENT_LOOP)
				return 1;
			
			QString program = QString("ÂÛÄÀÒÜ_ÊÏÈ(%1, %2, %3, %4);")
				.arg(msg_puop.kpi.dwKPI[0])
				.arg(msg_puop.kpi.dwKPI[1])
				.arg(msg_puop.kpi.dwKPI[2])
				.arg(msg_puop.kpi.dwKPI[3]);
			res = ITCObject::Instance().execCommand(program).toInt();

			typedef DWORD (*SendKPI)(BYTE result);
			SendKPI send_kpi_res = (SendKPI)GetProcAddress(mca_thread.MCA_LIB, "FinSendKPI");
			res = ITCObject::Instance().execCommand(program).toInt();
			send_kpi_res(res);
		}
		break;
		case OP_KPRD_SENDSIGN:
		{
			if(ITCObject::Instance().getAutoExecThread().getMode() != AutoExecThread::EVENT_LOOP)
				return 1;

			QString signal="";
			std::copy(msg_puop.b, msg_puop.b + 3, signal.begin());
			QString program = QString("ÂÛÄÀÒÜ_ÊÏÐÄ(%1);").arg(signal);
			res = ITCObject::Instance().execCommand(program).toInt();

			/*typedef DWORD (*Status_PRD)(PSTATUS_PRD status);
			Status_PRD status_prd_res = (Status_PRD)GetProcAddress(mca_thread.MCA_LIB, "StatusPRD");
			res = ITCObject::Instance().execCommand(program).toInt();
			PSTATUS_PRD cur_prd_status;
			status_prd_res(cur_prd_status);*/
		}
		break;
		case OP_KPRD_GETSIGN :
		{
			if(ITCObject::Instance().getAutoExecThread().getMode() != AutoExecThread::EVENT_LOOP)
				return 1;
		}
		break;
	}
	return res;
}

DWORD MCAThread::simpleFunctions(PMSG_PUOP msg)
{
	int res = 1;
	MCAThread* mca = &ITCObject::Instance().getMCAThread();
	QMetaObject::invokeMethod(mca, mca->getSimpleFuncMap().value(msg->kop).toStdString().c_str(), Q_ARG(int*, &res));

}

MCAThread::MCAThread(QObject* parent) 
		: MyExecThread(parent), signalFinish(CreateEventA(0, false, false, "signalFinish")), MCA_LIB(NULL)
{
	simple_func_map.insert(OP_SETISXSTATE, "remoteResetState");
	simple_func_map.insert(OP_STARTTEST, "remoteStartExec");
	simple_func_map.insert(OP_STAYTEST, "remotePauseExec");
	simple_func_map.insert(OP_CONTTEST, "remoteContinueExec");
	simple_func_map.insert(OP_STOPTEST, "remoteStopExec");
};

void MCAThread::remoteShowMsgSlot(QString msg, QStringList btnsText, int& btnClickedIndex, int& res)
{
	emit remoteShowMsg(msg, btnsText, &btnClickedIndex, &res);
	WaitForSingleObject(signalFinish, INFINITE);
}
void MCAThread::remoteStateSlot(QString& stateStr, int& res)
{
	emit remoteState(stateStr, &res);
	WaitForSingleObject(signalFinish, INFINITE);
}

void MCAThread::remoteResetStateSlot(int& res)
{
	emit remoteResetState(&res);
	WaitForSingleObject(signalFinish, INFINITE);
}
void MCAThread::remoteAddProcessSlot(QString path, int timeDelay, int& res)
{
	emit remoteAddProcess(path, timeDelay, &res);
	WaitForSingleObject(signalFinish, INFINITE);
}
void MCAThread::remoteStartExecSlot(int& res)
{
	emit remoteStartExec(&res);
	WaitForSingleObject(signalFinish, INFINITE);
}
void MCAThread::remotePauseExecSlot(int& res)
{
	emit remotePauseExec(&res);
	WaitForSingleObject(signalFinish, INFINITE);
}
void MCAThread::remoteContinueExecSlot(int& res)
{
	emit remoteContinueExec(&res);
	WaitForSingleObject(signalFinish, INFINITE);
}
void MCAThread::remoteStopExecSlot(int& res)
{
	emit remoteStopExec(&res);
	WaitForSingleObject(signalFinish, INFINITE);
}
void MCAThread::remoteLoadPoCBKSlot(QString type, QString fname, QString vm, int& res)
{
	emit remoteLoadPoCBK(type, fname, vm, &res);
	WaitForSingleObject(signalFinish, INFINITE);
}
void MCAThread::remoteComparePoCBKSlot(QString type, QString fname, QString vm, int& res)
{
	emit remoteLoadPoCBK(type, fname, vm, &res);
	WaitForSingleObject(signalFinish, INFINITE);
}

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
