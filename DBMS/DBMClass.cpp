
///Работа с базой данных
#include "DBMClass.h"
#include <client/gridfs.h>
#include <boost/exception/diagnostic_information.hpp>
#include <boost/exception/exception.hpp>
#include "../common_functions/instruments.h"
namespace mn = mongo;

void LogCopyThread::run()
{
	lastError.clear();
	QString protFullPath = QString(QCoreApplication::applicationDirPath()+"\\"+instruments::protocolsPath()).replace("/","\\");
	while(files.count()!=0)
	{
		MyRemoteFile tmp_f = files.takeFirst();
		QString in_path = "\\\\"+tmp_f.getHostDir()+"\\"+tmp_f.getFileName();
		QString out_path = protFullPath+"\\"+tmp_f.getFileName();
		CopyFile(in_path.utf16(), out_path.utf16(), false);
		
		DWORD dw = GetLastError();
		LPVOID lpMsgBuf = NULL;

		QString err_msg = "";
		if(dw!=0)
		{
			FormatMessage(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, NULL, dw, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),(LPTSTR) &lpMsgBuf, 0, NULL );
			err_msg.fromStdWString((LPCTSTR)lpMsgBuf);
			emit fileDownloadError(err_msg,tmp_f.getFileName());
		}
		else
			emit fileDownloadFinished(protFullPath,tmp_f.getFileName());
	}
}
DBMClass::DBMClass(QObject* parent):
	mainObject(parent),
	protFullPath(QString(QCoreApplication::applicationDirPath()+"\\"+instruments::protocolsPath()).replace("/","\\")),
	db_connect(NULL)
{
	QObject::connect(&lc_th, SIGNAL(fileDownloadFinished(QString,QString)),		parent, SIGNAL(updateFilesList(QString,QString)));
	QObject::connect(&lc_th, SIGNAL(fileDownloadError(QString,QString)),		parent, SLOT(removeFileFromDB(QString,QString)));
	
}
bool DBMClass::connectToDB(QString _replSet, QString _db, QString col_name, QStringList db_servers)
{
	replset = _replSet;
	db_name = _db;

	int available_servers_count;
	try{
		std::vector<mn::HostAndPort> servers;

		srv_id_map tmp_srv_map;

		db_servers.removeDuplicates();

		for(int i=0;i<db_servers.size();i++)
		{
			servers.push_back(mn::HostAndPort(db_servers[i].toStdString()));
			tmp_srv_map.insert(i,db_servers[i]);
		}
		std::string errmsg;
		available_servers_count = servers.size();
	
		db_connect = new mn::DBClientReplicaSet(_replSet.toStdString(), servers); //Если параметры репликации не установлены делаем их инициализацию
		mn::BSONObj info_bo;
		if(!db_connect->connect())
		{
			mn::DBClientConnection tmp_connect;

			mn::BSONObj config_obj = mn::fromjson(makeConfig(0, tmp_srv_map));
			for(std::vector<mn::HostAndPort>::iterator i = servers.begin(); i!=servers.end();i++)
			{
				bool is_connected = tmp_connect.connect(i->toString(true), errmsg);
				bool init_rs = false;
				if(is_connected)
					init_rs = tmp_connect.runCommand("admin",BSON("replSetInitiate" << config_obj),info_bo);

				if(!is_connected || !init_rs)
					available_servers_count -= 1;
			}
		}
		else
			reconfigRS(db_servers);
		Sleep(10000);
		if(available_servers_count == 0 || !db_connect->connect())//Повторная проверка на подключение
			makeErrorMsg("Ошибка подключения к базе данных. Нет доступных серверов баз данных.");
		else
		{
			//db_connect->runCommand("admin",BSON("replSetReconfig" << mn::fromjson(makeConfig(tmp_bo.getIntField("version"),servers_map).c_str())),info_bo);
			return setCurrentCollection(col_name);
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

QStringList DBMClass::getFilesName(const QString& query)
{
	QStringList ret_list;
	try{
		if(db_connect == NULL)
			throw std::exception("Ошибка запроса списка файлов из БД. Отсутствует подключение к БД.");
		checkFiles();
		mn::auto_ptr<mn::DBClientCursor> cursor = db_connect->query(ns.toStdString(),mn::fromjson(query.toStdString()));
		while(cursor->more())
		{
			QString fname(cursor->next().getStringField("fileName"));
			if(!download_files.contains(protFullPath+"\\"+fname))
				ret_list.push_front(fname);
		}
	}
	catch(boost::exception& exp)
	{
		makeErrorMsg("Ошибка запроса списка файлов из БД. "+QString(boost::diagnostic_information(exp).c_str()));
	}
	catch(std::exception& exp)
	{
		makeErrorMsg("Ошибка запроса списка файлов из БД. "+QString(exp.what()));
	}
	return ret_list;
}
void DBMClass::insertData(QString data)
{
	try
	{
		if(db_connect == NULL)
			throw std::exception("Ошибка записи данных в БД. Отсутствует подключение к БД.");
		db_connect->insert(ns.toStdString(),mn::fromjson(data.toStdString()));
	}
	catch(boost::exception& exp)
	{
		makeErrorMsg(boost::diagnostic_information(exp).c_str());
	}
	catch(std::exception& exp)
	{
		makeErrorMsg(exp.what());
	}
}
void DBMClass::checkFiles()
{
	try{
		if(db_connect == NULL)
			throw std::exception("Ошибка проверки списка файлов. Отсутствует подключение к БД.");
		mn::auto_ptr<mn::DBClientCursor> cursor = db_connect->query(ns.toStdString(),mn::Query());
		QString fname;
		while(cursor->more())
		{
			mn::BSONObj bo = cursor->next();
			fname = bo.getStringField("fileName");
			QString host = QString("%1\\%2").arg(QString(bo.getStringField("host")).remove(QRegExp(":.*"))).arg(bo.getStringField("protInternalPath"));

			if(!QFile::exists(protFullPath+"\\"+fname) && !download_files.contains(protFullPath+"\\"+fname))
			{
				download_files.push_back(protFullPath+"\\"+fname);
				lc_th.setHostLogFilePath(host,fname);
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
	QString cnfg = QString("{_id: \"%1\",version:%2,members: [").arg(replset).arg(++version);

	for(srv_id_map::iterator itr = db_servers.begin(); itr != db_servers.end(); itr++)
		cnfg += QString("{_id: %1, host: \"%2\",%3},").arg(itr.key()).arg(itr.value()).arg((itr.key() == 0) ? "arbiterOnly: true" : "priority:1");//Нулевой индентификатор соотвествует арбитру сервера

	cnfg.chop(1);
	cnfg += "]}";

	return cnfg.toStdString();
}

void DBMClass::reconfigRS(QStringList db_servers)
{
	try
	{
		db_servers.removeDuplicates();

		mn::BSONObj info_bo;
		mn::auto_ptr<mn::DBClientCursor> cursor = db_connect->query("local.system.replset", mn::Query());

		if(cursor->more())
		{
			mn::BSONObj tmp_bo = cursor->next();
			std::vector<mn::BSONElement> hosts_vect = tmp_bo.getField("members").Array();
			srv_id_map old_srv_map;
			
			QStringList old_config;
		
			for(int i=0; i<hosts_vect.size(); ++i)
			{
				QString host = hosts_vect[i].Obj().getStringField("host");
				old_srv_map.insert(hosts_vect[i].Obj().getIntField("id"),host);
				old_config.push_back(host);
			}

			//Если список серверов не изменился, конфигурацию не обновляем
			bool need_updated = true;
			
			int n = db_servers.count();

			if(n == old_config.count())
			{
				for(int i =0; i<n; ++i)
				{
					need_updated = (old_config[i] != db_servers[i]);
					if(need_updated)
						break;
				}
			}
			/////////////////////////////////////
			if(need_updated)
			{
				srv_id_map new_srv_map;
				int cur_free_id = 0;
				new_srv_map.insert(0, db_servers[0]);
				//Создаем список пар адресов серверов с их индексами в конфигурации
				for(int i =1; i < n; ++i)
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
}
bool DBMClass::setCurrentCollection(const QString& col)
{
	try{
		if(db_connect == NULL)
			throw std::exception("Ошибка смены текущей коллекции(таблицы) БД. Отсутствует подключение к БД.");
		cur_col = col;
		ns = db_name + "." + col;
		if(!db_connect->exists(ns.toStdString()))
			db_connect->createCollection(ns.toStdString());
		return true;
	}
	catch(boost::exception& exp)
	{
		makeErrorMsg("Ошибка смены текущей коллекции(таблицы) БД. "+QString(boost::diagnostic_information(exp).c_str()));
	}
	catch(std::exception& exp)
	{
		makeErrorMsg("Ошибка смены текущей коллекции(таблицы) БД. "+QString(exp.what()));
	}
	return false;
}
void DBMClass::removeFileFromDB(QString err_msg,QString fileName)
{
	try{
		if(db_connect == NULL)
			throw std::exception("Ошибка удаления данных из БД. Отсутствует подключение к БД.");
		makeErrorMsg("Ошибка копирования файла: "+fileName.toAscii()+"\n"+err_msg.toAscii());

		QString query = "{fileName:\""+fileName+"\"}";
		db_connect->remove(ns.toStdString(),mn::fromjson(query.toStdString()));
	}
	catch(boost::exception& exp)
	{
		makeErrorMsg("Ошибка удаления данных из БД: "+QString(boost::diagnostic_information(exp).c_str()));
	}
	catch(std::exception& exp)
	{
		makeErrorMsg("Ошибка удаления данных из БД: "+QString(exp.what()));
	}
}
