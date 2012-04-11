#pragma once
#ifndef DBMCLASS_H
#define DBMCLASS_H

#include <QtCore>
#include <QMessageBox>
#include "client/dbclient.h"
#include "../common_functions/instruments.h"
///Список сокращений
///БД - база данных
/**
 *!\class MyRemoteFile
 *	\brief Запрашиваемый файл на удаленном компьютере
 */
struct MyRemoteFile
{
	///Конструктор структура MyRemoteFile
	MyRemoteFile(QString _col_name, QString _host, QString _fname, QString _in_path)
		:col_name(_col_name), host(_host), fname(_fname), in_path(_in_path), log_file(""), dv_file("")
	{}
	QString host;
	QString fname;
	QString in_path;
	QString col_name;
	QString log_file;
	QString dv_file;
};

struct DBFileInfo
{
	DBFileInfo(QString _fileName="", QString _internalPath="", QString _logFile="", QString _dvFile="")
		:fileName(_fileName), internalPath(_internalPath), logFile(_logFile), dvFile(_dvFile)
	{}
	QString fileName;
	QString internalPath;
	QString logFile;
	QString dvFile;
};

/**
 *!\class LogCopyThread
 *	\brief Поток загрузки файлов с удаленных компьютеров
 */
class LogCopyThread : public QThread
{
	Q_OBJECT
public:
	void setOutPaths(QString _prot_path, QString _log_path, QString _dv_path);
	/**
	 *	\brief Добавление файла в список загрузки
	 *	\param protPath - Путь до файла(с ip)
	 *  \param fname - имя файла
	 */
	void setHostLogFilePath(MyRemoteFile rem_file)
	{
		files.append(rem_file);

	}
	/**
	 *	\brief Запустить поток
	 *
	 */
	void run();
	QString protPath() const
	{
		return prot_path;
	}
	QString logPath() const
	{
		return log_path;
	}
	QString dvPath() const
	{
		return dv_path;
	}
private:
	QString prot_path;
	QString log_path;
	QString dv_path;
	bool copyFile(QString f_name, QString in_dir, QString& err_msg, QString out_dir);
	///Список загружаемых файлов
	QList<MyRemoteFile> files;
signals:
	/**
	*	\brief Сигнал ошибки загрузки файла
	*	\param err_msg - сообщение об ошибке
	*	\param fileName - имя файла
	*/
	void fileDownloadError(QString col_name, QString err_msg, QString fileName);
	/**
	*	\brief Сигнал завершения загрузки файла
	*	\param path - путь до файла на удаленном компьютере
	*	\param fileName - имя файла
	*/
	void fileDownloadFinished(QString path, QString fileName/*, QString log_file, QString dv_file*/);
};
class DBStartProcess
{
public:
        DBStartProcess(QString mongo_path, QString db_path, int db_port, QString _repl_set="")
			:port(db_port),
				repl_set(_repl_set),
				db(instruments::fullPath(db_path)),
				app_path(instruments::fullPath(mongo_path))
		{}
        ~DBStartProcess()
        {
                proc.close();

				QDir dir(db);
				if(dir.exists())
				{
					dir.remove("mongod.LOCK");
					foreach(QString f_name, dir.entryList(QStringList() << "local.*",QDir::Files))
					   dir.remove(f_name);
				}
        }
        //Запуск процесса арбитра БД
        bool startProcess()
        {
                QDir dir(db);
				if(dir.exists())
				{
					dir.remove("mongod.LOCK");
					foreach(QString f_name, dir.entryList(QStringList() << "local.*",QDir::Files))
					   dir.remove(f_name);
				}
				else
					dir.mkpath(db);

                QString commandStr = QString("\"%1/mongod.exe\" %2 --logpath \"%3/mongodb.log\" --dbpath  \"%3\"  --port %4").arg(app_path).arg(repl_set.isEmpty() ? "" : "--replSet logs").arg(db).arg(port);
                proc.start(commandStr);
                return proc.waitForStarted(3000);
        }
private:
		QString app_path;
        QString repl_set;
        QProcess proc;
        int port;
        QString db;
};
/**
 *!\class DBMClass
 *	\brief Управление БД
 * 
 */
class DBMClass
{
public:
	///Конструктор класса DBMClass
	DBMClass(QObject* parent);
	~DBMClass();
	typedef QMap<int,QString> srv_id_map;
	void setOptions(QString _db_path, QString mongo_app, int port, QString protocolPath, QString log_path, QString dv_path);
	/**
	 *	\brief Подключение к БД
	 *	\param _replSet - имя репликационной группы
	 *	\param _db - имя БД
	 *	\param db_servers - список серверов
	 *	\return Результат подключения
	 */
	bool connectToDB(QString _replSet, QString _db, QStringList db_servers);
  // QStringList filesCommonName(QString col_name, const QString& query);
   QList<DBFileInfo> getFiles(QString col_name, const QString& query);
	/**
	 *	\brief Вставляет данные в БД
 	 *	\param col_name - имя коллекции
	 *	\param data - данные
	 */
    bool insertData(QString col_name, QString data);
	/**
	 *	\brief Удаление файла из списка загружаемых при его загрузке
	 *	\param fileName - имя файла
	 */
	void fileDownLoaded(QString fileName);
	/**
	 *	\brief Обновление конфигурации
	 *	\param db_servers - список серверов БД
	 */
	void reconfigRS(QStringList db_servers);
	/**
	 *	\brief Удаление файла из БД
 	 *	\param col_name - имя коллекции
	 *	\param err_msg - сообщение об ошибке
 	 *	\param fileName - имя файла
	 *  \return Флаг успешности выполнения операции
	 */
	bool removeFileFromDB(QString col_name, QString err_msg, QString fileName);
	/**
	 *	\brief Создание коллекции(таблицы) БД
 	 *	\param col_name - имя коллекции
	 *  \return Флаг успешности выполнения операции
	 */
	bool createCollection(QString col_name);
	/**
	 *	\brief Удаление коллекции(таблицы) БД
 	 *	\param col_name - имя коллекции
	 *  \return Флаг успешности выполнения операции
	 */
	bool removeCollection(QString col_name);
	/**
	 *	\brief Проверка наличия файлов
	 *	При отсутствии файла на компьютере формируется запрос его загрузки
	 *	с удаленного компьютера, добавившего этот файл в базу
	 */
	void checkFiles(const QString& col_name);
	bool hasCollection(const QString& col_name);
	QString getGlobalAddr()
	{
		return QString("%1:%2").arg(db_global_ip).arg(mongodb_port);
	}
	DBFileInfo getFileInfo(QString col_name, QString f_name);
private:
	QString protocol_path;
	void createArbiter(QStringList& servers);
	int mongodb_port;
	QString mongo_app_path;
	QString db_path;
	QString db_global_ip;
	mongo::DBClientReplicaSet* db_client_rs;
	DBStartProcess* db_proc;
	DBStartProcess* arb_proc ;
	bool local;
	/**
	 *	\brief Смена текущей коллекции
	 *	\param col_name - имя коллекции
 	 *  \return Флаг успешности выполнения операции
	 */
	bool setCurrentCollection(QString col_name);
	///Список путей к директориям с файлами связанными с таблицами БД
	QMap<QString,QString> path_map;
	//Объект принимающий сообщения об ошибках
	QObject* mainObject;
	///Список загружаемых файлов
	QStringList download_files;
	///Поток загрузки файлов с удаленных компьютеров
	LogCopyThread lc_th;
	///Пространство имен БД(имя базы данных + имя коллекции)
	QString ns;
	///Имя БД
	QString db_name;
	///Имя репликационной группы
	QString replset;
	///Объект подключения к БД с репликацией данных
	QString arbiter;
	mongo::DBClientConnection* db_connect;
	/**
	 *	\brief Функция создания конфигурации для репликации БД
	 *	\param version - номер новой версии конфигурации
 	 *	\param db_servers - список серверов БД
	 *	\return Строка конфигурации
	 */
	std::string makeConfig(int version, const srv_id_map& db_servers);
	void makeErrorMsg(QString err_str)
	{
		QMetaObject::invokeMethod(mainObject,"addProtocol",Qt::DirectConnection,Q_ARG(QString,err_str));
	}
};

#endif // DBMCLASS_H
