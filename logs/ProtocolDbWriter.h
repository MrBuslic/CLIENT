#ifndef PROTOCOLDBWRITER_H
#define PROTOCOLDBWRITER_H

#include <QThread>
#include "ProtocolDBController.hpp"
//Запись сообщений в БД протоколов
class Protocol_Db_Writer : public QThread
{
	Q_OBJECT
public:
	Protocol_Db_Writer() : protocol_connected(false){};
	void run();

private:
	std::shared_ptr<ProtocolDBController> protocol_ctrl;
	bool protocol_connected;

public slots:
	void add_message_db(std::vector<MsgFromProtocolDB> _msg);
};

#endif