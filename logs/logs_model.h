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
#include "../xmlreader/bitStrVal.h"
#include <boost/circular_buffer.hpp>

#include <bitset>
#include "../client_options.h"
#include "../../vendor/crashlib/Trace.h"
#include "proxy.h"

///Макрос обработки исключений
#define CATCH_EXCEPTION(funcname) 	catch(std::exception exp) \
		{ \
		LOGSMODEL::Instance().clientCatcherError(QString("%1 %2").arg(funcname).arg(exp.what()));\
		}\
		catch(...)\
		{\
			LOGSMODEL::Instance().clientCatcherError(QString("НЕИЗВЕСТНАЯ ОШИБКА! в функции %1").arg(funcname));\
		}

typedef QVector<QVector<QVector<QVector<BitStrVal> > > > DecodeX4Vector;

/**
 *!\class LogListModel
 *	\brief Модель сообщений
 */
class LogListModel : public QAbstractListModel
{
	Q_OBJECT
public :
	/*
	*	\brief Конструктор класса LogListModel
	*	\param parent - родительский графический элемент
	*/
	LogListModel(QObject* parent = 0);
	/// Деструктор класса LogListModel
	~LogListModel()
	{
		file.close();
	}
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
	 *	\brief Функция возвращает имя файла
	 *	\return Имя файла
	 */
	QString getFileName();
	/**
	 *	\brief Добавление сообщения в модель
	 *	\param str - сообщение
	 */
	void addStr(QString& str);
	void showStr(QString& str);
	void writeStr(QString& str, bool increment_str_num = false);
	 /**
	 *	\brief Сохранение сообщений в файл
	 */
	void save();
	int getMaxRowCount();
	/**
	 *	\brief Задание максимального количества сообщений
	 *	\param max - максимальное количество сообщений
	 */
	void setMaxRowCount(int max);
	void setVisibleMaxRowCount(int max);
	/**
	 *	\brief Задание максимального количества виртуальных сообщений
	 *	\param limit - максимальное количество виртуальных сообщений
	 */
	void setLimitVirtualRows(int limit);
	/**
	*	\brief Останавливает выдачу сообщений на экран
	*	\param _pause - флаг паузы
	*/
	void setPause(bool _pause);
	/**
	*	\brief Очищение списка выводимых сообщений
	*/
	void clearLogs();
	/**
	*	\brief Скрывает сообщения когда вкладка не активна
	*	\param _hide - флаг отображения сообщений(true - сообщения не отображаются, false - отображаются)
	*/
	void hide(bool _hide = true);
	void updateStrs();
	void resetUpdateTime();
	static int max_time_elapsed;
	void startWriteToAddFile(const QString& fname);
	void stopWriteToAddFile();
	void setMainFile(const QString& name);
	qint64 writeToFile(QString& str);
	const QFile& getFile()
	{
		return file;
	}
private :
	QMutex mutex;
	FilterObj filter_obj;
	QTime time;
	int prev_rows_count;
	///Флаг отображения сообщений
	bool hide_logs;
	///Файл в который записываются сообщения
	QFile file;
	///Список выводимых сообщений
	boost::circular_buffer<QString> str_list;
	boost::circular_buffer<QString> pause_str_list;
	///Список выводимых сообщений
	boost::circular_buffer<QString> vis_str_list;
	///Максимальное количество сообщений
	int max_row_count;
	///Максимальное количество виртуальных сообщений
	int limit_virtual_rows;
	///Текущее количество виртуальных сообщений
	int virtual_rows_count;
	///Общее количество добавленных сообщений
	int all_strs_count;
	///Флаг паузы
	bool pause;
	//Количество сообщений добавленных в доп. файл вывода
	int add_str_count;
	//Доп. файл вывода
	QFile add_file;
	bool write_to_add_file;
	void updateVisibleList();
	void addNumber(QString& str, int& str_count);
	bool checkRow(QString row);
	/**
	 *	\brief Задание имени файла, в который осуществляется запись сообщений
	 *	\param name - имя файла
	 */
	void setFileName(QFile& f, QString name);
public slots:
	bool addFilter(const QString& fl, bool state);
	/**
	 *	\brief Удаление фильтра
	 *	Пустой фильтр не удаляется
	 *	\param fl - фильтр
	 *	\param state - состояние фильтра(включающий/исключающий)
	 *	\return Успешность операции удаления фильтра
	 */
	bool removeFilter(const QString& fl, bool state);
};

class Logs_Model;
///Опредение глобального объекта содержащего модель данных (список) сообщений
typedef Loki::SingletonHolder<Logs_Model> LOGSMODEL;

class MonitorLogsThread : public QThread
{
public:
	MonitorLogsThread(QObject* parent = 0);
	void run();
	void stopThread();
	void addLogsList(QVariantList& log_list);
	void needShow(bool need_show)
	{
		show_name = need_show;
	}
	void needWordWrap(bool need_ww)
	{
		ok_word_wrap = need_ww;
	}
	QString getDevName(int addr, int sub_addr)
	{
		if(sub_addr == 17)
		{
			if(addr == 2)
				return "14Р732";

			if(addr == 4)
				return "ЛКА-05";
		}
		return dev_names.contains(addr) ? dev_names.value(addr) : "";
	}
	/**
	 *	\brief Декодирование входных слов
	 *	\param addr - адрес
	 *	\param sub_addr - подадрес
	 *	\param word_num - номер слова
	 *	\param word - слово
	 *	\return Декодированную информацию
	 */
	QString decodeSrvWord(int addr, int sub_addr, int word_num, int word, QStringList& params);
private:
	bool show_name;
	bool ok_word_wrap;
	QMutex mutex;
	Logs_Model* model;
	QVariantList logs;
	bool th_running;
	///Список соответствий имен устройств на шине МКО их адресам
	QMap<int, QString> dev_names;
	///Четырехмерный(адрес, подадрес, слово, бит) вектор с сообщениями от устройств 
	DecodeX4Vector msg_decoding_mask;
private:
	void decodeMsgs(QVariantList& list);
};

class DBThread : public QThread
{
public:
	DBThread(QObject* parent = 0);
	void run();
	void stopThread();
	void addJournalMsg(const MsgJournalInfoForDB& j_msg);
	///Объект управления базой данных
	ClientDB db;
private:
	qint64 convertMonitorTimeStrToInt(const QString& time_str) const
	{
		QString us = time_str.right(3);
		return quint64(QTime(0,0,0,0).msecsTo(QTime(0,0,0,0).fromString(time_str, QString("hh:mm:ss.zzz'.%1'").arg(us)))) * 1000 + us.toInt();
	}
	QMutex mutex;
	QList<MsgJournalInfoForDB> j_list;
	bool th_running;
	QSettings* client_settings;
};


/**
 *!\class Logs_Model
 *	\brief Описание модели данных сообщений
 */
class Logs_Model : public QObject, boost::noncopyable
{
	Q_OBJECT
public:
	friend struct Loki::CreateUsingNew<Logs_Model>;
	enum fileTypes {JOURNAL = 0, PROTOCOL};
	/*
	*	\brief Конструктор класса Logs_Model
	*	\param _parent - родительский графический элемент
	*/
	Logs_Model(QObject* parent = NULL); 
	/// Деструктор класса Logs_Model
	~Logs_Model();
	/**
	*	\brief Выдает указатель на модель с сообщениями протокола
	*	\return Указатель на модель с сообщениями протокола
	*/
	LogListModel* getProtocolsModel()
	{
		return protocolsModel;
	}
	/**
	*	\brief Выдает указатель на модель с сообщениями журнала
	*	\return Указатель на модель с сообщениями журнала
	*/
	LogListModel* getLogsModel()
	{
		return journalModel;
	}
	/**
	 *	\brief Инициализация подключение к БД
	 *
	 */
	void Init();
	 /**
	 *	\brief Функция инициализации настроек режима фильтрации по умолчанию
	 *	\param settings - хранилише фильтров, включаемых сразу после запуска программы
	 */
	void makeDefaultFilterSettings(QSettings* settings);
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
	QVariantList getFilterValue(QString name);
	/**
	*	\brief Возврат списка имен фильтров
	*	\return Список имен фильтров
	*/
	QStringList getFiltersNames();
	/**
	*	\brief Возврат списка имен включенных(выбранных) фильтров
	*	\return Список имен включенных(выбранных) фильтров
	*/
	QStringList getChosenFiltersNames();
	/**
	*	\brief Добавление выбранного фильтра
	*	\param name - имя фильтра
	*/
	void addChosenFilter(QString name);
	/**
	*	\brief Удаление выбранного фильтра
	*	\param name - имя фильтра
	*/
	void removeChosenFilter(QString name);
	/**
	*	\brief Записть изменение набора состояний фильтра в файл настроек
	*	\param cut_name - отображаемое имя фильтра
	*	\param full_name - полное имя фильтра
	*	\param value - набор состояний фильтра
	*/
	void setFilterValueToSettings(QString full_name, QVariant value);
	/**
	*	\brief Удаление фильтра из файла настроек
	*	\param cut_name - отображаемое имя фильтра
	*	\param key - имя фильтра
	*/
	void removeFilterFromSettings(QString key);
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
	/**
	*	\brief Возвращает список файлов из базы данных
	*	\param condition - условие в формате SQL
	*	\return Список файлов из базы данных
	*/
	QList<DBFileInfo> getDBFiles(QString condition = "");
	/**
	*	\brief Выдает из связанную с файлом информацию: его внутренний путь, имя файла журнал 
	*	и имя файла с состояниями устройств
	*	\param fileName - имя файла
	*	\return Связанную с файлом информацию
	*/
	DBFileInfo getFileInfo(QString fileName)
	{
		
		return db_th.db.getFileInfo(fileName);
	}
	/**
	 *	\brief Запись информации состояний устройств в файл
	 *  Запись осуществляется смене состояния хотя бы одним устройством
	 *	\param time - временная метка
	 */
	void statusChangeToFile(const QString& time);
	/**
	 *	\brief Возвращает имя текущего файла состояния устройств
	 *	\return Имя текущего файла состояния устройств
	 */
	QString getStatusFileName()
	{
		return QFileInfo(status_file.fileName()).fileName();
	}
	/**
	 *	\brief Возвращает имя текущего файла журнала
	 *	\return Имя текущего файла журнала
	 */
	QString getLogFileName()
	{
		return journalModel->getFileName();
	}
	QString getProtFileName()
	{
		return protocolsModel->getFileName();
	}
	/**
	 *	\brief Возвращает флаг графического режима работы: false - графический, true - консольный
	 *	\return Флаг графического режима работы
	 */
	bool isConsoleMode()
	{
		return consoleMode;
	}
	/**
	 *	\brief Возвращает имя пути с результатами тестов
	 *	\return Имя пути с результатами тестов
	 */
	QString getTestPath()
	{
		return test_path;
	}
	/**
	 *	\brief Задает текущие выходные пути для генерируемых файлов и настройки базы данных
	 *	\param options - настройки программы
	 */
	void setOptions(ClientOptions* options);
	/**
	 *	\brief Задает графический режим работы
	 *	\param enable - графический режим работы(false - графический, true - консольный)
	 */
	void setConsoleMode(bool enable);
	/**
	 *	\brief Запись строки в файл с результатом тестов(только в консольном режиме)
	 *	\param str - строка
	 */
	void strToTestFile(QString str);
	/**
	 *	\brief Фиксатор исключений 
	 *	Запись ошибок в файл и вывод в протокол
	 *	\param err - строка с ошибками
	 *	\param add_to_protocol - флаг добавления сообщения в протокол
	 */
	void clientCatcherError(QString err, bool add_to_protocol = true);
	QStringList getFJFilesFromDB(fileTypes type);
	void setFJFilesToDB(QString f_name, fileTypes type);
	/**
	 *	\brief Декодирование входных слов
	 *	\param addr - адрес
	 *	\param sub_addr - подадрес
	 *	\param word_num - номер слова
	 *	\param word - слово
	 *	\return Декодированную информацию
	 */
	QString decodeSrvWord(int addr, int sub_addr, int word_num, int word, QStringList& params);
	QString getDevName(int addr, int sub_addr);
	void updateDBOption(int ind, QVariant val, QString desc = "");
	void insertOptionToDB(int ind, QVariant val, QString desc = "");
	QVariant optionFromDB(int ind);
	bool containsOptionInDB(int ind);
	QSqlQuery queryToDB(ClientDB::DBS db_ind, QString query);
	QString getDbTableName(ClientDB::TABLES table);
	void saveIbepState(QString state_str);
	void processDecodedMsg(QString& show_str, QString& write_str, MsgJournalInfoForDB& db_msg_data, bool& need_show_str);

public slots:
	void startAdditionalJP(QString common_name);
	void stopAdditionalJP();
	void updateModel();
	void logsFromMonitor(QVariantList message_list);
	void protocolFromMonitor(QVariantList message_list);
	/**
	 *	\brief Появление окна с сообщением об ошибке в работе программы
	 *	Появляется в случае возникновения серьезных ошибок во время работы программы
	 *	\param err_msg - ссылка на данные
	 */
	void showError(QString err_msg);
	/**
	 *	\brief Функция добавления данных(сообщений)в модель в журнал
	 *	\param value - ссылка на данные
	 *	\param message_type - тип сообщения
	 */
	void addLog(QString value, int message_type = ClientMessage::msgOther);
	/**
	 *	\brief Функция добавления данных(сообщений)в модель в протокол
	 *	\param value - ссылка на данные
	 */
	void addProtocol(const QString& value);
	/**
	*	\brief Сохранение сообщений в файл
	*/
	void saveDataToFile();
	/**
	 *	\brief Задание длины автоматического отступа в сообщениях
	 *	\param _padding - длина отступа в символах
	 */
	void setPadding(int _padding);
	/**
	 *	\brief Вовращает длину автоматического отступа в сообщениях
	 *	\return - Длину отступа в символах
	 */
	int getPadding();
	void updateLogOptions();
	void setIokFlag(bool iok_flag);
	QStringList getIokData()
	{
		return iok_data_list;
	}
	void delFileArchiveTable(QString fname);
	void setShowLogsFromMonitor(bool needed)
	{
		mutex.lock();
		need_show_logs = needed;
		mutex.unlock();
	}
private:
	DBThread db_th;
	QMutex mutex;
	bool need_show_logs;
	bool save_for_iok;
	QStringList iok_data_list;
	QString pj_col_name;
	int void_updates;
	QTimer updateTimer;
	bool ok_word_wrap;
	bool show_name;
	MonitorLogsThread monLogsThread;
	int padding;
	/**
	 *	\brief Разбивает сообщение
	 *	Если количество строк в сообщение превышает максимально допустимое количество(все строки видны, 
	 *	когда программа на весь экран) происходит его разбиение на несколько сообщений
	 *	\param str - сообщение
	 *	\return Список сообщении
	 */
	QStringList cutMsg(QString str);
	///Максимально допустимое количество строк в сообщении
	int max_prot_rows;
	///Модель сообщений журнала
	LogListModel* journalModel;
	///Модель сообщений протокола
	LogListModel* protocolsModel;
	///Настройки программы
	const ClientOptions* op;
	///Синхронизация сброса сообщений в файл из списка сообщений и вывода их на экран 
	QString col_name;
	///Путь до файлов с результатами тестовых запусков(консольный режим)
	QString test_path;
	///Флаг графического режима работы: true - консольный, false - графический
	bool consoleMode;
	///Дата и время запуска
	QDateTime start_date_time;
	/**
	 *	\brief Создает выходные файлы
	 */
	void makeOutPutFiles();
	///Четырехмерный(адрес, подадрес, слово, бит) вектор с сообщениями от устройств 
	//DecodeX4Vector msg_decoding_mask;
	///Файл с результатами тестовых запусков(консольный режим)
	QFile test_file;
	//Файл содержащий информацию об изменении состояний устройств
	QFile status_file;
	QFile ibep_file;
	///Таймер синхронного сброса сообщений в файл
	QTimer timer;
	///Настройки режима фильтрации
	QSettings* filters_settings;
	///Список соответствий имен устройств на шине МКО их адресам
	//QMap<int, QString> dev_names;
signals:
	void changeLogsTabHeader(QString j_fname, QString p_fname);
	/**
	 *	\brief Сигнал о добавлении нового фильтра
	 *	\param name - имя фильтра
	 *	\param parent_name - имя родительского фильтра
	 *	\param _checkState - выбран ли фильтр
	 *	\param state - флаг состояния фильтра (true - включающий, false - исключающий)
	*/
	void makeNewFilter(QString name, QString parent_name, Qt::CheckState _checkState, bool state);
	/**
	 *	\brief Сигнал о смене выбранных фильтров
	 *	\param name - имя фильтра
	 *	\param checkState - выбран ли фильтр
	*/
	void filterChosenChanged(QString name, Qt::CheckState checkState);
	/**
	 *	\brief Сигнал об изменении состояния фильтра
	 *	\param name - имя фильтра
	 *	\param state - флаг состояния фильтра (true - включающий, false - исключающий)
	*/
	void filterStateChanged(QString name, bool state);
	/**
	 *	\brief Сигнал об удалении фильтра
	 *	\param name - имя фильтра
	*/
	void filterRemoved(QString name);
	/**
	 *	\brief задание текста сообщения о переподключении
	 *	\param imageText - текст сообщения
	*/
	void setImageText(QString imageText);
};




#endif