#pragma once

#include "comapp1.h"
#include "comapp2.h"
#include "comapp3.h"
#include "kpa_mch2.h"
#include "bto_srv.h"
#include "common.h"
#include "qdatetime.h"
#include "qmutex.h"

#include <loki/Singleton.h>
#include <boost/noncopyable.hpp>
#include <QAXBindable>
#include <QAxFactory>
#include <qdialog.h>
#include <qvariant.h>
#include <qdebug.h>
#include <Windows.h>


class SignalCaller : public QObject, public boost::noncopyable
{
	Q_OBJECT
public:
	SignalCaller() {connections++;}
signals:
	void onBoardTimeStep(int stepId, QDateTime time);
	void onBoardTimeState(bool state);
	void mkoExchange(QVariantList data);
	void simulatedSubscribersState(QVariantList a, QVariantList m, QVariantList s);
	void currentScript(QString name);
	void showInputDialog(QString context, QString &res);
	void showDialog(QString context, QVariantList buttonList, int defaultValue, int timeout, int & res);
public:
	static int connections;
public slots:
	void onBoardTimeStep_slot(int stepId, QDateTime time)
	{
		emit onBoardTimeStep(stepId, time);
	}
	void onBoardTimeState_slot(bool state)
	{
		emit onBoardTimeState(state);
	}
	void mkoExchange_slot(QVariantList data)
	{
		emit mkoExchange(data);
	}
	void simulatedSubscribersState_slot(QVariantList a, QVariantList m, QVariantList s)
	{
		emit simulatedSubscribersState(a, m, s);
	}
	void currentScript_slot(QString name)
	{
		emit currentScript(name);
	}
	void showInputDialog_slot(QString context, QString &res)
	{
		emit showInputDialog(context, res);
	}
	void showDialog_slot(QString context, QVariantList buttonList, int defaultValue, int timeout, int & res)
	{
		emit showDialog(context, buttonList, defaultValue, timeout, res);
	}

};

typedef Loki::SingletonHolder<SignalCaller, Loki::CreateUsingNew,Loki::NoDestroy> CallerInstance;

class ClientKika : public QObject, public QAxBindable
{
	Q_OBJECT

	Q_CLASSINFO("ClassID",     "{A7FB1877-5E5B-4FB7-895A-859830619E4B}")
		///Опеределение глобального идентификатора интерфейса
    Q_CLASSINFO("InterfaceID", "{A02940CE-6091-4426-847C-78EB67BD467E}")
	///Опеределение глобального идентификатора интерфейса асинхронного взаимодействия
	Q_CLASSINFO("EventsID",    "{1E0BB76D-C2F2-45A4-A9A8-2BF44D40E9F4}")

	///Указание о необходимости регистрации объекта
    Q_CLASSINFO("RegisterObject", "yes")
protected:


public:
	ClientKika(QObject *parent = 0);
	~ClientKika();
	void formSubscribersList(QVariantList ab_list, QVariantList& a_list, QVariantList& m_list, QVariantList& s_list);
public slots:
	//ТЕСТ
		int test(int a)
	{
		if(a==3) 
		{ return 0; }
		else     
		{  return 1;}
	}
	int operabilityTest();
	int sendKPI(const QVariantList data, int way);
	int subscriberCreate(int addr, int mko);
	int subscriberDelete(int addr, int mko);
	int subscriberExists(int addr, int mko);
	int simulatedAbonentSetData(int mko, int addr, int saddr, int time, const QVariantList data);
	bool turnOnImca();
	bool turnOffImca();
	int currentBoardTime(int &stepId, QDateTime  &time);
	int boardTimeState();
	int readSubscriberData(int mko, int addr, int saddr, int wordnum, int &rw, QVariantList &data);
	int requestSimulatedSubscribersState(QVariantList &data_a, QVariantList &data_m, QVariantList &data_s);
	QString isScriptRunning();
	int runScript(QString filename);
	int stopScript();
	int startSimulatedSubscriber(int addr);
	int stopSimulatedSubscriber(int addr);
	int copyReport(const QString filename, QDateTime time_start, QDateTime time_stop, QVariantList include_filt, QVariantList exclude_filt, int isJournal);
	int getArray(int time, int way, int aid, QVariantList &array);
	void script_finished();

	void onBoardTimeStep_slot(int stepId, QDateTime time);
	void onBoardTimeState_slot(int state);
	void AbImitatorsListUpdate(QVariantList ab_list);
	void showInputDialogSlot(QString context, QVariant* res);
	void showDialogSlot(QString context, QVariantList buttonList, int defaultValue, int timeout, int * res);
	void mkoExchange_slot(QVariantList _data);
	
	int setAttenuationLimit(QString direction, double top, double bottom);
	int setAttenuationSupression(QString direction, int supression);
	int switchAntenna(QString direction, QString port);
	QVariant checkAttenuationPower();
	

signals:
	void onBoardTimeStep(int stepId, QDateTime time);
	void onBoardTimeState(bool state);
	void mkoExchange(QVariantList data);
	void simulatedSubscribersState(QVariantList a, QVariantList m, QVariantList s);
	void currentScript(QString name);
	void showInputDialog(QString context, QString &res);
	void showDialog(QString context, QVariantList buttonList, int defaultValue, int timeout, int & res);
	void getCode732(int code);
private:
	QMutex mutex;
	static QDateTime cur_utc;
	static int bv_ind;
	static int all_connections;
	static int current_connections;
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

