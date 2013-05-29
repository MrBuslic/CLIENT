#ifndef MCA_THREAD_H
#define MCA_THREAD_H
#include "MyExecThread.hpp"
#include "../client_options.h"

class MCAThread : public MyExecThread
{
	Q_OBJECT
public :
	MCAThread(QObject* parent = 0) : MyExecThread(parent), signalFinish(CreateEventA(0, false, false, "signalFinish"))
	{};
	void run();
	HANDLE signalFinish;
signals:
	void remoteShowMsg(QString msg, QStringList btnsText, int* btnClickedIndex, int* res);
	void remoteState(QString& stateStr, int* res);
	void remoteResetState(int* res);
	void remoteAddProcess(QString, int, int*);
	void remoteStartExec(int* res);
	void remotePauseExec(int* res);
	void remoteContinueExec(int* res);
	void remoteStopExec(int* res);
	void remoteLoadPoCBK(QString type, QString fname, QString vm, int* res);
	void remoteComparePoCBK(QString type, QString fname, QString vm, int* res);
public slots:
	void remoteShowMsgSlot(QString msg, QStringList btnsText, int& btnClickedIndex, int& res);
	void remoteStateSlot(QString& stateStr, int& res);
	void remoteResetStateSlot(int& res);
	void remoteAddProcessSlot(QString path, int timeDelay, int& res);
	void remoteStartExecSlot(int& res);
	void remotePauseExecSlot(int& res);
	void remoteContinueExecSlot(int& res);
	void remoteStopExecSlot(int& res);
	void remoteLoadPoCBKSlot(QString type, QString fname, QString vm, int& res);
	void remoteComparePoCBKSlot(QString type, QString fname, QString vm, int& res);
};
#endif