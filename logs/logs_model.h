#ifndef LOGS_MODEL_H
#define LOGS_MODEL_H
#include "../DBMS/DBMClass.h"
#include <QSettings>
#include <QAbstractListModel>
#include <QStringList>
#include <QFile>
#include <QCoreApplication>
#include <QApplication>

#include <loki/Singleton.h>
#include <boost/noncopyable.hpp>
#include "../common_functions/instruments.h"

#include "proxy.h"
#include "../xmlreader/myxmlreader.h"
#include <bitset>
#include "../client_options.h"

class Logs_Model;
///Опредение глобального объекта содержащего модель данных (список) сообщений
typedef Loki::SingletonHolder<Logs_Model> LOGSMODEL;

/**
 *!\class Logs_Model
 *	\brief Описание модели данных сообщений
 */
class Logs_Model : public QAbstractListModel, boost::noncopyable
{
	Q_OBJECT
public:
	friend struct Loki::CreateUsingNew<Logs_Model>;
	///Конструктор класса Logs_Model
	Logs_Model(QObject* parent = NULL); 
	~Logs_Model();
	/**
	 *	\brief Инициализация подключения к БД
	 *
	 *	В качестве БД используется MongoDB
	 */
	void Init(QStringList db_servers);
	 /**
	 *	\brief Функция возвращает количество строк в модели , прошедших фильтрацию
	 *  Требуется для формирования строк в средстве отображения модели
	 *	\param parent - ссылка на первый индекс в средстве отображения модели
	 *	\return Количество строк в модели 
	 */
	int rowCount(const QModelIndex& parent) const;
	 /**
	 *	\brief Функция возвращает данные из модели по индексу
	 *	\param index - ссылка на индекс в модели средства отображения
	 *	\param role - цель опроса (форматирование вывода, вывод непосредственно данных и т.д.)
	 *	\return Данные из модели по индексу
	 */
	QVariant data(const QModelIndex& index, int role) const;
	 /**
	 *	\brief Функция инициализации настроек режима фильтрации по умолчанию
	 *	\param settings - указатель на настройки
	 */
	void makeDefaultFilterSettings(QSettings& settings);
	/**
	*	\brief Функция включения режима фильтрации
	*	\param enable - флаг включения
	*/
	void enable_filters(bool enable);
	/**
	*	\brief Возврат списка типов ветви фильтров
	*	\param name - имя фильтра
	*	\return Список типов ветви фильтров
	*/
	QVariantList getFilterValue(QString name) const;
	/**
	*	\brief Возврат списка имен фильтров
	*	\return Список имен фильтров
	*/
	QStringList getFiltersNames() const;
	/**
	*	\brief Возврат списка имен включенных(выбранных) фильтров
	*	\return Список имен включенных(выбранных) фильтров
	*/
	QStringList getChosenFiltersNames() const;
	void addChosenFilter(QString name);
	void removeChosenFilter(QString name);
	/**
	*	\brief Записть изменение набора состояний фильтра в файл настроек
	*	\param key - имя фильтра
	*	\param value - набор состояний фильтра
	*/
	void setFilterValueToSettings(QString cut_name, QString full_name, QVariant value);
	/**
	*	\brief Удаление фильтра из файла настроек
	*	\param key - имя фильтра
	*/
	void removeFilterFromSettings(QString cut_name, QString key);
	/**
	*	\brief Возвращает тип выводимых сообщений 
	*	\return Тип выводимых сообщений
	*/
	int getProtocolType();
	/**
	*	\brief Останавливает выдачу сообщений на экран
	*	\param _paused - флаг паузы
	*/
	void setPause(bool _paused);
	const QString& getDBAddress()
	{
		return db_addr;
	}
	QList<DBFileInfo> getDBFiles(QString query="{}")
	{
		if(db_is_connected)
			return db->getFiles(col_name, query);
		else
		{
			addProtocol("Отсутствует подключение к базе данных");
			return QList<DBFileInfo>();
		}
	}
	void logFileIsDownLoaded(QString fileName)
	{
		if(db_is_connected)
			db->fileDownLoaded(fileName);
	}
	DBFileInfo getFileInfo(QString fileName)
	{
		return db->getFileInfo(col_name, fileName);
	}
	/**
	 *	\brief Запись информации состояний устройств в файл
	 *  Запись осуществляется смене состояния хотя бы одним устройством
	 *	\param time - временная метка
	 */
	void statusChangeToFile(const QString& time);
	QString getStatusFileName()
	{
		return QFileInfo(status_file->fileName()).fileName();
	}
	QString getLogFileName()
	{
		return QFileInfo(log_file->fileName()).fileName();
	}
	bool isConsoleMode()
	{
		return consoleMode;
	}
	QString getTestPath()
	{
		return test_path;
	}
	void setOptions(ClientOptions* options);
	void setConsoleMode(bool enable);
	void strToTestFile(QString str);
	enum protTypes{LOGS,PROTOCOLS};
public slots:
	/**
	 *	\brief Функция добавления данных(сообщений)в модель в журнал
	 *	\param value - ссылка на данные
	 */
	void addLog(const QString& value);
	/**
	 *	\brief Функция добавления данных(сообщений)в модель в протокол
	 *	\param value - ссылка на данные
	 */
	void addProtocol(const QString& value);
	void addLogList(QVariantList message_list);
	/**
	*	\brief Функция очищает список выводимых сообщений
	*/
	void clearLogs();
	/**
	*	\brief Смена типа выводимых сообщений
	*	\param prot_type - флаг выставления выводимых сообщений из протокола(true - протокол,false - журнал)
	*/
	void setProtocolType(int prot_type = LOGS);
	/**
	*	\brief Сохранение сообщений журнала в файл
	*/
	void saveLogsToFile();
	/**
	*	\brief Сохранение сообщений протокола в файл
	*/
	void saveProtocolsToFile();

	/**
	 *	\brief Обновление конфигурации
	 *	\param db_servers - список серверов БД
	 */
	void reconfigRS(QStringList db_servers)
	{
		db->reconfigRS(db_servers);
	}
	void removeFileFromDB(QString err_msg, QString fileName)
	{
		db->removeFile(col_name, err_msg, fileName);
	}
	void insertDataToDB(QString query)
	{
		if(db_is_connected)
			db->insertData(col_name, query);
	}
	QString getDBColName()
	{
		return col_name;
	}
private:
	bool db_is_connected;
	const QString ch_filter_name;
	const ClientOptions* op;
	///Синхронизация сброса сообщений в файл из списка сообщений и вывода их на экран 
	QString col_name;
	QMutex mutex;
	QString test_path;
	bool consoleMode;
	QString db_addr;
	DBMClass* db;
	QDateTime start_date_time;
	QString decodeSrvWord(int addr, int sub_addr,int word_num, int word, bool word_wrap);
	void makeOutPutFiles();
	DecodeX4Vector msg_decoding_mask;
	QFile* test_file;
	//Файл содержащий информацию об изменении состояний устройств
	QFile* status_file;
	///Общее количество строк протокола
	int protocol_global_row_count;
	///Общее количество строк журнала
	int log_global_row_count;
	///Флаг паузы
	bool paused;
	///Таймер синхронного сброса сообщений в файл
	QTimer* timer;
	///Максимально допустимое количество "виртуальных"(не сброшенных в файл) строк(сообщений) журнала или протокола
	int limitVirtualRows;
	///Текущее количество не сброшенных строк журнала
	int addedLogsCount;
	///Текущее количество не сброшенных строк протокола
	int addedProtocolsCount;
	///Список выводимых сообщений (Журнал)
	QStringList logs;
	///Список выводимых сообщений (Протокол)
	QStringList protocols;
	///Настройки режима фильтрации
	QSettings filters_settings;
	///Тип выводимых сообщений
	protTypes protocolType;
	///Файлы для хранения создаются при каждом запуске программы с временной меткой запуска
	///Файл для хранения сообщений журнала
	QFile* log_file;
	///Файл для хранения сообщений протокола
	QFile* protocol_file;
	/**
	*	\brief Функция формирования списка, выводимого на экран
	*/
	void makeLogsForView();
	///Список выводимых сообщений (Журнал) во время паузы
	QStringList pause_logs;
	///Список выводимых сообщений (Протокол) во время паузы
	QStringList pause_protocols;
	void makeNewDBRecord(QString col, QString fname, QString in_path, QDateTime dt);
signals:
	void makeNewFilter(QString name, QString parent_name, Qt::CheckState _checkState, bool state);
	void filterChosenChanged(QString name, Qt::CheckState checkState);
	void filterStateChanged(QString name, bool state);
	void filterRemoved(QString name);
	void setImageText(QString imageText);
	void typeChanged(int type);
	/**
	*	\brief Сигнал добавления строки в журнал
	*	\param line - добавленная строка
	*/
	void logsLineAdded(const QModelIndex& index);
	/**
	*	\brief Сигнал добавления строки в протокол
	*	\param line - добавленная строка
	*/
	void protocolsLineAdded(QString line);
	/**
	*	\brief Сигнал об обновлении списка доступных файлов
	*	\param path - путь до файла на удаленном компьютере
	*	\param fileName - имя файла
	*/
	void updateFilesList(QString path,QString fileName);
};




#endif