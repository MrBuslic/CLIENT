#include "IbepClass.h"
#include <qdatetime.h>

#include <Windows.h>

IBEPClass::IBEPClass(QObject* parent) 
	:	QObject(parent), curCtrlType(NEW), ui_con(0), ibep_con(0), Rplus(0), Rmin(0)
		
{
}

bool IBEPClass::isConnected()
{
	return (ibep_con->isConnected() && ui_con->isConnected());
}

bool IBEPClass::connectToIbep()
{
	if(ibep_con->isConnected() && ui_con->isConnected())
	{
		emit toLog("Соединение уже установлено, повторное соединение не требуется.");
		getBSStates();
		return true;
	}
	
	bool ibep_res = true, ui_res = true;

	if(!ibep_con->isConnected())
	{
		QTime time;
		ibep_con->start();
		time.start();
		while(time.elapsed() < 10000 && !ibep_con->isConnected())
		{
			Sleep(50);
			QCoreApplication::processEvents();
		}

		ibep_res = ibep_con->isConnected();
	}
	if(ibep_res)
	{
		QString fname = QString("%1/logs/%2_%3.txt")
			.arg(QCoreApplication::applicationDirPath())
			.arg("ibep_log")
			.arg(QDateTime::currentDateTime().toString("hh.mm.ss.dd.MM.yyyy"));

		ibep_con->startLog(fname);
	}
	if(!ibep_res)
	{
		toLog(QString("Соединение c ИБЭП %1").arg(IBEPController::getrStrByRes(ibep_res)));
		return false;
	}

	if(curCtrlType == NEW)
		ibep_res &= static_cast<NewIBEPController*>(ibep_con)->passVerify();

	ibep_con->startTM();//запуск опроса ТМ

	if(!ui_con->isConnected())
	{
		QTime time;
		ui_con->start();
		time.start();
		while(time.elapsed() < 10000 && !ui_con->isConnected())
		{
			Sleep(50);
			QCoreApplication::processEvents();
		}
		ui_res = ui_con->isConnected();
	}
	
	bool total_res =  ibep_res && ui_res;
	if(!total_res)
	{
		toLog(QString("Соединение c ИБЭП %1").arg(IBEPController::getrStrByRes(ibep_res)));
		toLog(QString("Соединение c Вольтметр/Амперметр %1").arg(IBEPController::getrStrByRes(ui_res)));
	}
	else
		toLog(QString("Подключение к ИБЭП %1").arg(IBEPController::getrStrByRes(ibep_res)));

	getBSStates();

	return total_res;
}

bool IBEPClass::disconnectFromIbep()
{
	if(!ibep_con->isConnected() && !ui_con->isConnected())
		return true;

	float U = 0, I = 0, P = 0;
	ui_con->getCurrentData(U, I, P);
	ibep_con->stopTM();
	//сохраняем напряжение перед выключением
	ibep_con->setUWithWrite((U > ui_con->getUKorr()) ? U + ui_con->getUKorr() : U);

	bool ibep_res = ibep_con->stopThread();
	ibep_res &= !ibep_con->isConnected();
	ibep_con->stopLog();

	bool ui_res = ui_con->stopThread();
	ui_res &= !ui_con->isConnected();

	bool total_res =  ibep_res && ui_res;
	toLog(QString("Разрыв соединения %1").arg(IBEPController::getrStrByRes(total_res)));
	return total_res;
}

bool IBEPClass::setU(float Unew)
{
	if(!ibep_con->isConnected())
	{
		toLog("Нет подключения к ИБЭП: выполение оператора невозможно.");
		return false;
	}

	ibep_con->stopTM();
	bool res =  ibep_con->setU(Unew);
	ibep_con->startTM();
	return res;
}

char IBEPClass::getBSStates()
{
	ibep_con->stopTM();
	unsigned char state_byte = 0;
	char res = ibep_con->allContactorStates(state_byte) ? char(state_byte) : -1;
	showContactorsState(state_byte);
	ibep_con->startTM();
	return res;
}

bool IBEPClass::setBS(bool on, unsigned char num, unsigned char mask, bool with_protection)
{
	ui_con->setMonitorFlag(false);

	bool res = false;
	unsigned char state_byte = 0;
	QTime wait_time;
	
	
	if(curCtrlType == OLD)
		static_cast<OldIBEPController*>(ibep_con)->setSilence();

	if(ibep_con->allContactorStates(state_byte))
	{
		if(on)
		{
			if(state_byte & mask)
			{
				showContactorsState(state_byte);
				return true;
			}
			if(curCtrlType == OLD)
				static_cast<OldIBEPController*>(ibep_con)->setSilence();

			bool tmp_res = true;
			wait_time.start();
			if(with_protection && (curCtrlType == NEW))
			{
				tmp_res = ibep_con->contactorON(num, with_protection); 
				waitStableU();//ожидание стабилизации напряжения
			}
			else
				tmp_res = ibep_con->contactorON(num, with_protection); 

			if(!tmp_res)
			{
				ui_con->setMonitorFlag(true);
				showContactorsState(state_byte);
				return false;
			}
		}
		else
		{
			if(!(state_byte & mask))
			{
				ui_con->setMonitorFlag(true);
				showContactorsState(state_byte);
				return true;
			}
			if(curCtrlType == OLD)
				static_cast<OldIBEPController*>(ibep_con)->setSilence();

			bool tmp_res = true;
			wait_time.start();
			if(with_protection && (curCtrlType == NEW))
			{
				tmp_res = ibep_con->contactorOFF(num, with_protection); 
				waitStableU();//ожидание стабилизации напряжения*/
			}
			else
				tmp_res = ibep_con->contactorOFF(num, with_protection); 

			if(!tmp_res)
			{
				ui_con->setMonitorFlag(true);
				showContactorsState(state_byte);
				return false;
			}
		}

		while(wait_time.elapsed() < 30000)//30 сек ждем выставления состояния
		{
			if(curCtrlType == OLD)
				static_cast<OldIBEPController*>(ibep_con)->setSilence();

			if(!ibep_con->allContactorStates(state_byte))
			{
				res = false;
				break;
			}
			res = on ? (state_byte & mask) : !(state_byte & mask);

			if(res)
				break;

			Sleep(1000);
		}

		QString bus_name = ( ((num == 1) && (curCtrlType == OLD)) || 
							 ((num == 2) && (curCtrlType == NEW)) ) 
							 ? "коммутируемой" : "некоммутируемой";

		toLog(QString("%1 %2 сети %3")
			.arg(on ? "Включение" : "Отключение")
			.arg(bus_name)
			.arg(IBEPController::getrStrByRes(res)));
		
		if((num == 1) && (curCtrlType == NEW))
			waitStableU();
		ui_con->setMonitorFlag(true);
	}
	else
	{
		ui_con->setMonitorFlag(true);
		res = false;
	}
	showContactorsState(state_byte);
	
	return res;
}

bool IBEPClass::setCommBS(bool on, bool with_protection)
{
	if(!ibep_con->isConnected())
	{
		toLog("Нет подключения к ИБЭП: выполение оператора невозможно.");
		return false;
	}

	ibep_con->stopTM();
	int num = (curCtrlType == OLD) ? 1 : 2;
	bool res = setBS(on, num, num, with_protection);
	ibep_con->startTM();
	return res;
}

bool IBEPClass::setNoCommBS(bool on, bool with_protection)
{
	if(!ibep_con->isConnected())
	{
		toLog("Нет подключения к ИБЭП: выполение оператора невозможно.");
		return false;
	}
	ibep_con->stopTM();
	int num = (curCtrlType == OLD) ? 2 : 1;
	bool res = setBS(on, num, num, with_protection);
	ibep_con->startTM();
	return res;
}

bool IBEPClass::setTwoBS(bool on, bool with_protection)
{
	if(!ibep_con->isConnected())
	{
		toLog("Нет подключения к ИБЭП: выполение оператора невозможно.");
		return false;
	}
	ibep_con->stopTM();
	int num = 3;
	bool res = setBS(on, num, num, with_protection);
	ibep_con->startTM();
	return res;
}

void IBEPClass::getIbepData(IbepInfo& ibep_inf)
{
	float U = 0, I = 0, P = 0;

	ui_con->getCurrentData(U, I, P);

	ibep_inf.U = U;
	ibep_inf.I = I;
	ibep_inf.P = P;
}


void IBEPClass::catchCriticalError(const QString& err)
{
	/*setCommBS(false);
	setNoCommBS(false);
	*/
	toLog(err);
}

bool IBEPClass::setController(const ClientOptions* client_options, CTRL_TYPE type)
{
	if(ui_con && ibep_con && (type == curCtrlType))
	{
		emit toLog("Требуемый интерфейс уже установлен.");
		return true;
	}
	if(ui_con && ui_con->isConnected())
	{
		emit toLog("Ошибка: переключение интерфейса невозможно пока сеанс с ИБЭП не завершен.");
		return false;
	}
	if(ui_con)
		delete ui_con;

	ui_con = (type == OLD) ? static_cast<UIController*>(new OldUIController(client_options))
						   : static_cast<UIController*>(new NewUIController(client_options));
	if(ibep_con)
		delete ibep_con;
	ibep_con = (type == OLD) ? static_cast<IBEPController*>(new OldIBEPController(client_options)) 
							 : static_cast<IBEPController*>(new NewIBEPController(client_options));

	curCtrlType = type;

	connect(ibep_con, SIGNAL(avar(QString)),		this, SLOT(catchCriticalError(QString)));
	connect(ibep_con, SIGNAL(toJournal(QString)),	this, SIGNAL(toLog(QString)));
	connect(ibep_con, SIGNAL(connectionLost()),		this, SIGNAL(connectionLost()));
	connect(ui_con, SIGNAL(avar(QString)),			this, SLOT(catchCriticalError(QString)));
	connect(ui_con, SIGNAL(toJournal(QString)),		this, SIGNAL(toLog(QString)));
	connect(ui_con, SIGNAL(connectionLost()),		this, SIGNAL(connectionLost()));
	
	return true;
}

void IBEPClass::setTM(bool tm)
{
	ibep_con->setTM(tm);
}

void IBEPClass::waitStableU()
{
	QTime time;
	time.start();
	bool stable_U = false;
	Sleep(3000);
	while((time.elapsed() < 30000) && !stable_U)
	{
		Sleep(10);
		QCoreApplication::processEvents();
		IbepInfo ibep_inf;
		getIbepData(ibep_inf);
		stable_U = (ibep_inf.U >= 22) && (ibep_inf.U < 32);
	}
}

void IBEPClass::getCurrentData(float& U, float& I, float& P)
{
	ui_con->getCurrentData(U, I, P);
}

void IBEPClass::setResist(double Rplus, double Rmin)
{
	QMutexLocker lock(&mtx);
	this->Rplus = Rplus;
	this->Rmin = Rmin;
}

void IBEPClass::getResist(double& Rplus, double& Rmin)
{
	QMutexLocker lock(&mtx);
	Rplus = this->Rplus;
	Rmin = this->Rmin;
}

void IBEPClass::showContactorsState(unsigned char state_byte)
{
	unsigned char tmp_mask = 0x01;
	QString tmp_str = "";
	for(int i  = 0; i < 8; ++i, tmp_mask <<= 1)
	{
		if(state_byte & tmp_mask)
		{
			tmp_str += QString("№%1 ").arg(i + 1);
			if(i == 1)
				tmp_str += "(Коммутируемая БС) ";

			if(i == 0)
				tmp_str += "(Некоммутируемая БС) ";
		}
	}
	if(state_byte)
		toLog(QString("Опрос состояний контакторов.\nВключены контакторы: %1").arg(tmp_str));
	else
		toLog("Все контакторы выключены");
}

QString IBEPClass::strByParams(double U, double I, double P, quint64 Rmin, quint64 Rplus)
{
	QString ibep_state = "";
	QString err_color = "<font color=\"red\">";
	QString normal_color = "<font color=\"green\">";
	QString td_str = "<td width='15%' align='right'>";

	ibep_state += "<table width='100%'>";
	ibep_state += QString("<tr><td width='85%'>Напряжение </td>%3%1%2В</td></tr></font>")
									.arg(((U <= 25) || (U > 30)) ? err_color : normal_color)
									.arg(U, 0, 'g', 5)
									.arg(td_str);

	ibep_state += QString("<tr><td width='85%'>Ток потребления </td>%3%1%2А</td></tr></font>")
									.arg(((I <= 0) || (I > 100)) ? err_color : normal_color)
									.arg(I, 0, 'g', 5)
									.arg(td_str);

	ibep_state += QString("<tr><td width='85%'>Мощность </td>%3%1%2Вт</td></tr></font>")
									.arg((P <= 0) ? err_color : normal_color)
									.arg(P, 0, 'g', 5)
									.arg(td_str);

	QString rplus_str = (Rplus > 1e6) ? "более 1 МОм" : QString("%1КОм").arg(Rplus/1000);
	QString rmin_str = (Rmin > 1e6) ? "более 1 МОм" : QString("%1КОм").arg(Rmin/1000);

	ibep_state += QString("<tr><td width='85%'>Сопр. шины питания R+</td>" \
						  "%3%1%2</td></tr></font>")
							.arg((Rplus < 0) ? err_color : normal_color, 5)
							.arg(rplus_str)
							.arg(td_str);

	ibep_state += QString("<tr><td width='85%'>Сопр. шины питания R-</td>" \
						  "%3%1%2</td></tr></font>")
							.arg((Rmin < 0) ? err_color : normal_color, 5)
							.arg(rmin_str)
							.arg(td_str);

	ibep_state += "</table>";

	return ibep_state;
}