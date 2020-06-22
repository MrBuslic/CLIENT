#include "McaTmDbWriter.h"
#include <qsettings.h>
#if _MSC_VER > 1800
void MCA_TM_Db_Writer::run()
{
	QSettings ipSettings("Cometa", "—œŒ ¿» ");
	QString ip_str = ipSettings.value("MCA_bd", "localhost").toString();

	mca_ctrl = std::make_unique<MongoTMDBController_v3>("tm_mca_bd", "“Ã Ã÷¿");
	mca_tm_connected = mca_ctrl->tryConnect("", ip_str, false);
	log_timer = new QTimer;
	log_timer->setInterval(500);
	connect(log_timer, &QTimer::timeout, this, &MCA_TM_Db_Writer::timer_timeout, Qt::DirectConnection);
	log_timer->start();
	exec();
}

void MCA_TM_Db_Writer::add_message_list_db(std::vector<MsgFromTMDB>& msg_list)
{
	QMutexLocker lock(&msgs_mutex);
	if (msg_list.empty())
		return;
	std::copy(msg_list.begin(), msg_list.end(), std::back_inserter(msgs));
}

void MCA_TM_Db_Writer::add_message_db(MsgFromTMDB& msg)
{
	QMutexLocker lock(&msgs_mutex);
	msgs.push_back(msg);
}

void MCA_TM_Db_Writer::timer_timeout()
{
	std::vector<MsgFromTMDB> tmp_msgs;
	{
		QMutexLocker lock(&msgs_mutex);
		if (msgs.empty())
			return;
		tmp_msgs.swap(msgs);
	}
	log_timer->stop();
	if (mca_tm_connected && mca_ctrl->isConnected())
		mca_ctrl->insertTMData(tmp_msgs);
	log_timer->start();
}
#endif