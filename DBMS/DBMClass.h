#pragma once
#ifndef DBMCLASS_H
#define DBMCLASS_H

#include <winsock2.h>
#include <QString>
#include <QMap>
#include <QThread>
#include <QList>
#include <QtSql>
#include <QMutex>
#include "../log_message.hpp"
#include "rpc_loger.h"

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

class MsgJournalInfoForDB
{
public:
	static const int SERIALIZED_LEN = 11;

	MsgJournalInfoForDB() 
		: dt(0), msg_type(ClientMessage::msgOther), offset_b(0), offset_e(0), ab(0), sub_ab(0), words_count(0), os(0), data("")
	{};
	quint64 dt;//us count
	int/*ClientMessage::MsgTypes*/ msg_type;
	quint64 offset_b;
	quint64 offset_e;
	int ab;
	int sub_ab;
	int words_count;
	unsigned short  os;
	QString data;
	bool receive;//0 - запись, 1 - чтение
	
	void SerializeObject(QVariantList* target)
	{
		*target << QVariant(QVariant::ULongLong)
				<< (this->dt)			<< (this->msg_type)	<< (this->offset_b)
				<< (this->offset_e)		<< (this->ab)		<< (this->sub_ab)
				<< (this->words_count)	<< (this->os)		<< (this->data)
				<< (this->receive);
	}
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
	QSqlQuery buildQuery(DBS db, const QString& queryTemplate, const QVariantList& params);
	QString getTableName(TABLES table);
	void createJournalDB(const QString& name, const QString& out_path);
	bool transactionDB(DBS ind);
	QVariantList transponeParams(const QVariantList& paramsList, const int paramSz);
	bool commitDB(DBS ind);
	bool connected;
private:
	QMutex db_mutex;
	void createTableNameMap();
	QMap<TABLES, QString> tables_name_map;
	void createTables();
	void addDB(DBS ind, QString name);
	void makeErrorMsg(QString msg)
	{
		SRPCSignalClass::Instance().toLog("CLientDB: " +msg);
		emit errorMsg(msg);
	}
	void createFile(QString fname);
	QMap<DBS, QPair<QSqlDatabase, QString> > db_map;
signals:
	void errorMsg(QString err);
};

class JournalDbExec : public QObject
{
	Q_OBJECT
public:
	JournalDbExec(QObject* parent = 0) : QObject(parent)
	{
	}
	void setInsertTemplate(const QString& str)
	{
		insert_template = str;
	}
	void setTableName(const QString& name)
	{
		table_name = name;
	}
	QVariantList transponeParams(const QVariantList& paramsList, const int paramSz);
	QSqlQuery buildQuery(const QString& db_name, const QString& queryTemplate, const QVariantList& params);
private:
	static int max_no_com_msg_count;
	QString table_name;
	QString insert_template;
	QList<MsgJournalInfoForDB> msg_list;
public slots:
	void addToListOld(MsgJournalInfoForDB j_msg);
	void addToList(MsgJournalInfoForDB j_msg);
signals:
	void dbError(QString err);
};

class DBThread : public QThread
{
	Q_OBJECT
public:
	DBThread(QObject* parent = 0) : QThread(parent)
	{
	}
	void run();
	void stopThread();
	///Объект управления базой данных
	ClientDB db;
};

#endif // DBMCLASS_H
