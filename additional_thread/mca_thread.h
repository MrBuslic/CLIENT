#ifndef MCA_THREAD_H
#define MCA_THREAD_H
#include "MyExecThread.hpp"
#include "../client_options.h"
#include "../mca_dll/MCAPUOP.h"

class MCAThread : public MyExecThread
{
	Q_OBJECT
public :
	MCAThread(QObject* parent = 0);
	void run();
	HANDLE signalFinish;
	HMODULE MCA_LIB;
	static DWORD simpleFunctions(PMSG_PUOP msg);
	QMap<BYTE kpa, QString func_name> getSimpleFuncMap()
	{
		return simple_func_map;
	}
private:
	void connectCallBacks(HMODULE hLib);
	QMap<BYTE kpa, QString func_name> simple_func_map;
signals:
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
};
#endif