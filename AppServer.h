#pragma once

#include "qdatetime.h"
#include "qmutex.h"


#include <boost/noncopyable.hpp>
#include <qdialog.h>
#include <qvariant.h>
#include <qdebug.h>
#include <Windows.h>



class ClientKika : public QObject
{
	Q_OBJECT

public:
	ClientKika(QObject *parent = 0);
	~ClientKika();
	void formSubscribersList(QVariantList ab_list, QVariantList& a_list, QVariantList& m_list, QVariantList& s_list);
	void scripts_emit();
	static void setMkoProxyState(bool state)
	{
		ClientKika::mko_signal = state;
	}
public slots:
	//ТЕСТ
	int test(int a)
	{
		if(a==3) 
		{ return 0; }
		else     
		{  return 1;}
	}
	int operabilityTest(int& state);
	int sendKPI(const QVariantList data, int way);
	int subscriberCreate(int addr, int mko);
	int subscriberDelete(int addr, int mko);
	int subscriberExists(int addr, int mko);
	int simulatedAbonentSetData(int mko, int addr, int saddr, int time, const QVariantList data);
	bool turnOnImca();
	bool turnOffImca();
	int currentBoardTime(int& stepId, QDateTime& time);
	int boardTimeState();
	int readSubscriberData(int mko, int addr, int saddr, int wordnum, int& rw, QVariantList& data);
	int requestSimulatedSubscribersState(QVariantList& data_a, QVariantList& data_m, QVariantList& data_s);
	int scriptsInfo(QVariantList& n, QVariantList& s);
	int runScript(QString filename);
	int stopScript();
	int startSimulatedSubscriber(int addr);
	int stopSimulatedSubscriber(int addr);
	int copyReport(const QString filename, QDateTime time_start, QDateTime time_stop, QVariantList include_filt, QVariantList exclude_filt, int isJournal);
	int getArray(int time, int way, int aid, QVariantList& array);
	void script_finished();

	void onBoardTimeStep_slot(int stepId, QDateTime time);
	void onBoardTimeState_slot(int state);
	void AbImitatorsListUpdate(QVariantList ab_list);
	void showInputDialogSlot(QString context, QVariant* res);
	void showDialogSlot(QString context, QVariantList buttonList, int defaultValue, int timeout, int* res);
	void mkoExchange_slot(QVariantList _data);
	
	int setAttenuationLimit(int direction, double top, double bottom);
	int setAttenuationSuppression(int direction, int supression);
	int switchAntenna(int direction, QString port);
	int requestAttenuationPower(double& bkupiPower, double& riusPower);
	
	int getScript(QString filename);
	int rcvMsg(int msgID);
signals:
	void onBoardTimeStep(int stepId, QDateTime time);
	void onBoardTimeState(bool state);
	void mkoExchange(QVariantList data);
	void simulatedSubscribersState(QVariantList a, QVariantList m, QVariantList s);
	void currentScript(QString name);
	void showInputDialog(QString context, QString& res);
	void showDialog(QString context, QVariantList buttonList, int defaultValue, int timeout, int& res);
	void code732(int code);
	void scripts(QVariantList names, QVariantList states);
	void sendCtrl(QString ctrl, int msgID, int bvsMode, int uvParam);
private:
	QMutex mutex;
	static QDateTime cur_utc;
	static int bv_ind;
	static int script_running;
	static QString script_filename;
	static bool bv_counter_on;
	static bool bv_signal;
	static bool mko_signal;
	QMap<int, int> mko_lines;
	int mko_os;
	QVariantList mko_data;
	QVariantList ab_data;
};


class SignalCaller : public QObject, public boost::noncopyable
{
	Q_OBJECT
public:
	SignalCaller() {}

	static SignalCaller& Instance()
	{
		static SignalCaller inst;
		return inst;
	}
	SignalCaller(SignalCaller const&) = delete;
	SignalCaller& operator= (SignalCaller const&) = delete;

signals:
	void onBoardTimeStep(int stepId, QDateTime time);
	void onBoardTimeState(bool state);
	void mkoExchange(QVariantList data);
	void simulatedSubscribersState(QVariantList a, QVariantList m, QVariantList s);
	void currentScript(QString name);
	void showInputDialog(QString context, QString &res);
	void showDialog(QString context, QVariantList buttonList, int defaultValue, int timeout, int & res);
	void scripts(QVariantList names, QVariantList states);
	public slots:
	void onBoardTimeState_slot(bool state)
	{
		emit onBoardTimeState(state);
	}
	void currentScript_slot(QString name)
	{
		emit currentScript(name);
	}
	void scripts_slot(QVariantList n, QVariantList s)
	{
		emit scripts(n, s);
	}
};
typedef SignalCaller CallerInstance;