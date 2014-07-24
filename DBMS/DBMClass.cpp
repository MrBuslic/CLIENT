///Работа с базой данных
#include "DBMClass.h"
#include <boost/exception/diagnostic_information.hpp>
#include <boost/exception/exception.hpp>
#include "../common_functions/instruments.h"

ClientDB::ClientDB()
{
	QString db_path = "db";

	QDir(QCoreApplication::applicationDirPath()).mkdir(db_path);
	QString common_db_path = QString("%1/%2").arg(QCoreApplication::applicationDirPath()).arg(db_path);

	QString archive_db_name = QString("%1/archive.s3db").arg(common_db_path);
	QString options_db_name = QString("%1/options.s3db").arg(common_db_path);
	

	addDB(ARCHIVE, archive_db_name, QSqlDatabase::addDatabase("QSQLITE", "db1"));
	addDB(OPTIONS, options_db_name, QSqlDatabase::addDatabase("QSQLITE", "db2"));
	
	if(!QFile::exists(options_db_name))
		createFile(options_db_name);

	if(!QFile::exists(archive_db_name))
		createFile(archive_db_name);

	connectToDBs();
	createTables();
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

	QSqlDatabase j_db = QSqlDatabase::addDatabase("QSQLITE", "db3");
	addDB(JOURNAL, journal_db_name, j_db);

	j_db.setDatabaseName(journal_db_name);
	if(!j_db.open())
			makeErrorMsg(QString("Ошибка: невозможно подключится к %1 %2. ").arg(journal_db_name).arg(j_db.lastError().text()));

	QStringList j_tables = tables(JOURNAL);
	if(!j_tables.contains(tables_name_map.value(JOURNAL_DATA)))
		query(JOURNAL, QString("CREATE TABLE %1 (key INTEGER PRIMARY KEY, timestamp TEXT, type INT, offset_b UNSIGNED BIG INT, offset_e UNSIGNED BIG INT, ab INT, sub_ab INT, n_words INT, os WORD, data TEXT, receive INT);")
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
	QString str_query = QString("SELECT * FROM %1 WHERE fname = '%2'").arg(getTableName(A_FILES)).arg(f_name);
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
	if(!db_map.contains(db))
		makeErrorMsg(QString("Ошибка: невозможно выполнить запрос %1 неизвестный индекс БД").arg(query));
	
	QSqlQuery squery = db_map.value(db).first.exec(query);
	QString err_str = squery.lastError().text();
	if(!err_str.trimmed().isEmpty())
		makeErrorMsg(QString("Ошибка %1 при выполнении запроса %2").arg(squery.lastError().text()).arg(query));

	return squery;
}

void ClientDB::addDB(DBS ind, QString name, QSqlDatabase sdb)
{
	db_map.insert(ind, QPair<QSqlDatabase, QString>(sdb, name));
}
	
void ClientDB::connectToDBs()
{
	for(auto itr(db_map.begin()), end(db_map.end()); itr != end; ++itr)
	{
		QPair<QSqlDatabase, QString> pair = itr.value();
		pair.first.setDatabaseName(pair.second);
		if(!pair.first.open())
			makeErrorMsg("Ошибка: невозможно подключится к %1. " + pair.second + pair.first.lastError().text());
	}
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

void ClientDB::addJournalMsg(const MsgJournalInfoForDB& j_msg)
{
	mutex.lock();
	journal_msg_list.push_back(j_msg);
	mutex.unlock();
}

void ClientDB::flashJournalData()
{
	mutex.lock();
	auto tmp_list = journal_msg_list;
	journal_msg_list.clear();
	mutex.unlock();
	if(tmp_list.isEmpty())
		return;

	int i = 0, n = tmp_list.count();
	while(i != n)
	{
		QString q = QString("INSERT INTO '%1'").arg(getTableName(ClientDB::JOURNAL_DATA));
		int end_ind = ((n  - i) > 500) ? i + 500 : n;
		bool first = true;
		for(auto itr(tmp_list.begin() + i), end(tmp_list.begin() + end_ind); itr != end; ++itr, ++i)
		{
			//(key INTEGER PRIMARY KEY, timestamp DATETIME, type INT, offset_b UNSIGNED BIG INT, offset_e UNSIGNED BIG INT, ab INT, sub_ab INT, n_words INT, os WORD, data TEXT);"
			if(first)
			{
				q += QString(" SELECT NULL AS 'key', '%1' AS 'timestamp', %2 AS 'type', %3 AS 'offset_b', %4 AS 'offset_e', %5 AS 'ab', %6 AS 'sub_ab', %7 AS 'n_words', %8 AS 'os', :val%9 AS 'data', %10 AS 'receive'")
					.arg(itr->dt)			.arg(itr->msg_type)	.arg(itr->offset_b)
					.arg(itr->offset_e)		.arg(itr->ab)		.arg(itr->sub_ab)
					.arg(itr->words_count)	.arg(itr->os)		.arg(i)
					.arg(itr->receive);

				first = false;
			}
			else
			{
				q += QString(" UNION SELECT NULL, '%1', %2, %3, %4, %5, %6, %7, %8, '%9', %10")
					.arg(itr->dt)			.arg(itr->msg_type)	.arg(itr->offset_b)
					.arg(itr->offset_e)		.arg(itr->ab)		.arg(itr->sub_ab)
					.arg(itr->words_count)	.arg(itr->os)		.arg(itr->data)
					.arg(itr->receive);
			}
			
		}
		q += ";";
		
		query(JOURNAL, q);
	}
}

