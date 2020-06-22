#ifndef MCATMDBWRITER_H
#define MCATMDBWRITER_H


#include <QThread>
#include "TMDBController.hpp"
//Запись сообщений в БД ТМ МЦА
class MCA_TM_Db_Writer : public QThread
{
	Q_OBJECT
public:
	MCA_TM_Db_Writer() : mca_tm_connected(false){};
	void run();
	~MCA_TM_Db_Writer() {};
private:
	std::unique_ptr<TMDBController> mca_ctrl;
	bool mca_tm_connected;
	QMutex msgs_mutex;
	QTimer* log_timer;
	std::vector<MsgFromTMDB> msgs;
public slots:
	void add_message_list_db(std::vector<MsgFromTMDB>& msg_list);
	void add_message_db(MsgFromTMDB& msg);
	void timer_timeout();
};

#endif