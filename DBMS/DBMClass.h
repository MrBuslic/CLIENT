#pragma once
#ifndef DBMCLASS_H
#define DBMCLASS_H

#include <QtCore>
#include <QMessageBox>

#pragma warning(push)
#pragma warning(disable: 4996)
#pragma warning(disable: 4100)
#include "client/dbclient.h"
#pragma warning(pop)
class MyRemoteFile
{
public:
	MyRemoteFile(QString _host_dir,QString _fname):host_dir(_host_dir),fname(_fname){}
	QString getHostDir(){return host_dir;}
	QString getFileName(){return fname;}
private:
	QString host_dir;
	QString fname;
};
class LogCopyThread : public QThread
{
	Q_OBJECT
public:
	void setHostLogFilePath(const QString& protPath,const QString& fname)
	{
		files.append(MyRemoteFile(protPath,fname));
	}
	void run();
private:
	QString lastError;
	QList<MyRemoteFile> files;
signals:
	void fileDownloadError(QString err_msg,QString fileName);
	void fileDownloadFinished(QString fileName);
};
class DBMClass : public QObject
{
	Q_OBJECT
public:
	DBMClass(QString _replSet = "logs",QString db_name = "mkpa",QString col_name = "logs",QStringList db_servers = QStringList(),QObject* parent=0);
    ~DBMClass(){}
    QStringList getFilesName(const QString& query);
    void insertData(QString data);
	void checkFiles();
	void setCurrentCollection(const std::string& col);
	void fileDownLoaded(QString fileName){download_files.removeAll(fileName);};
	QString getIP(){return my_ip;}
private:
	QString my_ip;
	QString protFullPath;
	QStringList download_files;
	LogCopyThread lc_th;
	std::string ns;
	std::string db_name;
	std::string cur_col;
	std::string replset;
	std::string makeConfig(const QStringList& db_servers);
	mongo::DBClientReplicaSet* db_connect;
public slots:
	void removeFileFromDB(QString err_msg,QString fileName);
	void reconfigRS(QStringList db_servers);
signals:
	void updateFilesList(QString fileName);
};


#endif // DBMCLASS_H
