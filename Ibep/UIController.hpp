#ifndef UICONTROLLER_H
#define UICONTROLLER_H

#include "../logs/logs_model.h"
#include "MyTcpController.hpp"
#include <qmutex.h>
#include <qcoreapplication.h>
#include <qsettings.h>
#include <qdatetime.h>
#include <QCoreApplication>

class UIController  : public MyTcpController
{
	Q_OBJECT
public:
	UIController(QObject* parent = 0) : MyTcpController(parent), working(false), need_request(true)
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
	virtual void getCurrentData(float& U, float& I, float& P) = 0;
	QMutex mtx;
protected:
	virtual void controlI(const QByteArray& ba) = 0;
	virtual void controlU(const QByteArray& ba, bool need_show_err) = 0;
	virtual QByteArray request(quint8 adr, bool& ok) = 0;//adr: 0- напряжение, 1 - ток
	virtual bool addCRC(QByteArray& ba) = 0;
	virtual void readSettings()
	{
		QSettings settings(QCoreApplication::applicationDirPath() + "/" + "ibep_korr.ini", QSettings::IniFormat);
		const QString u_korr_key = "Ukorr", u_min_key = "Umin", u_max_key = "Umax", i_delta_key = "Idelta";
		if(!settings.contains(u_korr_key))
			settings.setValue(u_korr_key, 40);//знач по умолчанию

		korr = settings.value(u_korr_key).toUInt();

		if(!settings.contains(u_min_key))
			settings.setValue(u_min_key, 21.15);//знач по умолчанию

		Umin = settings.value(u_min_key).toFloat();

		if(!settings.contains(u_max_key))
			settings.setValue(u_max_key, 32.00);//знач по умолчанию
		
		Umax = settings.value(u_max_key).toFloat();

		if(!settings.contains(i_delta_key))
			settings.setValue(i_delta_key, 0.02);//знач по умолчанию
		
		Idelta = settings.value(i_delta_key).toFloat();
	
		settings.sync();
	}
	float getUKorr()
	{
		return float(korr)/100.0;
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