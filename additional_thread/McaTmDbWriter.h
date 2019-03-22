#ifndef MCATMDBWRITER_H
#define MCATMDBWRITER_H

#include <QThread>
#include "MCADBController.hpp"
//Запись сообщений в БД ТМ МЦА
class MCA_TM_Db_Writer : public QThread
{
	Q_OBJECT
public:
	MCA_TM_Db_Writer() : mca_tm_connected(false){};
	void run();
	~MCA_TM_Db_Writer() {};
private:
	std::unique_ptr<MCADBController> mca_ctrl;
	bool mca_tm_connected;
	QMutex msgs_mutex;
	QTimer* log_timer;
	std::vector<MsgFromMCADB> msgs;
public slots:
	void add_message_list_db(std::vector<MsgFromMCADB>& msg_list);
	void add_message_db(MsgFromMCADB& msg);
	void timer_timeout();
};

#endif