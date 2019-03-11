///Работа с базой данных
#include "DBMClass.h"
#include <boost/exception/diagnostic_information.hpp>
#include <boost/exception/exception.hpp>
#include "../common_functions/instruments.h"
#include <QApplication>
#include "../logs/logs_model.h"
#include <Windows.h>
#include <functional>

ClientDB::ClientDB()
{
	QString db_path = "db";

	QDir(QCoreApplication::applicationDirPath()).mkdir(db_path);
	QString common_db_path = QString("%1/%2").arg(QCoreApplication::applicationDirPath()).arg(db_path);

	QString archive_db_name = QString("%1/archive.s3db").arg(common_db_path);
	QString options_db_name = QString("%1/options.s3db").arg(common_db_path);
	

	addDB(ARCHIVE, archive_db_name);
	addDB(OPTIONS, options_db_name);
	
	createTables();
	//SRPCSignalClass::Instance().toLog(QString("db create: %1 %2").arg(QThread::currentThread()->objectName()).arg((int)(QThread::currentThread())));
}

ClientDB::~ClientDB()
{
	for(auto itr(db_map.begin()), end(db_map.end()); itr != end; ++itr)
		itr.value().first.close();
}

void ClientDB::createTableNameMap()
{
	tables_name_map.insert(A_FILES, "files");
	tables_name_map.insert(A_PJ_FILES, "prot_jour_files");
	tables_name_map.insert(OP_OPTIONS, "options");
	tables_name_map.insert(OP_RECENT_FILES, "recent_files");
	tables_name_map.insert(OP_FILTERS, "filters");
	tables_name_map.insert(OP_CH_FILTERS, "choosen_filters");
	tables_name_map.insert(JOURNAL_DATA, "journal_data");
}

void ClientDB::createJournalDB(const QString& name, const QString& out_path)
{
	QString journal_db_name = QString("%1/%2.s3db").arg(out_path).arg(name);

	if(!QFile::exists(journal_db_name))
		createFile(journal_db_name);

	addDB(JOURNAL, journal_db_name);


	QStringList j_tables = tables(JOURNAL);
	if(!j_tables.contains(tables_name_map.value(JOURNAL_DATA)))
		query(JOURNAL, QString("CREATE TABLE %1 (key INTEGER PRIMARY KEY, timestamp INTEGER, type INT, offset_b UNSIGNED BIG INT, offset_e UNSIGNED BIG INT, ab INT, sub_ab INT, n_words INT, os WORD, data BLOB, receive BOOL);")
				.arg(tables_name_map.value(JOURNAL_DATA))
			 );
}

void ClientDB::createTables()
{
	createTableNameMap();

	QStringList abd_tables = tables(ARCHIVE);

	if(!abd_tables.contains(tables_name_map.value(A_FILES)))
		query(ARCHIVE, QString("CREATE TABLE %1 (date_time VARCHAR(50), fname VARCHAR(255), in_path VARCHAR(255), logfile VARCHAR(255), dv_status VARCHAR(255));").arg(tables_name_map.value(A_FILES)));

	if(!abd_tables.contains(tables_name_map.value(A_PJ_FILES)))
		query(ARCHIVE, QString("CREATE TABLE %1 (fname VARCHAR(255), type VARCHAR(1));").arg(tables_name_map.value(A_PJ_FILES)));

	QStringList obd_tables = tables(OPTIONS);

	if(!obd_tables.contains(tables_name_map.value(OP_OPTIONS)))
		query(OPTIONS, QString("CREATE TABLE %1 (key INT, val VARCHAR(255), desc VARCHAR(255));").arg(tables_name_map.value(OP_OPTIONS)));

	if(!obd_tables.contains(tables_name_map.value(OP_RECENT_FILES)))
		query(OPTIONS, QString("CREATE TABLE %1 (key INTEGER PRIMARY KEY, fpath VARCHAR(255));").arg(tables_name_map.value(OP_RECENT_FILES)));
	
	if(!obd_tables.contains(tables_name_map.value(OP_FILTERS)))
		query(OPTIONS, QString("CREATE TABLE %1 (filter VARCHAR(255), state VARCHAR(255));").arg(tables_name_map.value(OP_FILTERS)));

	if(!obd_tables.contains(tables_name_map.value(OP_CH_FILTERS)))
		query(OPTIONS, QString("CREATE TABLE %1 (key INTEGER PRIMARY KEY, filter VARCHAR(255));").arg(tables_name_map.value(OP_CH_FILTERS)));
}

QList<DBFileInfo> ClientDB::getFiles(const QString& query)
{
	QList<DBFileInfo> dbfi_list;
	QSqlQuery squery = this->query(ARCHIVE, query);
	QSqlRecord rec =  squery.record();
	while(squery.next())
	{
		QString fname = squery.value(rec.indexOf("fname")).toString();
		QString in_path = squery.value(rec.indexOf("in_path")).toString();
		QString logfile = squery.value(rec.indexOf("logfile")).toString();
		QString dv_status = squery.value(rec.indexOf("dv_status")).toString();
		dbfi_list.push_back(DBFileInfo(fname, in_path, logfile, dv_status));	
	}
	return dbfi_list;
}

DBFileInfo ClientDB::getFileInfo(const QString& f_name)
{
	QString str_query = QString("SELECT * FROM %1 WHERE fname = '%2';").arg(getTableName(A_FILES)).arg(f_name);
	QSqlQuery squery = this->query(ARCHIVE, str_query);
	QSqlRecord rec =  squery.record();
	QString err_str = squery.lastError().text();
	squery.next();
	return (err_str.trimmed().isEmpty()) ? DBFileInfo(squery.value(rec.indexOf("fname")).toString(), squery.value(rec.indexOf("in_path")).toString(), squery.value(rec.indexOf("logfile")).toString(), squery.value(rec.indexOf("dv_status")).toString())
										 : DBFileInfo();
}

QStringList ClientDB::tables(DBS ind)
{
	return db_map.value(ind).first.tables();
}

QSqlQuery ClientDB::query(DBS db, const QString& query)
{
	QMutexLocker db_lock(&db_mutex);
	//SRPCSignalClass::Instance().toLog(QString("query %1: %2 %3").arg(query).arg(QThread::currentThread()->objectName()).arg((int)(QThread::currentThread())));
	if(!db_map.contains(db))
		makeErrorMsg(QString("Ошибка: невозможно выполнить запрос %1 неизвестный индекс БД").arg(query));
	
	auto itr = db_map.find(db);
	QPair<QSqlDatabase, QString> pair = itr.value();
	if (!pair.first.isValid())
	{
		makeErrorMsg(QString("Ошибка: отсутствует объект соединения с %1. Попытка переподключения").arg(pair.second));
		QString db_name = pair.second;
		db_map.remove(db);
		addDB(db, db_name);

		itr = db_map.find(db);
		pair = itr.value();
	}
	if (!pair.first.isOpen())
	{
		makeErrorMsg(QString("Ошибка: отсутствует соединение с %1. Попытка переподключения").arg(pair.second));
		pair.first.setDatabaseName(pair.second);
		if (!pair.first.open())
			makeErrorMsg("Ошибка: невозможно подключится к %1. " + pair.second + pair.first.lastError().text());
	}
	
	for (int i = 0; i < 3; i++)
	try
	{
		QSqlQuery squery = pair.first.exec(query);

		QString err_str = squery.lastError().text();
		if (!err_str.trimmed().isEmpty())
			makeErrorMsg(QString("Ошибка %1 при выполнении запроса %2").arg(squery.lastError().text()).arg(query));

		return squery;
	}
	catch (std::exception& err)
	{
		makeErrorMsg(QString("Исключение %1 при попытке исполнения запроса: %2").arg(err.what()).arg(query));
	}
	catch (...)
	{
		makeErrorMsg(QString("Неизвестное исключение при попытке исполнения запроса: %1").arg(query));
	}
	return QSqlQuery();
}

void ClientDB::addDB(DBS ind, QString name)
{
	if (!QFile::exists(name))
		createFile(name);
	QSqlDatabase sdb = QSqlDatabase::addDatabase("QSQLITE", QString("db%1").arg(ind + 1));
	sdb.setDatabaseName(name);
	if (!sdb.open())
		makeErrorMsg("Ошибка: невозможно подключится к %1. " + name + sdb.lastError().text());
	db_map.insert(ind, QPair<QSqlDatabase, QString>(sdb, name));
}
	
bool ClientDB::transactionDB(DBS ind)
{
	QPair<QSqlDatabase, QString> pair = db_map.value(ind);
	return pair.first.transaction();
}

bool ClientDB::commitDB(DBS ind)
{
	QPair<QSqlDatabase, QString> pair = db_map.value(ind);
	return pair.first.commit();
}

void ClientDB::createFile(QString fname)
{
	QFile file(fname);
	file.open(QIODevice::WriteOnly);
	file.close();
}

QString ClientDB::getTableName(TABLES table)
{
	return tables_name_map.value(table, "");
}


int JournalDbExec::max_no_com_msg_count = 499;//max 500 SQL 

void DBThread::run()
{
	setPriority(QThread::HighPriority);

	JournalDbExec jdb_exec;
	QString db_name = db.getTableName(ClientDB::JOURNAL_DATA);
	jdb_exec.setInsertTemplate(QString("INSERT INTO '%1' values (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);")
								.arg(db_name));
	jdb_exec.setTableName(db_name);
	
	connect(&jdb_exec, SIGNAL(dbError(QString)), &LOGSMODEL::Instance(), SLOT(addProtocol(QString)));
	connect(&LOGSMODEL::Instance(), SIGNAL(addJournalMsg(MsgJournalInfoForDB)), &jdb_exec, SLOT(addToListOld(MsgJournalInfoForDB)), Qt::QueuedConnection);

	QCoreApplication::processEvents();
	exec();
}

void DBThread::stopThread()
{
	quit();
	if(isRunning())
		wait(30000);
}

void JournalDbExec::addToList(MsgJournalInfoForDB j_msg)
{
	msg_list << j_msg;
	if(msg_list.count() >= max_no_com_msg_count)
	{
		QVariantList msgsData;
		std::for_each(msg_list.begin(), msg_list.end(), 
			std::bind(&MsgJournalInfoForDB::SerializeObject, std::placeholders::_1, &msgsData));

		QVariantList bindParms = transponeParams(msgsData, MsgJournalInfoForDB::SERIALIZED_LEN);

		buildQuery("db3", insert_template, bindParms);
	}
}

void JournalDbExec::addToListOld(MsgJournalInfoForDB j_msg)
{
	QSqlDatabase db = QSqlDatabase::database("db3");
	msg_list << j_msg;
	if(msg_list.count() == max_no_com_msg_count)
	{
		MsgJournalInfoForDB first_msg = msg_list.first();
		
		QString tmp;
		QTextStream tmp_stream(&tmp);
		tmp_stream << QString("INSERT INTO '%1'").arg(table_name);
		tmp_stream << QString(" SELECT NULL AS 'key', '%1' AS 'timestamp', %2 AS 'type', %3 AS 'offset_b', %4 AS 'offset_e', %5 AS 'ab', %6 AS 'sub_ab', %7 AS 'n_words', %8 AS 'os', x'%9' AS 'data', %10 AS 'receive'")
			.arg(first_msg.dt)			.arg(first_msg.msg_type)  .arg(first_msg.offset_b)
			.arg(first_msg.offset_e)		.arg(first_msg.ab)		 .arg(first_msg.sub_ab)
			.arg(first_msg.words_count)	.arg(first_msg.os)		 .arg(first_msg.data)
			.arg(first_msg.receive);

		for(auto itr(msg_list.begin() + 1), end(msg_list.end()); itr != end; ++itr)
		{
			tmp_stream << QString(" UNION SELECT NULL, '%1', %2, %3, %4, %5, %6, %7, %8, x'%9', %10")
				.arg(itr->dt)			.arg(itr->msg_type)	 .arg(itr->offset_b)
				.arg(itr->offset_e)		.arg(itr->ab)		 .arg(itr->sub_ab)
				.arg(itr->words_count)	.arg(itr->os)		 .arg(itr->data)
				.arg(itr->receive);
		}
		tmp_stream << ";";	

		msg_list.clear();

		db.transaction();

		QString err_str = db.exec(tmp).lastError().text();
		if(!err_str.trimmed().isEmpty())
			emit dbError(QString("Ошибка %1 при выполнении запроса %1").arg(err_str));

		db.commit();
	}
}

// 
// buildQuery("INSERT INTO 'logs' values (?, ?)", 
//		QVariantList() 
//			<< QVariant(QVariantList() << 1 << 2 << 3)
//			<< QVariant(QVariantList() << "asd" << "bda" << "dasda"));
QSqlQuery JournalDbExec::buildQuery(const QString& db_name, const QString& queryTemplate, const QVariantList& params)
{
	QSqlQuery squery = QSqlDatabase::database(db_name).exec();

	if(!squery.prepare(queryTemplate))
		emit dbError(QString("Ошибка %1 при обращении к БД").arg(squery.lastError().text()));

	QString tmp = squery.executedQuery();

	for (auto it = params.begin(), end(params.end()); it != end; ++it)
		squery.addBindValue(*it);

	if(!squery.execBatch())
		emit dbError(QString("Ошибка %1 при выполнении запроса %2").arg(squery.lastError().text()).arg(queryTemplate));

	return squery;
}

QVariantList JournalDbExec::transponeParams(const QVariantList& paramsList, const int paramSz)
{
	QVariantList ret;
	assert(paramsList.length() % paramSz == 0);
	const int objCount = paramsList.length() / paramSz;

	for (int paramNum = 0; paramNum < paramSz; ++paramNum)
	{
		QVariantList argList;

		for (int i = 0; i < objCount; ++i)
			argList << paramsList.at(paramNum + i * paramSz);

		ret << QVariant(argList);
	}

	return ret;
}
