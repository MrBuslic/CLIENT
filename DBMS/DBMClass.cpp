#include "DBMClass.h"
#include "../common_functions/instruments.h"
#include <client/gridfs.h>
#include "../logs/logs_model.h"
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
DBMClass::DBMClass(QString _replSet, QString _db, QString col_name, QStringList db_servers,QObject* parent):
	QObject(parent),replset(_replSet.toStdString()),db_name(_db.toStdString()),my_ip(instruments::getMyCurrentIP()),
	protFullPath(QString(QCoreApplication::applicationDirPath()+"\\"+instruments::protocolsPath().replace("/","\\")))
	
{
	connect(&lc_th,SIGNAL(fileDownloadFinished(QString)),this,SIGNAL(updateFilesList(QString)));
	connect(&lc_th,SIGNAL(fileDownloadError(QString,QString)),this,SLOT(removeFileFromDB(QString,QString)));
	
	std::vector<mn::HostAndPort> servers;

	if(db_servers.count()==0)
		db_servers.push_back(my_ip+":27017");
	foreach(QString tmp_srv,db_servers)
		servers.push_back(mn::HostAndPort(tmp_srv.toStdString()));
	std::string errmsg;
	int available_servers_count = servers.size();
	try{
		db_connect = new mn::DBClientReplicaSet(_replSet.toStdString(), servers);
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
					tmp_connect.runCommand("admin",BSON("replSetInitiate"<<mn::fromjson(makeConfig(db_servers))),info_bo);
					break;
				}
			}
		}
		if(available_servers_count == 0)
			LOGSMODEL::Instance().addProtocol("Ошибка подключения к базе данных.\nНет доступных серверов баз данных.");
		else
			setCurrentCollection(col_name.toStdString());
	}
	catch(boost::exception& exp)
	{
		LOGSMODEL::Instance().addProtocol("Ошибка подключения к базе данных."+QString(boost::diagnostic_information(exp).c_str()));
	}
	catch(std::exception& exp)
	{
		LOGSMODEL::Instance().addProtocol("Ошибка подключения к базе данных."+QString(exp.what()));
	}
}

QStringList DBMClass::getFilesName(const QString& query)
{

	QStringList ret_list;
	try{
		checkFiles();
		mn::auto_ptr<mn::DBClientCursor> cursor = db_connect->query(ns,mn::fromjson(query.toUtf8().data()));
		while(cursor->more())
		{
			QString fname(tr(cursor->next().getStringField("fileName")));
			if(!download_files.contains(protFullPath+"\\"+fname))
				ret_list.push_front(fname);
		}
	}
	catch(boost::exception& exp)
	{
		LOGSMODEL::Instance().addProtocol("Ошибка запроса списка файлов из БД."+QString(boost::diagnostic_information(exp).c_str()));
	}
	catch(std::exception& exp)
	{
		LOGSMODEL::Instance().addProtocol("Ошибка запроса списка файлов из БД."+QString(exp.what()));
	}
    return ret_list;
}
void DBMClass::insertData(QString data)
{
	try{
		if(!db_connect->isFailed())
			db_connect->insert(ns,mn::fromjson(data.toUtf8().data()));
	}
	catch(boost::exception& exp)
	{
		LOGSMODEL::Instance().addProtocol(boost::diagnostic_information(exp).c_str());
	}
	catch(std::exception& exp)
	{
		LOGSMODEL::Instance().addProtocol(exp.what());
	}
}
void DBMClass::checkFiles()
{
	try{
		if(db_connect->isFailed())
			return LOGSMODEL::Instance().addProtocol("Ошибка проверки списка файлов.\nСервер БД не доступен.");
		mn::auto_ptr<mn::DBClientCursor> cursor = db_connect->query(ns,mn::Query());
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
		LOGSMODEL::Instance().addProtocol("Ошибка проверки списка файлов."+QString(boost::diagnostic_information(exp).c_str()));
	}
	catch(std::exception& exp)
	{
		LOGSMODEL::Instance().addProtocol("Ошибка проверки списка файлов."+QString(exp.what()));
	}
}

std::string DBMClass::makeConfig(const QStringList& db_servers)
{
	std::string cnfg = "{_id: '"+replset+"',members: [";
	char buffer [10];
	for(int i =0;i<db_servers.size();i++) 
		cnfg = cnfg+"{_id: "+itoa(i,buffer,10)+", host: '"+db_servers[i].toStdString()+"',priority:1}";
	cnfg+="]}";
	return cnfg;
}
void DBMClass::reconfigRS(QStringList db_servers)
{
	try{
		mn::BSONObj info_bo;
		if(db_connect->isFailed())
			return LOGSMODEL::Instance().addProtocol("Ошибка обновления конфигурации БД.\nСервер БД не доступен.");
		db_connect->runCommand("admin",BSON("replSetReconfig"<<mn::fromjson(makeConfig(db_servers))),info_bo);
	}
	catch(boost::exception& exp)
	{
		LOGSMODEL::Instance().addProtocol("Ошибка обновления конфигурации БД."+QString(boost::diagnostic_information(exp).c_str()));
	}
	catch(std::exception& exp)
	{
		LOGSMODEL::Instance().addProtocol("Ошибка обновления конфигурации БД."+QString(exp.what()));
	}
}
void DBMClass::setCurrentCollection(const std::string& col)
{
	try{
		if(db_connect->isFailed())
			return LOGSMODEL::Instance().addProtocol("Ошибка смены текущей коллекции(таблицы) БД.\nСервер БД не доступен.");
		ns = db_name+"."+col;
		cur_col = col;
		if(!db_connect->exists(ns))
			db_connect->createCollection(ns);
	}
	catch(boost::exception& exp)
	{
		LOGSMODEL::Instance().addProtocol("Ошибка смены текущей коллекции(таблицы) БД."+QString(boost::diagnostic_information(exp).c_str()));
	}
	catch(std::exception& exp)
	{
		LOGSMODEL::Instance().addProtocol("Ошибка смены текущей коллекции(таблицы) БД."+QString(exp.what()));
	}
}
void DBMClass::removeFileFromDB(QString err_msg,QString fileName)
{
	try{
		LOGSMODEL::Instance().addProtocol("Ошибка копирования файла: "+fileName.toAscii()+"\n"+err_msg);

		QString query = "{fileName:\""+fileName+"\"}";
		db_connect->remove(ns,mn::fromjson(query.toUtf8().data()));
	}
	catch(boost::exception& exp)
	{
		LOGSMODEL::Instance().addProtocol("Ошибка копирования файла: "+QString(boost::diagnostic_information(exp).c_str()));
	}
	catch(std::exception& exp)
	{
		LOGSMODEL::Instance().addProtocol("Ошибка копирования файла: "+QString(exp.what()));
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
