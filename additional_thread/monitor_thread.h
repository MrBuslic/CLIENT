#ifndef MONITOR_THREAD_H
#define MONITOR_THREAD_H

#include <QThread>
#include <QVariantList>
#include <QVector>
#include <QMutexLocker>

#include "../../ServerSide/COMMonitor/monitor_rpc.h"
#include "../DBMS/DBMClass.h"
#include "../xmlreader/myxmlreader.h"
//#include <boost/thread/future.hpp>
#include <thread>
#include <future>

class MsgCatcher : public QObject
{
	Q_OBJECT
public:
	MsgCatcher(QObject* parent = 0);
	~MsgCatcher()
	{
	}
	enum OPTIONS {DECODE_OK = 1, SHOW_OK_NAME = 2, WORD_WRAP = 4, SHOW_LOGS = 8};
	enum RET_CODE {CON_FAIL = 0,  CON_SUCCESS, CONTINUE = 2};
	QVariantList getList();
	bool isEmpty();
	int connect_mon();
	QString getDocumentation()
	{
		return docs;
	}
	static QString getDevName(int addr, int sub_addr, const QMap<int, QString>& devNames);
	void setDevNames(const QMap<int, QString>& devNames)
	{
		dev_names = devNames;
	}
	void setDecodingMask(const DeviceMsgReader::OkDataMap& decodingMask)
	{
		msg_decoding_mask = decodingMask;
	}
	void setKikaFlag(bool flag)
	{
		need_kika = flag;
	}
	void dataForKika(const QVariantList& data, QVariantList& kika_list);
private:
	QStringList panel_list;
	bool stop_flag;
	std::shared_ptr<SrvData> mon;
	QMutex mutex;
	QString docs;
	int con_res;
	bool monitor_connection_lost;
	QVariantList msg_list;
	quint16 decode_flags;
	bool need_kika;
	///Список соответствий имен устройств на шине МКО их адресам
	QMap<int, QString> dev_names;
	///Четырехмерный(адрес, подадрес, слово, бит) вектор с сообщениями от устройств 
	DeviceMsgReader::OkDataMap msg_decoding_mask;
private:
		/**
	 *	\brief Декодирование входных слов
	 *	\param addr - адрес
	 *	\param sub_addr - подадрес
	 *	\param word_num - номер слова
	 *	\param word - слово
	 *	\return Декодированную информацию
	 */
	QString decodeSrvWord(int addr, int sub_addr, int word_num, int word, QStringList& params);
	QMutex log_mutex;
	void decodeMKOMsg(const QVariantList& tmp_vals, MsgJournalInfoForDB& db_msg_data, QTextStream& ss_stream, QTextStream& fs_stream);
	QVariantList loglist;
public slots:
	void stopDecode()
	{
		stop_flag = true;
	}
	void getPanelNames(QStringList* panel_list);
	void updateLogOptions(quint16 flags);
	void decodeMsgs(const QVariantList& list);
	void exec(QString exec_str, QVariantList params = QVariantList(), bool is_property = true);
	void getTimeMark();
	void keepClientAlive(int& _code)
	{
		_code = 1;
		_code++;
	}
	void log_timer_timeout();
	void setBAOFlags(bool flag, bool warm);
	void setBAOType(bool bao_type);
signals:
	void timeMarkUpdated(QString new_tm);
	void finishedExec(QVariant val);
};

class MonitorLogsThread : public QThread
{
	Q_OBJECT
public:
	MonitorLogsThread(QObject* parent = 0);
	void run();
	bool stopThread();
	int connectToMonitor();
	QString getDevName(int addr, int sub_addr)
	{
		return MsgCatcher::getDevName(addr, sub_addr, dev_names);
	}
	/**
	 *	\brief Декодирование входных слов
	 *	\param addr - адрес
	 *	\param sub_addr - подадрес
	 *	\param word_num - номер слова
	 *	\param word - слово
	 *	\return Декодированную информацию
	 */
	QStringList getWordParams(int addr, int sub_addr, int word_num, int word)
	{
		QStringList ret_list;

		if(!msg_decoding_mask.isEmpty())
		{
			QVector<BitStrVal> bit_str_vals_map = msg_decoding_mask.value(DeviceMsgReader::convertToIndex(addr, sub_addr, word_num), QVector<BitStrVal>());

			for(QVector<BitStrVal>::iterator i(bit_str_vals_map.begin()), end(bit_str_vals_map.end()); i != end; ++i)
			{
				unsigned short key_val = word;
				unsigned short max_val = (i->getStartBitNum() + i->getBitsCount());
				if(max_val > 16)
					continue;

				key_val = key_val <<  (16 - max_val);
				key_val = key_val >> (16 - max_val + i->getStartBitNum());

				QString str_val = i->getStrVal(key_val);
				if(!str_val.isEmpty())
					ret_list << i->getDesc() << str_val;
			}
		}
		return ret_list;
	}
private:
	///Список соответствий имен устройств на шине МКО их адресам
	QMap<int, QString> dev_names;
	/*boost*/std::promise<int> con_mon_promise;
	MsgCatcher* msg_catcher;
	///Четырехмерный(адрес, подадрес, слово, бит) вектор с сообщениями от устройств 
	DeviceMsgReader::OkDataMap msg_decoding_mask;
	QTimer* log_timer;
signals:
	void updateLogOptions(quint16 flags);
};

#endif