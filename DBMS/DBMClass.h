#pragma once
#ifndef DBMCLASS_H
#define DBMCLASS_H

#include <QtCore>
#include <QMessageBox>
#include "client/dbclient.h"
#include "../common_functions/instruments.h"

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

/**
 *!\class MyRemoteFile
 *	\brief Запрашиваемый файл на удаленном компьютере
 */
struct MyRemoteFile : public DBFileInfo
{

	/**
	*	\brief Конструктор класса MyRemoteFile
	*	\param _col_name - имя коллекции(таблицы) БД
	*	\param _host - Ip - адрес удаленного компьютера
	*	\param fname - имя файла
	*	\param in_path - внутренний путь к протоколу ИОК
	*/
	MyRemoteFile(QString _col_name, QString _host, QString fname, QString in_path) : DBFileInfo(fname, in_path, "", ""), col_name(_col_name), host(_host)
	{}
	///Ip - адрес удаленного компьютера
	QString host;
	///Имя коллекции(таблицы) БД
	QString col_name;
};

/**
 *!\class LogCopyThread
 *	\brief Поток загрузки файлов с удаленных компьютеров
 */
class LogCopyThread : public QThread
{
	Q_OBJECT
public:
	/**
	 *	\brief Задает выходные пути для файлов
	 *	\param _prot_path - путь к файлу протоколу ИОК
	 *	\param _log_path - путь к файлу журналу
	 *	\param _dv_path - путь к файлу состояний устройств
	 */
	void setOutPaths(QString _prot_path, QString _log_path, QString _dv_path);
	/**
	 *	\brief Добавление файла в список загрузки
	 *	\param rem_file - информация о файле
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
	/**
	 *	\brief Выдает путь до протокола ИОК
	 *	\return Путь до протокола ИОК(куда файл будет скопирован)
	 *	
	 */
	QString protPath() const
	{
		return prot_path;
	}
	/**
	 *	\brief Выдает путь до файла журнала
	 *	\return Путь до файла журнала(куда файл будет скопирован)
	 *
	 */
	QString logPath() const
	{
		return log_path;
	}
	/**
	 *	\brief Выдает путь до файла состояний устройств
	 *	\return Путь до файла состояний устройств (куда файл будет скопирован)
	 *
	 */
	QString dvPath() const
	{
		return dv_path;
	}
private:
	///Внутренний путь до файла 
	QString prot_path;
	///Имя файла журнала
	QString log_path;
	///Имя файла состояний устройств
	QString dv_path;
	/**
	 *	\brief Копирование файла с удаленного компьютера
	 *	\param f_name - имя файла протокола ИОК
	 *	\param in_dir - внутренний путь до файла
	 *	\param err_msg - сообщение об ошибке
	 *	\param out_dir - выходная директория
	 *	\return Успешность выполнения копирования
	 */
	bool copyFile(QString f_name, QString in_dir, QString& err_msg, QString out_dir);
	///Список загружаемых файлов
	QList<MyRemoteFile> files;
signals:
	/**
	*	\brief Сигнал ошибки загрузки файла
	*	\param err_msg - сообщение об ошибке
	*	\param fileName - имя файла
	*/
	void fileDownloadError(QString err_msg, QString fileName);
	/**
	*	\brief Сигнал завершения загрузки файла
	*	\param path - путь до файла на удаленном компьютере
	*	\param fileName - имя файла
	*/
	void fileDownloadFinished(QString path, QString fileName);
};

/**
 *!\class DBStartProcess
 *	\brief Процесс запуска базы данных
 */
class DBStartProcess
{
public:
	///Конструктор класса DBStartProcess
	/**
	*	\brief Конструктор класса DBStartProcess
	*	\param mongo_path - путь до приложения БД
	*	\param db_path - путь к БД
	*	\param db_port - порт БД
	*	\param _repl_set - имя группы репликации
	*/
    DBStartProcess(QString mongo_path, QString db_path, int db_port, QString _repl_set = "")
		:port(db_port), repl_set(_repl_set), db(instruments::fullPath(db_path)),
		app_path(instruments::fullPath(mongo_path)) {}
	~DBStartProcess(){proc.terminate();}
	/**
	*	\brief Закрытие процесса БД
	*	
	*/
	void closeProcess()
	{
		proc.terminate();
	} 
	/**
	*	\brief Запуск процесса БД
	*	Удаляет файл блокировки изменений базы данных
	*	\return Успешность запуска прроцесса
	*/
    bool startProcess()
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

		QString commandStr = QString("\"%1/mongod.exe\" %2 --logpath \"%3/mongodb.log\" --dbpath  \"%3\"  --port %4").arg(app_path).arg(repl_set.isEmpty() ? "" : "--replSet logs").arg(db).arg(port);
		proc.start(commandStr);
        return proc.waitForStarted(3000);
    }
private:
		///Путь до приложения БД
		QString app_path;
		///Имя группы репликации данных
        QString repl_set;
		///Процесс
        QProcess proc;
		///Номр порта БД
        int port;
		///Путь к директории с БД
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
	/**
	*	\brief Конструктор класса DBMClass
	*	\param parent - родительский графический объект
	*/
	DBMClass(QObject* parent = 0);
	~DBMClass();
	///Список серверов БД (id - ip)
	typedef QMap<int, QString> srv_id_map;
	/**
	 *	\brief Функция выставления текущих настроек БД (из файла настроек клиента)
	 *	\param _db_path - имя репликационной группы
	 *	\param mongo_app - имя БД
	 *	\param port - порт
	 *	\param protocolPath - путь к файлу протоколу ИОК
	 *	\param log_path - путь к файлу журналу
	 *	\param dv_path - путь к файлу состояний устройств
	 */
	void setOptions(QString _db_path, QString mongo_app, int port, QString protocolPath, QString log_path, QString dv_path);
	/**
	 *	\brief Подключение к БД
	 *	\param _replSet - имя репликационной группы
	 *	\param _db - имя БД
	 *	\param db_servers - список серверов
	 *	\return Результат подключения
	 */
	bool connectToDB(QString _replSet, QString _db, QStringList db_servers);
	/**
	 *	\brief Выдает список структур с информацией по файлам
 	 *	\param col_name - имя коллекции
	 *	\param query - запрос к БД
	 *	\return Список структур с информацией по файлам
	 */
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
	 */
	bool removeFile(QString col_name, QString err_msg, QString fileName);
	/**
	 *	\brief Удаление коллекции(таблицы) БД
 	 *	\param col_name - имя коллекции
	 *  \return Флаг успешности создания коллекции(таблицы)
	 */
	bool createCollection(QString col_name);
	/**
	 *	\brief Создание коллекции(таблицы) БД
 	 *	\param col_name - имя коллекции
	 *  \return Флаг успешности удаления файла
	 */
	bool removeCollection(QString col_name);
	/**
	 *	\brief Проверка наличия файлов
	 *	При отсутствии файла на компьютере формируется запрос его загрузки
	 *	с удаленного компьютера, добавившего этот файл в базу
 	 *	\param col_name - имя коллекции
	 */
	void checkFiles(const QString& col_name);
	/**
	 *	\brief Проверка на наличие коллекции
 	 *	\param col_name - имя коллекции
	 */
	bool hasCollection(const QString& col_name);
	/**
	 *	\brief Выдает адрес БД в формате ip:port
 	 *	\param col_name - имя коллекции
	 */
	QString getGlobalAddr()
	{
		return QString("%1:%2").arg(db_global_ip).arg(mongodb_port);
	}
	/**
	 *	\brief Выдает информацию по файлу протоколу ИОК
 	 *	\param col_name - имя коллекции
 	 *	\param f_name - имя файла протокола ИОК
	 *	\return Информация по файлу протоколу ИОК
	 */
	DBFileInfo getFileInfo(QString col_name, QString f_name);
private:
	///Путь к фалам протоколам ИОК
	QString protocol_path;
	///Номер порта БД
	int mongodb_port;
	///Путь к приложению БД
	QString mongo_app_path;
	///Путь к директории с БД
	QString db_path;
	///ip - адрес БД
	QString db_global_ip;
	///Пространство имен БД(имя базы данных + имя коллекции)
	QString ns;
	///Имя БД
	QString db_name;
	///Имя репликационной группы
	QString replset;
	///Адрес арбитра БД
	QString arbiter;
	///Объект подключения и контроля БД
	mongo::DBClientReplicaSet* db_client_rs;
	///Процесс БД
	std::shared_ptr<DBStartProcess> db_proc;
	///Процесс арбитра БД
	std::shared_ptr<DBStartProcess> arb_proc ;
	///Флаг локального запуска БД(без группы репликации)
	bool local;
	///Список путей к директориям с файлами связанными с таблицами БД
	QMap<QString,QString> path_map;
	//Объект принимающий сообщения об ошибках
	QObject* mainObject;
	///Список загружаемых файлов
	QStringList download_files;
	///Поток загрузки файлов с удаленных компьютеров
	LogCopyThread lc_th;
	///Объект подключения к БД с репликацией данных
	mongo::DBClientConnection* db_connect;
	/**
	 *	\brief Создание конфигурации для репликации БД
	 *	\param version - номер новой версии конфигурации
 	 *	\param db_servers - список серверов БД
	 *	\return Строка конфигурации
	 */
	std::string makeConfig(int version, const srv_id_map& db_servers);
	/**
	 *	\brief Функция сигнализации об ошибках БД
	 *	\param err_str - синформация об ошибке
	 *	\return Строка конфигурации
	 */
	void makeErrorMsg(QString err_str)
	{
		QMetaObject::invokeMethod(mainObject, "addProtocol", Qt::DirectConnection, Q_ARG(QString, err_str));
	}
	/**
	 *	\brief Создание и запуск арбитра БД
 	 *	\param servers - текущий список серверов БД
	 */
	void createArbiter(QStringList& servers);
	/**
	 *	\brief Смена текущей коллекции
	 *	\param col_name - имя коллекции
 	 *  \return Флаг успешности смены коллекции
	 */
	bool setCurrentCollection(QString col_name);
};

#endif // DBMCLASS_H
