#ifndef IBEP_CLASS_H
#define IBEP_CLASS_H

#include <qobject.h>

#include "NewIbepController.h"
#include "Old_ibep_controller.h"

#include "NewUIController.h"
#include "Old_UIController.h"


struct IbepInfo
{
	float U;
	float I;
	float P;
};

class IBEPClass : public QObject
{
	Q_OBJECT
public:
	IBEPClass(QObject* parent = 0);
	enum CTRL_TYPE {OLD = 0, NEW = 1};
	bool isConnected();
	bool connectToIbep();
	bool disconnectFromIbep();
	bool setU(float Unew);
	bool setTwoBS(bool On, bool with_protection);
	bool setCommBS(bool On, bool with_protection);
	bool setNoCommBS(bool On, bool with_protection);
	void getIbepData(IbepInfo& P);
	bool setController(const ClientOptions* client_options, CTRL_TYPE type);
	void setTM(bool tm);
	char getBSStates();
	void setResist(double Rplus, double Rmin);
	void getCurrentData(float& U, float& I, float& P);
	/*void SetNPKIzolhArmed(bool flag)
	{
		npk_izol_armed = flag;
	}
	bool GetNPKMoschArmed()
	{
		return npk_mosch_armed;
	}
	bool GetNPKIzolhArmed()
	{
		return npk_izol_armed;
	}
	void SetMinresistance(double mr)		
	{
		min_resistance = mr;
	}*/
	void getResist(double& Rplus, double& Rmin);
	void setCtrlIUtech(bool flag)
	{
		i_utech = flag;
	}
	bool getCtrlIUtech()
	{
		return i_utech;
	}
	void SetNPKMoschArmed(bool flag)
	{
		npk_mosch_armed = flag;
	}
	bool GetNPKMoschArmed()
	{
		return npk_mosch_armed;
	}
	void SetMaxPower(double mp)		
	{
		max_power = mp;
	}
	CTRL_TYPE currentContoller()
	{
		return curCtrlType;
	}
	void checkLimits()
	{
		float U = 0.0, I = 0.0, P = 0.0;
		ui_con->getCurrentData(U, I, P);
		if (npk_mosch_armed)
		{
			if (P > max_power )
			{
				emit overPowerError();
				npk_mosch_armed = false;
			}
		}
		/*if (npk_izol_armed)
		{
			if ( (Rmin < min_resistance) || (info.Rplus < min_resistance))
			{
				emit izolError();
				npk_izol_armed = false;
			}
		}*/
	}
	static QString strByParams(double U, double I, double P,  quint64 Rmin, quint64 Rplus);
private:
	QMutex mtx;
	bool i_utech;
	bool npk_izol_armed;
	bool npk_mosch_armed;
	double max_power;
	double min_resistance;
	double Rplus;
	double Rmin;
	IBEPController* ibep_con;
	UIController* ui_con;
	CTRL_TYPE curCtrlType;
	bool setBS(bool on, unsigned char num, unsigned char mask, bool with_protection);
	void waitStableU();
	void showContactorsState(unsigned char state_byte);
public slots:
	void catchCriticalError(const QString& err);
signals:
	void toLog(QString str);
	void overPowerError();
	void izolError();
	void connectionLost();
};


#endif//IBEP_CONTROLLER_H