///Работа с базой данных
#include "DBMClass.h"
#include <client/gridfs.h>
#include <boost/exception/diagnostic_information.hpp>
#include <boost/exception/exception.hpp>
#include "../common_functions/instruments.h"

namespace mn = mongo;
bool DBStartProcess::startProcess()
{
    QDir dir(db);
	if(dir.exists())
	{
		dir.remove("mongod.LOCK");
		foreach(QString f_name, dir.entryList(QStringList() << "local.*", QDir::Files))
			dir.remove(f_name);
	}
	else
		dir.mkpath(db);

	QString commandStr = QString("\"%1/mongod.exe\" %2 --logpath \"%3/mongodb.log\" --dbpath  \"%3\" --port %4 --nojournal").arg(app_path).arg(repl_set.isEmpty() ? "" : "--replSet logs").arg(db).arg(port);
	proc.start(commandStr);
    return proc.waitForStarted(3000);
}

void DBStartProcess::closeProcess()
{
	QProcess shutdown_proc;
	shutdown_proc.start(QString("%1/mongo.exe --port %2 --eval (\"db.shutdownServer({force : 1})\") admin").arg(instruments::fullPath(app_path)).arg(port));
	shutdown_proc.close();
	proc.close();
} 

void LogCopyThread::run()
{
	QString logFullPath = instruments::fullPath(log_path);
	QString dvFullPath = instruments::fullPath(dv_path);
	
	while(files.count() != 0)
	{
		MyRemoteFile cur_file = files.takeFirst();
		QString err_msg = "";
		
		bool log_res = true; //Если журнал не задан значит, его копировать ненадо
		if(!cur_file.logFile.isEmpty())
		{
			QString log_in_dir = QString("%1/%2").arg(cur_file.host).arg(log_path);
			log_res = copyFile(cur_file.logFile, log_in_dir, err_msg, logFullPath);
		}
		bool dv_res = true; //Если файл состояний устройств не задан значит, его копировать ненадо
		if(log_res && !cur_file.dvFile.isEmpty())
		{
			QString dv_in_dir = QString("%1/%2").arg(cur_file.host).arg(dv_path);
			dv_res = copyFile(cur_file.dvFile, dv_in_dir, err_msg, dvFullPath);
		}
		bool res = false;

		QString out_dir = QString("%1/%2").arg(prot_path).arg(cur_file.internalPath);
		QString in_dir = QString("%1/%2").arg(cur_file.host).arg(prot_path);
		
		if(log_res && dv_res)
		{
			QDir prot_dir(out_dir);
			if(!prot_dir.exists())
				prot_dir.mkpath(out_dir);
			res = copyFile(cur_file.fileName, in_dir, err_msg, out_dir);
		}
		if(res)
			emit fileDownloadFinished(out_dir, cur_file.fileName/*, cur_file.log_file, cur_file.dv_file*/);
		else
		{
			QString msg = QString("Адрес: %1 Файл: %2 Ошибка: %3 %4 %5").arg(cur_file.host)
																.arg(cur_file.fileName)
																.arg(err_msg)
																.arg(dv_res ? "" : "Не найден файл состояний устройств: "+ cur_file.dvFile)
																.arg(log_res ? "" : "Не найден файл журнала: "+ cur_file.logFile);
			emit fileDownloadError(msg, cur_file.fileName);	
		}
	}
}
bool LogCopyThread::copyFile(QString f_name, QString in_dir, QString& err_msg, QString out_dir)
{
	QString in_path = QString("\\\\%1/%2").arg(in_dir).arg(f_name);
	QString out_path = QString("%1/%2").arg(out_dir).arg(f_name);

	CopyFile(in_path.utf16(), out_path.utf16(), false);
	DWORD dw = GetLastError();
	
	bool ret_val = (dw == 0);
	
	if(!ret_val)
	{
		LPVOID lpMsgBuf = NULL;
		FormatMessage(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, NULL, dw, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),(LPTSTR) &lpMsgBuf, 0, NULL );
		err_msg += QString().fromStdWString((LPCTSTR)lpMsgBuf);
	}

	return ret_val;
}
void LogCopyThread::setOutPaths(QString _prot_path, QString _log_path, QString _dv_path)
{
	prot_path = _prot_path;
	log_path = _log_path;
	dv_path = _dv_path;
}


DBMClass::DBMClass(QObject* parent) : local(false), mainObject(parent), db_connect(NULL), db_client_rs(NULL), db_proc(NULL), arb_proc(NULL)
{
	db_global_ip = instruments::getMyCurrentIP();
	QObject::connect(&lc_th, SIGNAL(fileDownloadFinished(QString, QString)), parent, SIGNAL(updateFilesList(QString, QString)));
	QObject::connect(&lc_th, SIGNAL(fileDownloadError(QString, QString)),	 parent, SLOT(removeFileFromDB(QString, QString)));
}

DBMClass::~DBMClass()
{
	if(db_client_rs)
		delete db_client_rs;

	if(db_proc)
		db_proc->closeProcess();

	if(arb_proc)
		arb_proc->closeProcess();
}

DBFileInfo DBMClass::getFileInfo(QString col_name, QString f_name)
{
	try{
		QString query = QString("{fileName:\"%1\"}").arg(f_name);
		if(setCurrentCollection(col_name))
		{
			mn::auto_ptr<mn::DBClientCursor> cursor = db_connect->query(ns.toStdString(), mn::fromjson(query.toStdString()));
			if(cursor->more())
			{
				mn::BSONObj bo = cursor->next();
				return DBFileInfo(f_name, bo.getStringField("in_path"), bo.getStringField("logfile"), bo.getStringField("dv_status"));
			}
		}
	}
	catch(boost::exception& exp)
	{
		makeErrorMsg("DBMClass::getFileInfo()" + QString(boost::diagnostic_information(exp).c_str()));
	}
	catch(...)
	{
		makeErrorMsg("НЕИЗВЕСТНАЯ ОШИБКА! в функции DBMClass::getFileInfo()");
	}
	return DBFileInfo();
}

void DBMClass::setOptions(QString path, QString mongo_app, int port, QString protocolPath, QString log_path, QString dv_path)
{
	try
	{
		db_path = path;
		mongo_app_path = mongo_app;
		mongodb_port = port;
		lc_th.setOutPaths(protocolPath, log_path, dv_path);
	}
	catch(std::exception& exp)
	{
		makeErrorMsg("Ошибка подключения к базе данных. "+QString(exp.what()));
	}
	catch(...)
	{
		makeErrorMsg("НЕИЗВЕСТНАЯ ОШИБКА! в функции DBMClass::setOptions()");
	}

}

bool DBMClass::connectToDB(QString _replSet, QString _db, QStringList db_servers)
{
	replset = _replSet;
	db_name = _db;
	system("taskkill /IM mongod.exe /F");
	try{
		local = (db_servers.count() == 0);
		if(local)
		{
			db_proc = std::shared_ptr<DBStartProcess>(new DBStartProcess(mongo_app_path, db_path, mongodb_port));

			if(!db_proc->startProcess())
				throw std::exception("Ошибка запуска процесса локальной базы данных");

			std::string err_msg;
			db_connect = new mn::DBClientConnection(true);


			if(!db_connect->connect(mn::HostAndPort(QString("127.0.0.1:%1").arg(mongodb_port).toStdString()), err_msg))
				throw std::exception("Ошибка запуска локальной базы данных");

			return true;
		}
		else
		{
			db_proc = std::shared_ptr<DBStartProcess>(new DBStartProcess(mongo_app_path, db_path, mongodb_port,replset));

			if(db_proc->startProcess())
				db_servers.push_back(QString("%1:%2").arg(db_global_ip).arg(mongodb_port));
			else
				throw std::exception("Ошибка запуска процесса базы данных с репликацией данных");
			
			db_servers.removeDuplicates();
			if(db_servers.count() < 3)
				createArbiter(db_servers);

			std::vector<mn::HostAndPort> servers;
			srv_id_map tmp_srv_map;

			for(int i = 0, end = db_servers.size(); i < end; ++i)
				if(QRegExp("(\\d{1,3}\\.){3}\\d{1,3}:\\d{1,5}").exactMatch(db_servers[i]))
				{
					servers.push_back(mn::HostAndPort(db_servers[i].toStdString()));
					tmp_srv_map.insert(i,db_servers[i]);
				}

			std::string errmsg;

			db_client_rs = new mn::DBClientReplicaSet(_replSet.toStdString(), servers);
			std::string auth_err = "";
			QString addr_con;
			QVector<std::string> available_servers;
			if(db_client_rs->connect())
				db_connect = &db_client_rs->masterConn();
			else
			{
				mn::BSONObj config_obj = mn::fromjson(makeConfig(0, tmp_srv_map));
				mn::BSONObj info_bo;	
				for(std::vector<mn::HostAndPort>::iterator itr = servers.begin(); itr!=servers.end();itr++)
				{
					mn::DBClientConnection tmp_connect;
					bool is_connected = tmp_connect.connect(itr->toString(true), errmsg);
					bool init_rs = false;
					if(is_connected)
						init_rs = tmp_connect.runCommand("admin",BSON("replSetInitiate" << config_obj), info_bo);
					if(is_connected && init_rs)
						available_servers.push_back(itr->toString(true));
				}
				if(!available_servers.isEmpty())
				{
					mn::DBClientConnection tmp_connect;
					tmp_connect.connect(available_servers[0]);
					int max_wait_time = 60000;//Максимум ждем 1 минуту
					int interval = 200;
					while(!QString(info_bo.toString().c_str()).contains("PRIMARY") && max_wait_time > 0)
					{
						max_wait_time -= interval;
						Sleep(interval);
						tmp_connect.runCommand("admin",mn::fromjson("{replSetGetStatus:1}"), info_bo);
					}
					db_connect = &db_client_rs->masterConn();
					return true;
				}
				else
					throw std::exception("Нет доступных серверов баз данных.");
			}
		}
	}
	catch(boost::exception& exp)
	{
		makeErrorMsg("Ошибка подключения к базе данных. "+QString(boost::diagnostic_information(exp).c_str()));
	}
	catch(std::exception& exp)
	{
		makeErrorMsg("Ошибка подключения к базе данных. "+QString(exp.what()));
	}
	return false;
}

bool DBMClass::hasCollection(const QString& col_name)
{
	try{
		if(db_connect == NULL)
			throw std::exception("Ошибка: отсутствует подключение к БД.");
		std::list<std::string> cols = db_connect->getCollectionNames(db_name.toStdString());
		QString full_name = QString("%1.%2").arg(db_name).arg(col_name);
		return (std::find(cols.begin(),cols.end(),full_name.toStdString()) != cols.end());
	}
	catch(boost::exception& exp)
	{
		makeErrorMsg(boost::diagnostic_information(exp).c_str());
	}
	catch(std::exception& exp)
	{
		makeErrorMsg(exp.what());
	}
	return false;
}

bool DBMClass::setCurrentCollection(QString col_name)
{
	bool ret_val = hasCollection(col_name);

	if(ret_val)
		ns = QString("%1.%2").arg(db_name).arg(col_name);
	else
		makeErrorMsg("Ошибка смены текущей коллекции(таблицы) БД.");

	return ret_val;
}
bool DBMClass::createCollection(QString col_name)
{	
	QString err_msg = "Ошибка создания коллекции(таблицы) БД. ";
	try{
		if(!hasCollection(col_name))
		{
			QString full_name = QString("%1.%2").arg(db_name).arg(col_name);
			return db_connect->createCollection(full_name.toStdString());
		}
		else
			throw std::exception(QString("Коллекция(таблица) %1 уже создана.").arg(col_name).toStdString().c_str());
	}
	catch(boost::exception& exp)
	{
		makeErrorMsg(err_msg + boost::diagnostic_information(exp).c_str());
	}
	catch(std::exception& exp)
	{
		makeErrorMsg(err_msg + exp.what());
	}
	return false;
}

bool DBMClass::removeCollection(QString col_name)
{
	QString err_msg = "Ошибка удаления коллекции(таблицы) БД. ";
	try{
		if(hasCollection(col_name))
		{
			QString full_name = QString("%1.%2").arg(db_name).arg(col_name);
			return db_connect->dropCollection(full_name.toStdString());
		}
		else
			throw std::exception(QString("Коллекция(таблица) %1 не создана.").arg(col_name).toStdString().c_str());
	}
	catch(boost::exception& exp)
	{
		makeErrorMsg(err_msg + boost::diagnostic_information(exp).c_str());
	}
	catch(std::exception& exp)
	{
		makeErrorMsg(err_msg + exp.what());
	}
	return false;
}
bool DBMClass::removeFile(QString col_name, QString err_msg, QString fileName)
{
	makeErrorMsg(err_msg);
	QString main_err_msg = "Ошибка удаления данных из БД. ";
	try
	{
		if(setCurrentCollection(col_name))
		{
			db_connect->remove(ns.toStdString(),mn::fromjson(QString("{fileName:\"%1\"}").arg(fileName).toStdString()));
			return true;
		}
		else
			makeErrorMsg(main_err_msg);
	}
	catch(boost::exception& exp)
	{
		makeErrorMsg(main_err_msg + boost::diagnostic_information(exp).c_str());
	}
	catch(std::exception& exp)
	{
		makeErrorMsg(main_err_msg + exp.what());
	}
	return false;
}

bool DBMClass::insertData(QString col_name, QString data)
{
	QString err_msg = QString("Ошибка добавления данных в коллекцию(таблицы) \"%1\" БД. ").arg(col_name);
	try
	{
		if(setCurrentCollection(col_name))
		{
			db_connect->insert(ns.toStdString(),mn::fromjson(data.toStdString()));
			return true;
		}
		else
			throw std::exception(err_msg.toStdString().c_str());
	}
	catch(boost::exception& exp)
	{
		makeErrorMsg(err_msg + boost::diagnostic_information(exp).c_str());
	}
	catch(std::exception& exp)
	{
		makeErrorMsg(err_msg + exp.what());
	}
	return false;
}


QStringList DBMClass::getLocalFilesNames(QString col_name, const QString& query)
{
	QStringList ret_list;
	try
	{
		if(setCurrentCollection(col_name))
		{

			mn::auto_ptr<mn::DBClientCursor> cursor = db_connect->query(ns.toStdString(), mn::fromjson(query.toStdString()));

			while(cursor->more())
			{
				QString f_name = cursor->next().getStringField("fileName");
				QString fullFileName = QString("%1/%2").arg(instruments::fullPath(lc_th.logPath())).arg(f_name);
				
				if(QFile::exists(fullFileName))
					ret_list.push_back(f_name);
				else
					removeFile(col_name, "Не найден файл " + f_name, f_name);
			}
		}
	}
	catch(boost::exception& exp)
	{
		makeErrorMsg("Ошибка запроса списка имен файлов из БД. " + QString(boost::diagnostic_information(exp).c_str()));
	}
	catch(std::exception& exp)
	{
		makeErrorMsg("Ошибка запроса списка имен файлов из БД. " + QString(exp.what()));
	}
	return ret_list;
}

QList<DBFileInfo> DBMClass::getFiles(QString col_name, const QString& query)
{
	QList<DBFileInfo>ret_list;
	try
	{
		if(setCurrentCollection(col_name))
		{
			checkFiles(col_name);

			mn::auto_ptr<mn::DBClientCursor> cursor = db_connect->query(ns.toStdString(),mn::fromjson(query.toStdString()));

			while(cursor->more())
			{
				mn::BSONObj bo = cursor->next();
				ret_list.push_back(DBFileInfo(bo.getStringField("fileName"), bo.getStringField("in_path"), bo.getStringField("logfile"),bo.getStringField("dv_status")));
			}
		}
	}
	catch(boost::exception& exp)
	{
		makeErrorMsg("Ошибка запроса списка файлов из БД. " + QString(boost::diagnostic_information(exp).c_str()));
	}
	catch(std::exception& exp)
	{
		makeErrorMsg("Ошибка запроса списка файлов из БД. " + QString(exp.what()));
	}
	return ret_list;
}

void DBMClass::checkFiles(const QString& col_name)
{
	try{
		setCurrentCollection(col_name);
		mn::auto_ptr<mn::DBClientCursor> cursor = db_connect->query(ns.toStdString(),mn::Query());

		while(cursor->more())
		{
			mn::BSONObj bo = cursor->next();

			QString host = QString(bo.getStringField("host")).remove(QRegExp(":.*"));
			QString fname = bo.getStringField("fileName");
			QString in_path = bo.getStringField("in_path");
			QString log_file = bo.getStringField("logfile");
			QString dv_file = bo.getStringField("dv_status");
	
			QString fullFileName = QString("%1%2/%3").arg(instruments::fullPath(lc_th.protPath())).arg(in_path.isEmpty() ? "" : "/"+in_path).arg(fname);
			if(!QFile::exists(fullFileName) && !download_files.contains(fullFileName))
			{
				download_files.push_back(fullFileName);
				
				MyRemoteFile rem_file(col_name, host, fname, in_path);

				QString app_dir = QCoreApplication::applicationDirPath();

				if(!QFile::exists(QString("%1/%2").arg(instruments::fullPath(lc_th.logPath())).arg(log_file)))
					rem_file.logFile = log_file;
				
				if(!QFile::exists(QString("%1/%2").arg(instruments::fullPath(lc_th.dvPath())).arg(dv_file)))
					rem_file.dvFile = dv_file;

				lc_th.setHostLogFilePath(rem_file);

				if(!lc_th.isRunning())
					lc_th.start();
			}
		}
	}
	catch(boost::exception& exp)
	{
		makeErrorMsg("Ошибка проверки списка файлов. "+QString(boost::diagnostic_information(exp).c_str()));
	}
	catch(std::exception& exp)
	{
		makeErrorMsg("Ошибка проверки списка файлов. "+QString(exp.what()));
	}
}

std::string DBMClass::makeConfig(int version, const srv_id_map& db_servers)
{
	try
	{
		QString cnfg = QString("{_id: \"%1\",version:%2,members: [").arg(replset).arg(++version);

		for(srv_id_map::iterator itr = db_servers.begin(); itr != db_servers.end(); itr++)
			cnfg += QString("{_id: %1, host: \"%2\",%3},").arg(itr.key()).arg(itr.value()).arg((itr.value() == arbiter) ? "arbiterOnly: true" : "priority:1");//Нулевой индентификатор соотвествует арбитру БД

		cnfg.chop(1);
		cnfg += "]}";

		return cnfg.toStdString();
	}
	catch(boost::exception& exp)
	{
		makeErrorMsg("DBMClass::makeConfig()" + QString(boost::diagnostic_information(exp).c_str()));
	}
	catch(std::exception& exp)
	{
		makeErrorMsg("НЕИЗВЕСТНАЯ ОШИБКА! в функции DBMClass::makeConfig()" + QString(exp.what()));
	}
	return "";
}
void DBMClass::reconfigRS(QStringList db_servers)
{
	if(local)
		return;
	try
	{
		db_servers.removeDuplicates();//на всяк случай

		if(db_servers.count() < 3)
		{
			if(!arb_proc)
				createArbiter(db_servers);
			else
				db_servers.push_front(arbiter);
		}

		if(db_client_rs->connect())
			db_connect = &db_client_rs->masterConn();
		else
			throw std::exception("Нет доступных серверов баз данных.");

		mn::BSONObj info_bo;
		
		//Читаем из БД прошлый конфиг///////////////////////////////////////////////
		mn::auto_ptr<mn::DBClientCursor> cursor = db_connect->query("local.system.replset", mn::Query());

		if(cursor->more())
		{
					
			srv_id_map old_srv_map;
			QStringList old_servers;

			mn::BSONObj tmp_bo = cursor->next();

			foreach(mn::BSONElement el,tmp_bo.getField("members").Array())
			{
				QString host = el.Obj().getStringField("host");
				old_srv_map.insert(el.Obj().getIntField("_id"),host);
				old_servers.push_back(host);
			}		

			//////////////////////////////////////////////////////////////////////////
			//Если список серверов не изменился, конфигурацию не обновляем
			if(db_servers != old_servers)
			{	
				srv_id_map new_srv_map;
				int cur_free_id = 0;
				new_srv_map.insert(0, arbiter);

				//Создаем список пар адресов серверов с их индексами в конфигурации
				for(int i =1; i < db_servers.count(); ++i)
				{
					QString host = db_servers[i];
					int host_id = old_srv_map.key(host,-1);
					//Если сервер присутствовал в предыдущей конфигурации и оставляем ему тот же индекс,
					//иначе ищем первый свободный индекс и под ним добавляем новый адрес сервера в конфигурацию
					if(host_id != -1) 
						new_srv_map.insert(host_id,host);
					else
					{
						bool cont_flag = true;
						while(cont_flag)//ищем первый свободный индекс
							cont_flag = old_srv_map.contains(++cur_free_id);

						new_srv_map.insert(cur_free_id,host);
					}
				}

				if(!db_connect->runCommand("admin",BSON("replSetReconfig" << mn::fromjson(makeConfig(tmp_bo.getIntField("version"),new_srv_map).c_str())),info_bo))
					throw std::exception(info_bo.toString().c_str());
			}
		}
	}
	catch(boost::exception& exp)
	{
		makeErrorMsg("Ошибка обновления конфигурации БД. "+QString(boost::diagnostic_information(exp).c_str()));
	}
	catch(std::exception& exp)
	{
		makeErrorMsg("Ошибка обновления конфигурации БД. "+QString(exp.what()));
	}
	catch(...)
	{
		makeErrorMsg("Ошибка обновления конфигурации БД. Неизвестная ошибка!");
	}
}

void DBMClass::fileDownLoaded(QString fileName)
{
	try
	{
		download_files.removeAll(fileName);
	}
	catch(std::exception& exp)
	{
		makeErrorMsg("DBMClass::fileDownLoaded()" + QString(exp.what()));
	}
	catch(...)
	{
		makeErrorMsg("НЕИЗВЕСТНАЯ ОШИБКА! в функции DBMClass::fileDownLoaded()");
	}
}

void DBMClass::createArbiter(QStringList& servers)
{
	try
	{
		if(arb_proc)
			return;

		int arb_port = mongodb_port + 1;
		QString arb_db_path = QString("%1/arbiter/db").arg(mongo_app_path);
		arb_proc = std::shared_ptr<DBStartProcess>(new DBStartProcess(mongo_app_path, arb_db_path, arb_port , replset));
		if(arb_proc->startProcess())
		{
			arbiter = QString("%1:%2").arg(db_global_ip).arg(arb_port);
			servers.push_front(arbiter);
		}
		else
			makeErrorMsg("Ошибка запуска процесса арбитра.");
	}
	catch(std::exception& exp)
	{
		makeErrorMsg("DBMClass::createArbiter()" + QString(exp.what()));
	}
	catch(...)
	{
		makeErrorMsg("НЕИЗВЕСТНАЯ ОШИБКА! в функции DBMClass::createArbiter()");
	}
}
