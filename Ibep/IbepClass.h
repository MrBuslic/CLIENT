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

class ResistClass : public QObject
{
	Q_OBJECT
public:
	static const QString no_inf_str;
	ResistClass(QObject* parent = 0) : QObject(parent),
		Rp(0), Rm(0), err_count_Rp(0), err_count_Rm(0), et(100000)
	{}
	void setData(const double& Rplus, const double& Rmin, const double& et)
	{
		Rp = Rplus;
		Rm = Rmin;
		this->et = et;
		if (et < 0.1)
			return emit resistChanged(no_inf_str);

		(Rplus > et) ? err_count_Rp = 0 : ++err_count_Rp;
		(Rmin > et) ? err_count_Rm = 0 : ++err_count_Rm;

		emit resistChanged(strByParams(Rplus, Rmin, et));

		if (err_count_Rp >= 3)
			return emit errorRp(Rplus, et);

		if (err_count_Rm >= 3)
			return emit errorRm(Rmin, et);
	}
	double getRmin() const
	{
		return Rm;
	}
	double getRplus() const
	{
		return Rp;
	}
	double getCurEtalon() const
	{
		return et;
	}
	static QString strByParams(const double& Rplus, const double& Rmin, const double& et)
	{
		QString td_str = "<td width='15%' align='right'>";
		QString str = "<table width='100%'>";
		QString err_color = "<font color=\"red\">";
		QString normal_color = "<font color=\"green\">";

		QString rplus_str = /*(Rplus > 1e6) ? "более 1 МОм" : */QString("%1КОм").arg(Rplus / 1000, 4);
		QString rmin_str = /*(Rmin > 1e6) ? "более 1 МОм" : */QString("%1КОм").arg(Rmin / 1000, 4);

		str += QString("<tr><td width='85%'>Сопр. шины питания R+" \
			"%3%1%2</font>")
			.arg((Rplus < et) ? err_color : normal_color, 5)
			.arg(rplus_str)
			.arg(td_str);

		str += QString("<tr><td width='85%'>Сопр. шины питания R-</td>" \
			"%3%1%2</td></tr></font>")
			.arg((Rmin < et) ? err_color : normal_color, 5)
			.arg(rmin_str)
			.arg(td_str);

		str += "</table>";

		return str;
	}
private:
	int err_count_Rp, err_count_Rm;
	double Rp, Rm, et;
signals:
	void resistChanged(QString str);
	void errorRp(double Rp, double et);
	void errorRm(double Rm, double et);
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
	static QString strByParams(double U, double I, double P);
private:
	QMutex mtx;
	bool i_utech;
	bool npk_izol_armed;
	bool npk_mosch_armed;
	double max_power;
	double min_resistance;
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