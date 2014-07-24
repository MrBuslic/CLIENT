#pragma once
#ifndef DBMCLASS_H
#define DBMCLASS_H

#include <QtCore>
#include <QtSql>
#include <QMutex>
#include "../log_message.hpp"
///БД - база данных

/**
 *!\class DBFileInfo
 *	\brief Структура с информацией о файле храняшемся в БД
 */
struct DBFileInfo
{ 
	/**
	*	\brief Конструктор структуры DBFileInfo
	*	\param _fileName - имя запрашиваемого файла
	*	\param _internalPath - внутренний путь к протоколу ИОК
	*	\param _logFile - имя файла журнала
	*	\param _dvFile - имя файла состояния устройств
	*/
	DBFileInfo(QString _fileName = "", QString _internalPath = "", QString _logFile = "", QString _dvFile = "")
		:fileName(_fileName), internalPath(_internalPath), logFile(_logFile), dvFile(_dvFile)
	{}
	///Имя запрашиваемого файла
	QString fileName;
	///Внутренний путь к файлу протоколу ИОК
	QString internalPath;
	///Имя файла журнала
	QString logFile;
	///Имя файла состояния устройств
	QString dvFile;
};

struct MsgJournalInfoForDB
{
	MsgJournalInfoForDB() : dt(""), msg_type(ClientMessage::msgOther), offset_b(0), offset_e(0), ab(0), sub_ab(0), words_count(0), os(0), data("")
	{};
	QString dt;
	ClientMessage::MsgTypes msg_type;
	qint64 offset_b;
	qint64 offset_e;
	int ab;
	int sub_ab;
	int words_count;
	unsigned short  os;
	QString data;
	int receive;//0 - запись, 1 - чтение
};

class ClientDB : public QObject
{
	Q_OBJECT
public:
	ClientDB();
	~ClientDB();
	enum DBS {ARCHIVE = 0, OPTIONS = 1, JOURNAL = 2};
	enum TABLES {A_FILES = 0, A_PJ_FILES, OP_OPTIONS, OP_RECENT_FILES, OP_FILTERS, OP_CH_FILTERS, JOURNAL_DATA};
	QList<DBFileInfo> getFiles(const QString& query);
	DBFileInfo getFileInfo(const QString& f_name);
	QStringList tables(DBS ind);
	QSqlQuery query(DBS db, const QString& query);
	QString getTableName(TABLES table);
	void createJournalDB(const QString& name, const QString& out_path);
	void addJournalMsg(const MsgJournalInfoForDB& j_msg);
	void flashJournalData();
	bool transactionDB(DBS ind);
	bool commitDB(DBS ind);
private:
	QMutex mutex;
	QList<MsgJournalInfoForDB> journal_msg_list;
	void createTableNameMap();
	QMap<TABLES, QString> tables_name_map;
	void createTables();
	void addDB(DBS ind, QString name, QSqlDatabase sdb);
	void connectToDBs();
	void makeErrorMsg(QString msg)
	{
		emit errorMsg(msg);
	}
	void createFile(QString fname);
	QMap<DBS, QPair<QSqlDatabase, QString> > db_map;
signals:
	void errorMsg(QString err);
};

#endif // DBMCLASS_H
