#include "itc_object.h"
#include "mca_thread.h"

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

void MCAThread::run()
{
		//::CoInitialize(0);
	
		int event_loop_time_delay = op->get(ClientOptions::SYS_EVENT_LOOP_DEL).toInt();
		while(execute)
		{
			Sleep(event_loop_time_delay);
			QApplication::processEvents(QEventLoop::EventLoopExec);


			LOGSMODEL::Instance().addProtocol("BEFORE_START!");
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

			Sleep(10000);
			remotePauseExecSlot(res);
			LOGSMODEL::Instance().addProtocol(QString("remotePauseExec res = %1").arg(res ? "NORMA" : "NO NORMA"));

			Sleep(5000);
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
			LOGSMODEL::Instance().addProtocol(QString("remoteComparePoCBK res = %1").arg(res ? "NORMA" : "NO NORMA"));
			
		}
		//::CoUninitialize();
}
