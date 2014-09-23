#pragma once

#include "comapp1.h"
#include "comapp2.h"
#include "comapp3.h"
#include "bto_srv.h"
#include "common.h"
#include "kpa_mch2.h"

#include <loki/Singleton.h>
#include <boost/noncopyable.hpp>
#include <QAXBindable>
#include <QAxFactory>
#include <qdialog.h>
#include <qvariant.h>
#include <qdebug.h>
#include <Windows.h>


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

class ConfigBariyga : public QObject, public QAxBindable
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
     void timerEvent(QTimerEvent *event)
	 {
		static int i = 0;
		emit onBoardTimeStep(++i, QDateTime());
	 }

public:
	ConfigBariyga(QObject *parent = 0): QObject(parent)
	{

	}
	~ConfigBariyga() {};
public slots:
		int test(int a)
	{
		if(a==3) 
		{ return 0; }
		else     
		{  return 1;}
	}
	
	
	int operabilityTest()
	{
	return 0;
	}


	int sendKPI(const QVariantList data)
	{
		OutputDebugStringA("blabla\n");
		for (int i = 0; i < data.size(); ++i)
		{
			qDebug() << data[i].toUInt();
		}
		
		return 77;
	}

	//этого надо создать...
	int subscriberCreate(int addr, int mko)
	{
		
	
		comapp1Lib::MApplication tmp;
			if(tmp.PODKLYUCHIT_IMIT_AB(mko, addr)) //та-дам! теперь вы - Демиург!
			 {
				 return 0;
			 }
			else
			{
				return -1; //а может и нет...
			}
		

	}


	//этого надо убрать...
	int subscriberDelete(int addr, int mko) 
	{
		
			comapp1Lib::MApplication tmp;
			if(tmp.OTKLYUCHIT_IMIT_AB(mko, addr)) //с легким хлопком его не станет.
			 {
				 return 0;
			 }
			else
			{
				return -1; //хотя нет, он еще дергается...
			}
		
	
			//другие два варианта развития событий - вдруг пациент попался буйный и хитрый...

	}


	//шерше, как говорится, абонента. уверен у ребят есть способ, найти это несчастное существо
	int subscriberExists(int addr, int mko)
	{
	 return 0;
	}


	//с этой функцией стоит подождать, ибо олег должен внести параметр ВРЕМЕНИ в данные абонента
	int simulatedAbonentSetData(int mko, int addr, int saddr, int time, const QVariantList data)
	{ 
		return 0;
	}
	
	
	bool turnOnImca(){ return 0;}
	bool turnOffImca(){ return 0;}
	int currentBoardTime(QDateTime  &time)
	{ 
		time.setTime(QDateTime::currentDateTime().time());
		return 404;
	}
	int boardTimeState()
	{ return 1; }
	int readSubscriberData(int mko, int addr, int saddr, int wordnum, int &rw, QVariantList &data){ return 0;}
	int requestSimulatedSubscribersState(QVariantList &data){ return 0;}
	QString isScriptRunning(){ return 0;}
	int runScript(QString filename){ return 0;}
	int stopScript(){ return 0;}
	int stopSimulatedSubscriber(int addr){ return 0;}
	int setCallPars(const QVariantList pars){ return 0;}
	int getCallPars(QVariantList &pars){ return 0;}
	int copyReport(const QString filename){ return 0;}
	int getArray(int time, int way, int aid, QVariantList &array){ return 0;}
	
	int startSimulatedSubscriber(int addr) {return 0;}
signals:
	void onBoardTimeStep(int stepId, QDateTime time);
	void onBoardTimeState(bool state);
	void mkoExchange(QVariantList data);
private:
	QDialog dial;
};