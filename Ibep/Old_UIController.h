#ifndef OLD_UICONTROLLER_H
#define OLD_UICONTROLLER_H


#include "UIController.hpp"
#include "../client_options.h"
#include <qregexp.h>
#include <qtcpsocket.h>

class OldUIController  : public UIController
{
	Q_OBJECT
public:
	OldUIController(const ClientOptions* client_options, QObject* parent = 0)
		: UIController(client_options, parent), cl_op(client_options),
		rx(">([+,-]?\\d{2,5}\\.\\d\\d)"), cur_U(0), cur_I(0)
	{
		setSocket(new QTcpSocket);
		setHost(cl_op->get(ClientOptions::UI_IP).toString(), 
				cl_op->get(ClientOptions::UI_PORT).toUInt());//"192.168.0.18", 10001);
		//setHost("127.0.0.1", 10002);
	}
	void getCurrentData(float& U, float& I, float& P);
protected:
	quint8 getCRC(const QByteArray& ba);
	void controlI(const QByteArray& ba);
	void controlU(const QByteArray& ba, bool need_show_err);
	QByteArray request(quint8 adr, bool& ok);//adr: 0- напряжение, 1 - ток
	bool addCRC(QByteArray& ba);
private:
	QRegExp rx;
	float getValFromString(QByteArray ba);
private: //Данные
	const ClientOptions* cl_op;
	float cur_I;//текущее значение тока
	float cur_U;//текущее значение напряжения
};



#endif//UICONTROLLER_H