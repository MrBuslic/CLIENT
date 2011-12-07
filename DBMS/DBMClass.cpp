#include "DBMClass.h"
#include "../common_functions/instruments.h"
#include <client/gridfs.h>
#include <boost/exception/diagnostic_information.hpp>
#include <boost/exception/exception.hpp>

namespace mn = mongo;

void LogCopyThread::run()
{
	lastError.clear();
	QString protFullPath = QString(QCoreApplication::applicationDirPath()+"\\"+instruments::logsPath()).replace("/","\\");
	while(files.count()!=0)
	{
		MyRemoteFile tmp_f = files.takeFirst();
		QString in_path = "\\\\"+tmp_f.getHostDir()+"\\"+tmp_f.getFileName()+"" ;
		QString out_path = ""+protFullPath+"\\"+tmp_f.getFileName()+"";
		CopyFile(in_path.utf16(),out_path.utf16(),false);
		DWORD dw = GetLastError();
		LPVOID lpMsgBuf;
		if(dw!=0)
		{
			FormatMessage(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,NULL,dw,MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),(LPTSTR) &lpMsgBuf, 0, NULL );
			QString err_msg;
			err_msg.fromStdWString((LPCTSTR)lpMsgBuf);
			emit fileDownloadError(err_msg,tmp_f.getFileName());
		}
		else
			emit fileDownloadFinished(protFullPath+"\\"+tmp_f.getFileName());
	}
}
DBMClass::DBMClass(QObject* parent):
	QObject(parent),
	protFullPath(QString(QCoreApplication::applicationDirPath()+"\\"+instruments::protocolsPath().replace("/","\\")))
	
{
	connect(&lc_th,SIGNAL(fileDownloadFinished(QString)),this,SIGNAL(updateFilesList(QString)));
	connect(&lc_th,SIGNAL(fileDownloadError(QString,QString)),this,SLOT(removeFileFromDB(QString,QString)));
	
}
bool DBMClass::connectToDB(QString _replSet, QString _db, QString col_name, QStringList db_servers)
{
	replset = _replSet;
	db_name = _db;
	int available_servers_count;
	try{
		my_ip = instruments::getMyCurrentIP()+":27017";
		
		std::vector<mn::HostAndPort> servers;

		if(db_servers.count()==0)
			db_servers.push_back(my_ip);
		for(int i=0;i<db_servers.size();i++)
			servers.push_back(mn::HostAndPort(db_servers.at(i).toStdString()));
		std::string errmsg;
		available_servers_count = servers.size();
	
		db_connect = new mn::DBClientReplicaSet(_replSet.toStdString(), servers);
		db_connect->isFailed();

		if(!db_connect->connect())
		{
			mn::BSONObj info_bo;
			mn::DBClientConnection tmp_connect;
			for(std::vector<mn::HostAndPort>::iterator i = servers.begin();i!=servers.end();i++)
			{
				if(!tmp_connect.connect(i->toString(true),errmsg))
					available_servers_count-=1;
				else
				{
					tmp_connect.runCommand("admin",BSON("replSetInitiate"<<mn::fromjson(makeConfig(0,db_servers))),mn::BSONObj());
					
					while(!QString(info_bo.toString().c_str()).contains("PRIMARY"))
					{
						Sleep(200);
						tmp_connect.runCommand("admin",mn::fromjson("{replSetGetStatus:1}"),info_bo);
					}

					break;
				}
			}
		}
		if(available_servers_count == 0)
			throw std::exception("Ошибка подключения к базе данных. Нет доступных серверов баз данных.");
		else
			return setCurrentCollection(col_name);
	}
	catch(boost::exception& exp)
	{
		emit dbError("Ошибка подключения к базе данных."+QString(boost::diagnostic_information(exp).c_str()));
	}
	catch(std::exception& exp)
	{
		emit dbError("Ошибка подключения к базе данных."+QString(exp.what()));
	}
	return false;
}

QStringList DBMClass::getFilesName(const QString& query)
{

	QStringList ret_list;
	try{
		checkFiles();
		mn::auto_ptr<mn::DBClientCursor> cursor = db_connect->query(ns.toUtf8().data(),mn::fromjson(query.toUtf8().data()));
		while(cursor->more())
		{
			QString fname(tr(cursor->next().getStringField("fileName")));
			if(!download_files.contains(protFullPath+"\\"+fname))
				ret_list.push_front(fname);
		}
	}
	catch(boost::exception& exp)
	{
		emit dbError("Ошибка запроса списка файлов из БД."+QString(boost::diagnostic_information(exp).c_str()));
	}
	catch(std::exception& exp)
	{
		emit dbError("Ошибка запроса списка файлов из БД."+QString(exp.what()));
	}
	return ret_list;
}
void DBMClass::insertData(QString data)
{
	try{
		if(!db_connect->isFailed())
			db_connect->insert(ns.toUtf8().data(),mn::fromjson(data.toUtf8().data()));
	}
	catch(boost::exception& exp)
	{
		emit dbError(boost::diagnostic_information(exp).c_str());
	}
	catch(std::exception& exp)
	{
		emit dbError(exp.what());
	}
}
void DBMClass::checkFiles()
{
	try{
		if(db_connect->isFailed())
			return throw std::exception("Ошибка проверки списка файлов. Сервер БД не доступен.");
		mn::auto_ptr<mn::DBClientCursor> cursor = db_connect->query(ns.toUtf8().data(),mn::Query());
		QString fname;
		while(cursor->more())
		{
			mn::BSONObj bo = cursor->next();
			fname = tr(bo.getStringField("fileName"));
			QString host = tr(bo.getStringField("host"))+ "\\" + tr(bo.getStringField("protInternalPath"));

			if(!QFile::exists(protFullPath+"\\"+fname) || download_files.contains(protFullPath+"\\"+fname))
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
		emit dbError("Ошибка проверки списка файлов."+QString(boost::diagnostic_information(exp).c_str()));
	}
	catch(std::exception& exp)
	{
		emit dbError("Ошибка проверки списка файлов."+QString(exp.what()));
	}
}

std::string DBMClass::makeConfig(int version,QStringList db_servers)
{
	QString cnfg = "{_id: \""+replset+"\",version:"+QString::number(++version)+",members: [";
	char buffer [10];
	db_servers.removeOne(my_ip);
	cnfg += "{_id: 0, host: \""+my_ip+"\",priority:1,votes:1},";
	for(int i =0;i<db_servers.size();i++) 
		cnfg +="{_id: "+QString::number(i+1)+", host: \""+db_servers[i]+"\",priority:1},";
	cnfg.chop(1);
	cnfg+="]}";
	return cnfg.toStdString();
}
void DBMClass::reconfigRS(QStringList db_servers)
{
	try{
		mn::BSONObj info_bo;
		/*if(db_connect->isFailed()) 
				return throw std::exception("Ошибка обновления конфигурации БД. Сервер БД не доступен.");*/
		mn::auto_ptr<mn::DBClientCursor> cursor = db_connect->query("local.system.replset",mn::Query());
		if(cursor->more())
		{
			QStringList old_server_list;
			db_servers.removeDuplicates();//при отключении отладки сервер не удаляет клиента, для себя сделал, да и на крайний случай ^__^
			db_servers.sort();
			mn::BSONObj tmp_bo = cursor->next();
			std::vector<mn::BSONElement> hosts_vect = tmp_bo.getField("members").Array();
			for(int i=0; i<hosts_vect.size();i++)
				old_server_list.push_back(hosts_vect.at(i).Obj().getStringField("host"));
			old_server_list.sort();
			if(!(old_server_list.join(",") == db_servers.join(",")))
			{
				//db_connect->runCommand("admin",BSON("replSetReconfig"<<mn::fromjson(makeConfig(tmp_bo.getIntField("version"),QStringList()).c_str())),info_bo); Нужна для работы более чем с двумя клиентами базы
				db_connect->runCommand("admin",BSON("replSetReconfig"<<mn::fromjson(makeConfig(tmp_bo.getIntField("version"),db_servers).c_str())),info_bo);
			}
		}
	}
	catch(boost::exception& exp)
	{
		emit dbError("Ошибка обновления конфигурации БД."+QString(boost::diagnostic_information(exp).c_str()));
	}
	catch(std::exception& exp)
	{
		emit dbError("Ошибка обновления конфигурации БД."+QString(exp.what()));
	}
}
bool DBMClass::setCurrentCollection(const QString& col)
{
	try{
		if(db_connect->isFailed())
		{
			throw std::exception("Ошибка смены текущей коллекции(таблицы) БД.\nСервер БД не доступен.");
			return false;
		}
		ns = db_name+"."+col;
		cur_col = col;
		if(!db_connect->exists(ns.toUtf8().data()))
			db_connect->createCollection(ns.toUtf8().data());
		return true;
	}
	catch(boost::exception& exp)
	{
		emit dbError("Ошибка смены текущей коллекции(таблицы) БД."+QString(boost::diagnostic_information(exp).c_str()));
		return false;
	}
	catch(std::exception& exp)
	{
		emit dbError("Ошибка смены текущей коллекции(таблицы) БД."+QString(exp.what()));
		return false;
	}
}
void DBMClass::removeFileFromDB(QString err_msg,QString fileName)
{
	try{
		throw std::exception("Ошибка копирования файла: "+fileName.toAscii()+"\n"+err_msg.toAscii());

		QString query = "{fileName:\""+fileName+"\"}";
		db_connect->remove(ns.toUtf8().data(),mn::fromjson(query.toUtf8().data()));
	}
	catch(boost::exception& exp)
	{
		emit dbError("Ошибка копирования файла: "+QString(boost::diagnostic_information(exp).c_str()));
	}
	catch(std::exception& exp)
	{
		emit dbError("Ошибка копирования файла: "+QString(exp.what()));
	}
}
/*BSONObj DBMClass::makeBSONObj(QVariantMap values)
{
	BSONObjBuilder b;
	for(QVariantMap::iterator i = values.begin(); i!=values.end();i++)
	{
		if(i.value().toMap().count()>0) 
			b.append(i.key().toStdString(),makeBSONObj(i.value().toMap()));
		else
		{
			if(i.value().canConvert(QVariant::Int))
				b.append(i.key().toUtf8().data(),i.value().toInt());
			else
				b.append(i.key().toUtf8().data(),i.value().toString().toUtf8().data());
		}

	}
	return b.obj();
}*/
