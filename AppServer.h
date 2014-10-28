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


//kpa_mch2Lib::MApplication ktmp1;

class AppServer;

///Опредение глобального объекта связи с сервером
typedef Loki::SingletonHolder<AppServer, Loki::CreateUsingNew, Loki::NoDestroy> TheServer;

/**
 * \brief Класс доступа к функциям сервера
 *
 *	Интерфейс взаимодействия с сервером. Существует в системе в единственном числе.
 *	Используется для:
 *  - вызова операторов и директив сервера
 *  - получения сообщений об обменах по МКО
 */
class AppServer : public comapp1Lib::MApplication, public boost::noncopyable
{
	friend struct Loki::CreateUsingNew<AppServer>;
	AppServer(){};
	~AppServer(){};
};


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
	~ClientKika() {};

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
	int sendKPI(const QVariantList data);
	int subscriberCreate(int addr, int mko);
	int subscriberDelete(int addr, int mko);
	int subscriberExists(int addr, int mko);
	int simulatedAbonentSetData(int mko, int addr, int saddr, int time, const QVariantList data);
	bool turnOnImca();
	bool turnOffImca();
	int currentBoardTime(int &stepId, QDateTime  &time);
	int boardTimeState();
	int readSubscriberData(int mko, int addr, int saddr, int wordnum, int &rw, QVariantList &data);
	int requestSimulatedSubscribersState(QVariantList &data_a, QVariantList &data_s);
	QString isScriptRunning();
	int runScript(QString filename);
	int stopScript();
	int startSimulatedSubscriber(int addr);
	int stopSimulatedSubscriber(int addr);
	int setCallPars(const QVariantList pars);
	int getCallPars(QVariantList &pars);
	int copyReport(const QString filename, QDateTime time_start, QDateTime time_stop, QVariantList include_filt, QVariantList exclude_filt, int isJournal);
	int getArray(int time, int way, int aid, QVariantList &array);
	void script_finished();

	void onBoardTimeStep_slot(int stepId, QDateTime time);
	void onBoardTimeState_slot(int state);
	void mkoExchange_slot(QVariantList data);
signals:
	void onBoardTimeStep(int stepId, QDateTime time);
	void onBoardTimeState(bool state);
	void mkoExchange(QVariantList data);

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

