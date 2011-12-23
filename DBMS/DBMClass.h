#pragma once
#ifndef DBMCLASS_H
#define DBMCLASS_H

#include <QtCore>
#include <QMessageBox>
#include "client/dbclient.h"
///Список сокращений
///БД - база данных


/**
 *!\class MyRemoteFile
 *	\brief Запрашиваемый файл на удаленном компьютере
 */
class MyRemoteFile
{
public:
	///Конструктор класса MyRemoteFile
	MyRemoteFile(QString _host_dir,QString _fname):host_dir(_host_dir),fname(_fname){}
	/**
	*	\brief Возвращает путь к файлу(с ip удаленного компьютера)
	*	\return Путь к файлу
	*/
	QString getHostDir(){return host_dir;}
	/**
	*	\brief Возвращает имя запрашиваемого файла
	*	\return Имя файла
	*/
	QString getFileName(){return fname;}
private:
	///Путь к файлу(с ip удаленного компьютера)
	QString host_dir;
	///Имя файла
	QString fname;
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
	 *	\brief Добавление файла в список загрузки
	 *	\param protPath - Путь до файла(с ip)
	 *  \param fname - имя файла
	 */
	void setHostLogFilePath(const QString& protPath,const QString& fname){
		files.append(MyRemoteFile(protPath,fname));}
	/**
	 *	\brief Запустить поток
	 *
	 */
	void run();
private:
	///Последняя ошибка копирования
	QString lastError;
	///Список загружаемых файлов
	QList<MyRemoteFile> files;
signals:
	/**
	*	\brief Сигнал ошибки загрузки файла
	*	\param err_msg - сообщение об ошибке
	*	\param fileName - имя файла
	*/
	void fileDownloadError(QString err_msg,QString fileName);
	/**
	*	\brief Сигнал завершения загрузки файла
	*	\param fileName - имя файла
	*	\param path - путь до файла на удаленном компьютере
	*/
	void fileDownloadFinished(QString path,QString fileName);
};

/**
 *!\class DBMClass
 *	\brief Управление БД
 * 
 */
class DBMClass : public QObject
{
	Q_OBJECT
public:
	///Конструктор класса DBMClass
	DBMClass(QObject* parent=0);
    ~DBMClass(){}
	/**
	 *	\brief Подключение к БД
	 *	\param _replSet - имя репликационной группы
	 *	\param _db - имя БД
	 *	\param col_name - имя коллекции
	 *	\param db_servers - список серверов
	 *	\return Результат подключения
	 */
	bool connectToDB(QString _replSet, QString _db, QString col_name, QStringList db_servers);
	/**
	 *	\brief Выдает список имен файлов при заданных параметрах
	 *	\param query - запрашиваемые параметры
	 *	\param _db - имя БД
	 *	\param col_name - имя коллекции
	 *	\return Список имен файлов
	 */
    QStringList getFilesName(const QString& query);
	/**
	 *	\brief Вставляет данные в БД
	 *	\param data - данные
	 */
    void insertData(QString data);
	/**
	 *	\brief Проверка наличия файлов
	 *	При отсутствии файла на компьютере формируется запрос его загрузки
	 *	с удаленного компьютера, добавившего этот файл в базу
	 */
	void checkFiles();
	/**
	 *	\brief Смена текущей коллекции
	 *	\param col - имя коллекции
	 */
	bool setCurrentCollection(const QString& col);
	/**
	 *	\brief Удаление файла из списка загружаемых при его загрузке
	 *	\param fileName - имя файла
	 */
	void fileDownLoaded(QString fileName){download_files.removeAll(fileName);}
	/**
	 *	\brief Выдает IP адрес данного компьютера
	 *	\return IP адрес
	 */
	QString getIP(){return my_ip;}
private:
	///IP адрес компьютера
	QString my_ip;
	///Путь до папки с ИОК
	QString protFullPath;
	///Список загружаемых файлов
	QStringList download_files;
	///Поток загрузки файлов с удаленных компьютеров
	LogCopyThread lc_th;
	///Пространство имен БД(имя базы данных + имя коллекции)
	QString ns;
	///Имя БД
	QString db_name;
	///Имя текущей коллекции
	QString cur_col;
	///Имя репликационной группы
	QString replset;
	///Объект подключения к БД с репликацией данных
	mongo::DBClientReplicaSet* db_connect;
	/**
	 *	\brief Функция создания конфигурации для репликации БД
	 *	\param version - номер новой версии конфигурации
 	 *	\param db_servers - список серверов БД
	 *	\return Строка конфигурации
	 */
	std::string makeConfig(int version,QStringList db_servers);
public slots:
	/**
	 *	\brief Удаление файла из БД
	 *	\param err_msg - сообщение об ошибке
 	 *	\param fileName - имя файла
	 */
	void removeFileFromDB(QString err_msg,QString fileName);
	/**
	 *	\brief Обновление конфигурации
	 *	\param db_servers - список серверов БД
	 */
	void reconfigRS(QStringList db_servers);
signals:
	/**
	*	\brief Сигнал об ошибке
	*	\param db_err - сообщение об ошибке
	*/
	void dbError(QString db_err);
	/**
	*	\brief Сигнал об обновлении списка доступных файлов
	*	\param path - путь до файла на удаленном компьютере
	*	\param fileName - имя файла
	*/
	void updateFilesList(QString path,QString fileName);
};


#endif // DBMCLASS_H
