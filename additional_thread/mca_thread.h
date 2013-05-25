#ifndef MCA_THREAD_H
#define MCA_THREAD_H

#include "MyExecThread.hpp"
#include "../client_options.h"

class MCAThread : public MyExecThread
{
public:
	MCAThread(QObject* parent = 0) : MyExecThread(parent)
	{};
/*protected:
	void run ();*/
signals:
	void remoteShowMsg(QString msg, QStringList btnsText, int& btnClickedIndex, int& res);
	void remoteState(QString& stateStr, int& res);
	void remoteResetState(int& res);
	void remoteAddProcess(QString, int, int&);
	void remoteStartExec(int& res);
	void remotePauseExec(int& res);
	void remoteContinueExec(int& res );
	void remoteStopExec(int& res);
	void remoteLoadPoCBK(QString type, QString fname, QString vm, int& res);
	void remoteComparePoCBK(QString type, QString fname, QString vm, int& res);
};
#endif