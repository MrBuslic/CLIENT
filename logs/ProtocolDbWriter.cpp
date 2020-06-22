#include "ProtocolDbWriter.h"

void Protocol_Db_Writer::run()
{
#if _MSC_VER > 1800
	protocol_ctrl = std::shared_ptr<ProtocolDBController>(new MongoProtocolDBController_v3());
	protocol_connected = protocol_ctrl->tryConnect("", "127.0.0.1:27018", false);
#else
	protocol_connected = false;
#endif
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
	std::copy(_msg.begin(), _msg.end(), std::back_inserter(msgs));
}

void Protocol_Db_Writer::timer_timeout()
{
	std::vector<MsgFromProtocolDB> tmp_msgs;
	{
		QMutexLocker lock(&msgs_mutex);
		if (msgs.empty())
			return;
		tmp_msgs.swap(msgs);
	}
	log_timer->stop();
	if (protocol_connected && protocol_ctrl->isConnected())
		protocol_ctrl->insertProtocolDataArr(tmp_msgs);
	log_timer->start();
}