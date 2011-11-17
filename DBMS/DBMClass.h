#pragma once
#ifndef DBMCLASS_H
#define DBMCLASS_H

#include <QtCore>
#include <QMessageBox>
#include <cassert>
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
	DBMClass(QObject* parent=0);
    ~DBMClass(){}
	bool connectToDB(QString _replSet, QString _db, QString col_name, QStringList db_servers);
    QStringList getFilesName(const QString& query);
    void insertData(QString data);
	void checkFiles();
	bool setCurrentCollection(const QString& col);
	void fileDownLoaded(QString fileName){download_files.removeAll(fileName);}
	QString getIP(){return my_ip;}
private:
	QString my_ip;
	QString protFullPath;
	QStringList download_files;
	LogCopyThread lc_th;
	QString ns;
	QString db_name;
	QString cur_col;
	QString replset;
	std::string makeConfig(const QStringList& db_servers);
	mongo::DBClientReplicaSet* db_connect;
public slots:
	void removeFileFromDB(QString err_msg,QString fileName);
	void reconfigRS(QStringList db_servers);
signals:
	void dbError(QString db_err);
	void updateFilesList(QString fileName);
};


#endif // DBMCLASS_H
