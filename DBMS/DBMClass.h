#pragma once
#ifndef DBMCLASS_H
#define DBMCLASS_H

#include <QtCore>
#include <QtSql>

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
class ClientDB : public QObject
{
	Q_OBJECT
public:
	ClientDB();
	enum DBS {ARCHIVE = 0, OPTIONS = 1};
	enum TABLES {A_FILES = 0, A_PJ_FILES, OP_OPTIONS, OP_RECENT_FILES, OP_FILTERS, OP_CH_FILTERS};
	QList<DBFileInfo> getFiles(const QString& query);
	DBFileInfo getFileInfo(QString f_name);
	QStringList tables(DBS ind);
	QSqlQuery query(DBS db, QString query);
	QString getTableName(TABLES table);
private:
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
