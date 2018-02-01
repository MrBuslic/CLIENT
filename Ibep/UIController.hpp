#ifndef UICONTROLLER_H
#define UICONTROLLER_H

#include "../logs/logs_model.h"
#include "MyTcpController.hpp"
#include <qmutex.h>
#include <qcoreapplication.h>
#include <qsettings.h>
#include <qdatetime.h>
#include <QCoreApplication>
#include "../client_options.h"

class UIController  : public MyTcpController
{
	Q_OBJECT
public:
	UIController(const ClientOptions* _op, QObject* parent = 0) 
		: MyTcpController(parent), working(false), need_request(true), op(_op)
	{
		readSettings();
	}
	virtual ~UIController()
	{
		stopThread();
	}
	virtual void run()
	{
		working = true;
		setSocket(new QTcpSocket);
		if(!connectToDevice())
			return;

		while(working)
		{
			try
			{

				/*if(need_request)
				{*/
					bool ok = true;
					QByteArray ba = request(1, ok);
					if(ok)
						controlU(ba, need_request);

					ba = request(2, ok);
					if(ok)
						controlI(ba);
			/*	}
				else
					magicSleep();*/

				QCoreApplication::processEvents();
			}
			catch (std::exception& err)
			{
				LOGSMODEL::Instance().addLog(QString("Возникла ошибка UI потока ИБЭП: %1").arg(err.what()));
			}
			catch (...)
			{
				LOGSMODEL::Instance().addLog("Возникла неизвестная ошибка UI потока ИБЭП");
			}
		}
		disconnectFromDevice();
	};
	void setMonitorFlag(bool flag)
	{
		need_request = flag;
	}
	bool stopThread()
	{
		need_request = false;
		working = false;
		return wait(5000);
	}
	float getUKorr()
	{
		return float(korr) / 100.0;
	}
	virtual void getCurrentData(float& U, float& I, float& P) = 0;
	QMutex mtx;
protected:
	virtual void controlI(const QByteArray& ba) = 0;
	virtual void controlU(const QByteArray& ba, bool need_show_err) = 0;
	virtual QByteArray request(quint8 adr, bool& ok) = 0;//adr: 0- напряжение, 1 - ток
	virtual bool addCRC(QByteArray& ba) = 0;
	virtual void readSettings()
	{
		korr = op->get(ClientOptions::IBEP_U_KORR).toFloat();
		Umin = op->get(ClientOptions::IBEP_U_MIN).toFloat();
		Umax = op->get(ClientOptions::IBEP_U_MAX).toFloat();
		Idelta = op->get(ClientOptions::IBEP_I_DELTA).toFloat();
	}
	float getIDelta()
	{
		return Idelta;
	}
	float getUmax()
	{
		return Umax;
	}
	float getUmin()
	{
		return Umin;
	}
private:
	const ClientOptions* op;
	bool need_request;
	bool working;
	float korr;//величина коррекции напряжения
	float Idelta;//погрешность тока
	float Umin;//минимально допустимая граница напряжения
	float Umax;//максимально допустимая граница напряжения
signals:
	void avar(const QString& err);
};

#endif//UICONTROLLER_H