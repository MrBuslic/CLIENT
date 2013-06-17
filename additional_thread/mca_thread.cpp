/*#include "itc_object.h"
#include "mca_thread.h"

MCAThread::MCAThread(QObject* parent) : finishExec(CreateEventA(0, false, false, "finishExecEvent")), res(0)
{
	simple_func_map.insert(CON_IBEP, connectIBEP);
	simple_func_map.insert(DISC_IBEP, disconnectIBEP);
	simple_func_map.insert(SET_NO_COM_BS, SetNoCommBS);
	simple_func_map.insert(SET_COM_BS, SetCommBS);
	simple_func_map.insert(RESET_NO_COM_BS, ResetNoCommBS);
	simple_func_map.insert(RESET_COM_BS, ResetCommBS);
	simple_func_map.insert(SET_CNTR_I, SetCntrIut);
	simple_func_map.insert(RESET_CNTR_I, ResetCntrIut);
}

DWORD MCAThread::connectIBEP()
{
	typedef DWORD (*conIBep)();
	conIBep con_ibep = (conIBep)GetProcAddress(MCA_LIB, "ConnectIBEP");
	return con_ibep();
}

DWORD MCAThread::SetNoCommBS()
{
	typedef DWORD (*setNoCom)();
	setNoCom setNoComNs = (setNoCom)GetProcAddress(MCA_LIB, "SetNoCommNS");
	return setNoComNs();
}	

DWORD MCAThread::SetCommBS()
{
	typedef DWORD (*setCombs)();
	setCombs setComBS = (setCombs)GetProcAddress(MCA_LIB, "SetCommBS");
	return setComBS();
}

DWORD MCAThread::ResetCommBS()
{
	typedef DWORD (*resetCom)();
	resetCom reset_com_bs = (resetCom)GetProcAddress(MCA_LIB, "ResetCommBS");
	return reset_com_bs();
}

DWORD MCAThread::ResetNoCommBS()
{
	typedef DWORD (*resetNoCom)();
	resetNoCom reset_no_com_bs = (resetNoCom)GetProcAddress(MCA_LIB, "ResetNoCommBS");
	return reset_com_bs();
}

DWORD MCAThread::disconnectIBEP()
{
	typedef DWORD (*discIbep)();
	discIbep disc_ibep = (discIbep)GetProcAddress(MCA_LIB, "DisconnectIBEP");
	return disc_ibep();

}

void MCAThread::run()
{
		::CoInitialize(0);
		QString mca_dll_path = QCoreApplication::applicationDirPath() + "/MCAPUOP.dll";
		MCA_LIB = LoadLibrary(mca_dll_path.toStdWString().c_str());
		int event_loop_time_delay = op->get(ClientOptions::SYS_EVENT_LOOP_DEL).toInt();

		
		
		while(execute)
		{
			ResetEvent(finishExec);
			/*WaitForSingleObject(ITCObject::Instance().autoThreadExec, INFINITE);
			ResetEvent(ITCObject::Instance().autoThreadExec);*/
			/*Переключение режимов работы: 
			 * 1) Ожидание сигналов от сервера
			 * 2) Подключение к серверу
			 * 3) Тестирование модулей
			 * 4) Установка зависимости модулей на сервере
			 * 5) Запрос списка модулей с сервера
			 * 6) Запуск повторного тестирования оборудования из панели управления + запрет на любые действия до окончания 
			 * 7) Нормальный - исполнение директивы
			 */
/*			do
			{
				Sleep(event_loop_time_delay);
				QApplication::processEvents(QEventLoop::EventLoopExec);
			}while(exec_queue.isEmpty() && execute);

			if(exec_queue.isEmpty())//Если вышел из ожидания  сигналов и очередь пуста значит требуется завершить поток
				break;

			mutex.lock();
			int func_key = exec_queue.takeFirst();
			mutex.unlock();

			switch(func_key)
			{
			    case SET_CNTR_I_TIME :
				{
					QVariant args = getFuncArgs();
				}
				break;
			    case SET_U :
				break;
				case IBEP_INFO :
				break;
				case IBEP_STATE :
				break;
				default
				{
					if(simple_func_map.contains(func_key))
						setRes(simple_func_map.value(func_key)());
					else
						LOGSMODEL::Instance().addProtocol("");
				}
				SetEvent(finishExec);
			}
		
		}
		FreeLibrary(MCA_LIB);
		::CoUninitialize();
}

///Сделать сигнал который в поток возвращает результат исполнения процесса(скорее всего переключиться с режима ожидания сигналов)
/*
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
			
/*	QString program = QString("ВЫДАТЬ_КПИ(%1, %2, %3, %4);")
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

	QString str_name;
	std::copy(msg_puop.POcbk.name, msg_puop.POcbk.name + 255, str_name.begin());
	QString vm = msg_puop.POcbk.vm ? "ВМ" + msg_puop.POcbk.vm : "ВМ1, ВМ2, ВМ3, ВМ4";
	QString program = QString("ВВОД_ЦБК(%1, %2, [%3]);").arg(msg_puop.POcbk.type).arg(str_name).arg(vm);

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
	QString vm = msg_puop.POcbk.vm ? "ВМ" + msg_puop.POcbk.vm : "ВМ1, ВМ2, ВМ3, ВМ4";
	QString program = QString("СРАВНИТЬ_ЦБК(%1, %2, [%3]);").arg(msg_puop.POcbk.type).arg(str_name).arg(vm);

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
	QString program = QString("ВЫДАТЬ_КПРД(%1);").arg(signal);
	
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
	QString program = QString("КОНТРОЛЬ_Рвых_КПРД(\"test_prd_signal\");");
	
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
	QString program = QString("УСТАНОВИТЬ_МОЩНОСТЬ_КПРД(%1);").arg(msg_puop.power);
	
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
	QString program = QString("ПОДКЛЮЧИТЬ_КПРД_ВХОД(%1);").arg(msg_puop.aerial);
	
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
	QString program = QString("ПОДКЛЮЧИТЬ_КПРД_ВХОД(%1);").arg(msg_puop.aerial);
	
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
	QString program = QString("УСТАНОВИТЬ_КПРД_ЧАСТОТА(%1, %2);").arg(msg_puop.setLitKPRD.numLit).arg(msg_puop.setLitKPRD.rasstr);
	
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
}*/