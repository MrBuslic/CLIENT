#include "itc_object.h"
#include "mca_thread.h"
int MCAThread::emitSignal(int signal_type, QVariant params)
{
	switch(signal_type)
	{
	    case RESET_STATE :
			emit remoteResetState();
		case START :
			emit remoteStartExec();
		case PAUSE :
			emit  remotePauseExec();
		case CONTINUE :
			emit remoteContinueExec();
		case STOP : 
			emit remoteStopExec();
			WaitForSingleObject(signalFinish, INFINITE);
		break;
		case LOAD :
		case COMPARE:
		case ADD :
		{
			QVariantList vals = params.toList();
			if(vals.count() == 2)
				emit remoteAddProcess(vals.first().toString(), vals.at(1).toInt());
		}
		break;
		case SHOW_MSG :
		break;
		case STATE:
		break;
		default:
		LOGSMODEL::Instance().addProtocol("Ошибка вызова сигнала удаленным контроллером: неизвестный сигнал.");
	}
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
			//int btn_ind = -1;
			
			emit remoteShowMsg("test msg?", QStringList() << "yes" << "no");
			WaitForSingleObject(signalFinish, INFINITE);
			QVariantList vals = res.toList();
			LOGSMODEL::Instance().addProtocol(QString("remoteShowMsg btn_ind = %1; res = %2").arg(vals.at(1).toInt()).arg(vals.first().toBool() ? "NORMA" : "NO NORMA"));

			QString state = "nothing";
			emit remoteState(state, res);
			LOGSMODEL::Instance().addProtocol(QString("remoteState state = %1; res = %2").arg(state).arg(res ? "NORMA" : "NO NORMA"));
			
			Sleep(3000);

			emit remoteResetState(res);
			LOGSMODEL::Instance().addProtocol(QString("remoteResetState res = %1").arg(res ? "NORMA" : "NO NORMA"));

			Sleep(3000);

			QString path = QCoreApplication::applicationDirPath() + "/processes/test_remote_pause.js";
			emit remoteAddProcess(path, 3, res);
			LOGSMODEL::Instance().addProtocol(QString("remoteAddProcess path = %1; res = %2").arg(path).arg(res ? "NORMA" : "NO NORMA"));

			Sleep(5000);
			emit remoteStartExec(res);
			LOGSMODEL::Instance().addProtocol(QString("remoteStartExec res = %1").arg(res ? "NORMA" : "NO NORMA"));

			Sleep(10000);
			emit remotePauseExec(res);
			LOGSMODEL::Instance().addProtocol(QString("remotePauseExec res = %1").arg(res ? "NORMA" : "NO NORMA"));

			Sleep(5000);
			emit remoteContinueExec(res);
			LOGSMODEL::Instance().addProtocol(QString("remoteContinueExec res = %1").arg(res ? "NORMA" : "NO NORMA"));

			Sleep(5000);
			emit remoteStopExec(res);
			LOGSMODEL::Instance().addProtocol(QString("remoteStopExec res = %1").arg(res ? "NORMA" : "NO NORMA"));

			Sleep(5000);
			emit remoteLoadPoCBK("", "", "", res);
			LOGSMODEL::Instance().addProtocol(QString("remoteLoadPoCBK res = %1").arg(res ? "NORMA" : "NO NORMA"));

			Sleep(3000);
			emit remoteComparePoCBK("", "", "", res);
			LOGSMODEL::Instance().addProtocol(QString("remoteComparePoCBK res = %1").arg(res ? "NORMA" : "NO NORMA"));

		}

		//::CoUninitialize();
}