#ifndef PROTOCOLDBWRITER_H
#define PROTOCOLDBWRITER_H

#include <QThread>

#include "ProtocolDBController.hpp"
//Запись сообщений в БД протоколов
class Protocol_Db_Writer : public QThread
{
	Q_OBJECT
public:
	Protocol_Db_Writer() : protocol_connected(false), log_timer(NULL){};
	void run();
	~Protocol_Db_Writer()
	{
		if (log_timer)
			delete log_timer;
	}
private:
	bool protocol_connected;
	QTimer* log_timer;

#if _MSC_VER > 1800
	std::shared_ptr<ProtocolDBController> protocol_ctrl;
	std::vector<MsgFromProtocolDB> msgs;
	QMutex msgs_mutex;
public slots:
	void add_message_db(std::vector<MsgFromProtocolDB>& _msg);
	void timer_timeout();

#endif
};
#endif