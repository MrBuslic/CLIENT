#ifndef OLD_IBEP_CONTROLLER_H
#define OLD_IBEP_CONTROLLER_H

#include "IbepController.hpp"
#include "../client_options.h"

class OldIBEPController  : public IBEPController
{
	Q_OBJECT
public:
	OldIBEPController(const ClientOptions* client_options, QObject* parent = 0) : IBEPController(parent), cl_op(client_options)
	{
		setHost(cl_op->get(ClientOptions::IBEP_IP).toString(), 
				cl_op->get(ClientOptions::IBEP_PORT).toUInt());

		setClearReceiveData(true);
	}
	bool readTM();
	bool contactorON(const unsigned char num, bool /*with_protection*/);//num 1 - коммутир, 2 - некоммутир, 7 - обе
	bool contactorOFF(const unsigned char num, bool /*with_protection*/);//num 1 - коммутир, 2 - некоммутир, 7 - обе
	bool allContactorStates(unsigned char& states_byte);//0-5 бит = 1-6 номер контактора
	bool setU(float new_U);
	bool setUWithWrite(float new_U);
	bool setSilence();
private:
	const ClientOptions* cl_op;
};



#endif//OLD_IBEP_CONTROLLER_H