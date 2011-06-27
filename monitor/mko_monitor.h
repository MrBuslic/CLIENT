#ifndef MKO_MONITOR_H
#define MKO_MONITOR_H
#include <QtCore>
class Mko_Monitor : public QThread
{
	Q_OBJECT
public:
	Mko_Monitor(QObject* parent = 0) : QThread(parent), ended(false){}
	void end_thread();
private:
	bool ended;
protected:
	void run();
signals:
	void mko_log(const QString& str);
	void omniBusError(const QString &error);
};

#endif