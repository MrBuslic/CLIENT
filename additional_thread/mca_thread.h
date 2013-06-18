#ifndef MCA_THREAD_H
#define MCA_THREAD_H
/*#include "MyExecThread.hpp"
#include "../client_options.h"
#include "../mca_dll/MCAPUOP.h"

class MCAThread : public MyExecThread
{
	Q_OBJECT
public :
	MCAThread(QObject* parent = 0);
	void run();
	HANDLE finishExec;
	HMODULE MCA_LIB;
	enum FUNC_KEYS{CON_IBEP = 0, DISC_IBEP, SET_NO_COM_BS, SET_COM_BS, RESET_NO_COM_BS, \
		RESET_COM_BS, SET_CNTR_I, RESET_CNTR_I,SET_CNTR_I_TIME, SET_U, IBEP_INFO, IBEP_STATE};
	DWORD getRes()
	{
		mutex.lock();
		DWORD tmp = res;
		mutex.unlock();
		return tmp;
	}
	void setRes(DWORD _res)
	{
		mutex.lock();
		res = _res;
		mutex.unlock();
	}
	void setFuncArgs(QVariant func_args)
	{
		mutex.lock();
		f_args = func_args;
		mutex.unlock();
	}
	QVariant getFuncArgs()
	{
		mutex.lock();
		QVariant tmp = f_args;
		mutex.unlock();
		return tmp;
	}
private:
	QVariant f_args;
	DWORD res;
	QMutex mutex;
	DWORD connectIBEP();
	DWORD disconnectIBEP();
	DWORD SetNoCommBS();
	DWORD SetCommBS();
	DWORD ResetCommBS();
	DWORD ResetNoCommBS();
	DWORD SetCntrIut();
	DWORD ResetCntrIut();
	DWORD SetTimeCntrIut(WORD Time);
	DWORD SetU(float U);
	DWORD GetIBEPInfo(pIBEPINFO  info);
	DWORD GetStateIBEP(pIBEPSTATE state);
	QLis<int> exec_queue;
	void connectCallBacks(HMODULE hLib);
/*signals:
	void remoteShowMsg(QString msg, QStringList btnsText, int* btnClickedIndex, int* res);
	void remoteState(int* stateStr, int* res);
	void remoteResetState(int* res);
	void remoteAddProcess(QString, int, int*);
	void remoteStartExec(int* res);
	void remotePauseExec(int* res);
	void remoteContinueExec(int* res);
	void remoteStopExec(int* res);
	void remoteLoadPoCBK(QString type, QString fname, QString vm, int* res);
	void remoteComparePoCBK(QString type, QString fname, QString vm, int* res);
};*/
#endif