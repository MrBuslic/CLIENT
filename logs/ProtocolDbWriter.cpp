#include "ProtocolDbWriter.h"

void Protocol_Db_Writer::run()
{
	protocol_ctrl = std::shared_ptr<ProtocolDBController>(new MongoProtocolDBController());
	protocol_connected = protocol_ctrl->tryConnect("", "127.0.0.1:27018", false);
	log_timer = new QTimer;
	log_timer->setInterval(500);
	connect(log_timer, &QTimer::timeout, this, &Protocol_Db_Writer::timer_timeout, Qt::DirectConnection);
	log_timer->start();
	exec();
}

void Protocol_Db_Writer::add_message_db(std::vector<MsgFromProtocolDB>& _msg)
{
	QMutexLocker lock(&msgs_mutex);
	if (_msg.empty())
		return;
	if (protocol_connected && protocol_ctrl->isConnected())
		protocol_ctrl->insertProtocolDataArr(_msg);
}

void Protocol_Db_Writer::timer_timeout()
{
	QMutexLocker lock(&msgs_mutex);
	if (msgs.empty())
		return;
	log_timer->stop();
	std::vector<MsgFromProtocolDB> tmp_msgs;
	tmp_msgs.swap(msgs);
	if (protocol_connected && protocol_ctrl->isConnected())
		protocol_ctrl->insertProtocolDataArr(tmp_msgs);
	log_timer->start();
}