#ifndef MCA_THREAD_H
#define MCA_THREAD_H
#include "MyExecThread.hpp"
#include "../client_options.h"

class MCAThread : public MyExecThread
{
	Q_OBJECT
public :
	MCAThread(QObject* parent = 0) : MyExecThread(parent)
		signalFinish(CreateEventA(0, false, false, "signalFinish")),
	{};
	void run();
	void setRes(QVariant res);
	HANDLE signalFinish;
	enum MCA_SIGNAL_TYPES {SHOW_MSG=0, STATE, RESET_STATE, ADD, START, PAUSE, CONTINUE, STOP, LOAD, COMPARE};
signals:
	void remoteShowMsg(QString msg, QStringList btnsText);
	void remoteState(QString& stateStr);
	void remoteResetState();
	void remoteAddProcess(QString path, int timeDelay);
	void remoteStartExec();
	void remotePauseExec();
	void remoteContinueExec();
	void remoteStopExec();
	void remoteLoadPoCBK(QString type, QString fname, QString vm);
	void remoteComparePoCBK(QString type, QString fname, QString vm);
private:
	QVariant res;
	int emitSignal(int signal_type, QVariant params);
};
#endif