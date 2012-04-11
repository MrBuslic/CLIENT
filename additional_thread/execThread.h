#ifndef EXECTHREAD_H
#define EXECTHREAD_H
#include <QtGui>
#include <QtCore>

#include <loki/Singleton.h>
#include <boost/noncopyable.hpp>
#include <QScriptEngine>
#include <QScriptEngineDebugger>
#include "../main_page/configdialog.h"
#include "../logs/logs_model.h"
#include "../AppServer.h"
#include "../xmlreader/myxmlreader.h"
#include <boost/shared_ptr.hpp>
#include <windows.h>
#include <Objbase.h>
#include <QScriptValueIterator>
///Список сокращений
///МИИП - мехнизм исполнения интерпретируемой программы
///ГПИД - главный поток исполнения директив
///ИКФ - исполняющийся командный файл
///МКПА - многоцелевая контрольно-проверочная аппаратуры 


/**
 *!\class MyMsg
 * \brief Диалоговое окно с информацией о текущей смене режима
 */
class MyMsg : public QMessageBox
{
	Q_OBJECT
public:
	///Конструктор класса MyMsg
	MyMsg(QString _text);
private:
	///Время до закрытия
	int i;
	///Секундный таймер отсчета времени до закрытия
	QTimer* updateTimer;
	///Информаци о текущей смене режимма
	QString text;
public slots:
	///Графическое обновление времени до закрытия
	void updateText();
};
///Тип таблица связи имен функций их сигнатурой - QScriptValue f(QScriptContext *, QScriptEngine *)
typedef QMap<QString, QScriptEngine::FunctionSignature> str_fs_map;
///Тип таблица связи имен функций с их заголовком
typedef QMap<QString,QString> str_map;
///Режимы исполнения директив (AM - автоматический режим, DM - диалоговый режим)
enum th_mode {AM,DM};
///Описание набора режимов работы ГПИД
enum mth_exe_mode {NORMAL,QUERY_MODULES_STATUS,UPDATE_MODULES_LIST,TEST_MODULES,SET_DEP_MODULES,CONNECT_SERVER,EVENT_LOOP,TIME_MARK};

class DataStructure;
///Опредение глобального объекта межпотокового взаимодействия
typedef Loki::SingletonHolder<DataStructure, Loki::CreateUsingNew,Loki::NoDestroy> ITCObject;

/**
 *!\class slotObject
 * \brief Класс для обработки сигналов от сервера, требующих передачи данных по ссылке
 */
class slotObject: public QObject
{
	Q_OBJECT
public:
	slotObject(){}

public slots:
	/**
	 *	\brief Обработка запроса на переподключение устройства
	 *	\param msg - имя устройства
	 *	\param code - результат запроса; возвращается по ссылке
	 */
	void askReconnect(QString msg, int& code);
	/**
	 *	\brief Обработка запроса на подтверждение
	 *	\param msg - сообщение
	 *	\param code - результат запроса; возвращается по ссылке
	 */
	void queryOption(QString msg, int& flag);
};

/**
 *!\class mainExecThread
 *	\brief Главный поток исполнения директив (ГПИД)
 *	
 *	поток работает с сервером
 */
class mainExecThread: public QThread
{
	Q_OBJECT
	
public:
	/**
	 *	\brief Установка режима работы потока
	 *	\param md - режим работы
	 */
	void setMode(mth_exe_mode md);
	/**
	 *	\brief Возврат режима работы потока
	 *	\return Режим работы
	 */
	int getMode(){return mode;}
	/**
	 *	\brief Запуск поток
	 *
	 */
	void run();
	/**
	 *	\brief Исполнение директив
	 *
	 */
	void exe();
	/**
	 *	\brief Завершение потока
	 *
	 */
	void stopThread();
	/**
	 *	\brief Преревод потока в режим ожидания событий
	 *
	 */
	void startEventLoop();
	QString getTimeMark();
private:
	QString srv_time;
	///Указатель на сервер
	boost::shared_ptr<comappLib::MApplication> srv;
	///Указатель на сервер 2
	boost::shared_ptr<comapp2Lib::MApplication> srv2;
	///Документация на сервер
	QString srv_doc;
	///Документация на сервер 2
	QString srv2_doc;

	/**
	 *	\brief Флаг выполнения потока
	 *  true - работать, false - завершить поток
	 */
	bool flag;
	///Синхронизация загрузки и выгрузки директив
	QMutex mutex;
	///Режим работы главного поток исполнения директив
	mth_exe_mode mode;
	///Флаг перехода в режим ожидания
	bool event_flag;
};

/**
 *!\class DialogExecThread
 *	\brief Поток исполнения директив в диалоговом режиме
 *	Является промежуточным звеном между ГПИД и графическим интерфейсом пользователя. 
 *	Сформированный заголовок директивы с данными передается в ГПИД
 * 
 */

class DialogExecThread: public QThread
{
	Q_OBJECT
public:
	/**
	 *	\brief Запустить поток
	 *
	 */
	void run();
	/**
	 *	\brief Остановить поток
	 *
	 */
	void stopThread();
private:
		///Флаг прекращения работы потока
	bool flag;
};

/**
 *!\class AutoExecThread
 *	\brief Поток ИКФ
 *	Является промежуточным звеном между ГПИД и графическим интерфейсом пользователя. 
 *  По считанным данным из командного файла формирует заголовки директив и передает их в ГПИД
 * 
 */
class AutoExecThread: public QThread
{
	Q_OBJECT
public:
	/**
	 *	\brief Выдает набор именных временных интервалов
	 *	\return Набор именных временных интервалов
	 */
	const QMap<QString,int> getTimeMap(){return time_map;}
	/**
	 *	\brief Запустить поток
	 */
	void run();
	/**
	 *	\brief Остановить поток
	 */
	void stopThread();
	/**
	 *	\brief Задание пути (папки) для следующего ИКФ
	 *	\param path - путь к папке с ИКФ
	 */
	void setCurPath(QString path){curPath = path;}
	/**
	 *	\brief Возврат пути (папки) текущего ИКФ
	 *	\return Путь к текущему ИКФ
	 */
	QString getCurPath(){return curPath;}
	/**
	 *	\brief Возврат указателя на МИИП
 	 *	\return Указатель на МИИП
	 */
	QScriptEngine* getEngine(){return engine;}
	/**
	 *	\brief Подключение МИИП
 	 *	\param engine - МИИП
	 */
	void setEngine(QScriptEngine* _engine);
	void connectVarsToEngine(QScriptEngine* _engine);
	/**
	 *	\brief Временное хранение последней директивы посланной на исполнение
 	 *	\param name - имя директивы
 	 *	\param head - заголовок директивы
	 *	\param values - значения параметров
	 *	\param show_values - отображаемые значения параметров
	 */
	void setAutoModeLC(QString name,QString head,QVariantList values,QString show_values);
	/**
	 *	\brief Выдает последнюю директиву посланную на исполнение
	 *	\return Последнюю директиву посланную на исполнение
	 */
	QVariantMap getAutoModeLC(){return last_com;}
	/**
	*	\brief Вкл(выкл) режима отладки
	*	Выставляет флаг отладки
	*	\param _debug  - состояние флага отладки
	*/
	void setDebug(bool _debug){debug = _debug;}
	/**
	*	\brief Возврат состояния режима отладки
	*	\return Флаг отладки
	*/
	bool isDebug(){return debug;}
	/**
	*	\brief Запись значения переменной под заданным именем в файл
	*	\param name - имя переменной
	*	\param value - значение переменной
	*/
	void setVarValue(const QString& name, QVariant value);
	/**
	*	\brief Выдает значение переменной по имени
	*	\return Флаг отладки
	*/
	QVariant getVarValue(const QString& name, bool* ok = 0);
	/**
	*	\brief Функция исполнение директив исполняемых сервером
	*	\param ctx - контекст
	*	\param eng - МИИП
	*	\return Результат выполнения в командный файл
	*/
	static QScriptValue execFunction(QScriptContext* ctx, QScriptEngine*eng); 
	/**
	*	\brief Оператор инициализации режима ДИАЛОГ
	*	\param ctx - контекст
	*	\param eng - МИИП
	*	\return Результат выполнения в командный файл
	*/
	static QScriptValue toDialog(QScriptContext* ctx, QScriptEngine*eng);
	/**
	*	\brief Оператор окончания процесса
	*	\param ctx - контекст
	*	\param eng - МИИП
	*	\return Результат выполнения в командный файл
	*/
	static QScriptValue exit(QScriptContext* ctx, QScriptEngine*eng);
	/**
	*	\brief Функция прекращения выполнения текущего процесса и всех вызвавших его процессов. 
	*	Управление передается в меню, из которого был вызван процесс верхнего уровня.
	*	\param ctx - контекст
	*	\param eng - МИИП
	*	\return Результат выполнения в командный файл
	*/
	static QScriptValue stop(QScriptContext* ctx, QScriptEngine*eng);
	/**
	*	\brief Функция запускает процесс с указанным именем, по окончании которого возвратить управление в текущий процесс.
	*	Оператор инициализации процесса
	*	\param ctx - контекст
	*	\param eng - МИИП
	*	\return Результат выполнения в командный файл
	*/
	static QScriptValue execScript(QScriptContext* ctx, QScriptEngine*eng);
	/**
	*	\brief Задание значения переменной(параметру) с заданными условиями
	*	Оператор ввода
	*	\param ctx - контекст
	*	\param eng - МИИП
	*	\return Результат выполнения в командный файл
	*/
	static QScriptValue inInform(QScriptContext* ctx, QScriptEngine*eng);
	/**
	*	\brief Оператор вывода в протокол процесса
	*	\param ctx - контекст
	*	\param eng - МИИП
	*	\return Результат выполнения в командный файл
	*/
	static QScriptValue printText(QScriptContext* ctx, QScriptEngine*eng);
	/**
	*	\brief Вывод панели альтернативных решений продолжения исполнения командного файла
	*	Выдает меню со списком альтернатив
	*	\param ctx - контекст
	*	\param eng - МИИП
	*	\return Результат выполнения в командный файл
	*/
	static QScriptValue alternative(QScriptContext* ctx, QScriptEngine*eng);
	/**
	*	\brief Функция взаимодействия с буфером сервера
	*	позволяет записывать данные в буфер и считывать из него
	*	\param ctx - контекст
	*	\param eng - МИИП
	*	\return Результат выполнения в командный файл
	*/
	static QScriptValue getMkoBuf(QScriptContext* ctx, QScriptEngine*eng);
	/**
	*	\brief Функция чтения значения переменной
	*	\param ctx - контекст
	*	\param eng - МИИП
	*	\return Результат выполнения в командный файл
	*/
	static QScriptValue readProperty(QScriptContext* ctx, QScriptEngine*eng);
	/**
	*	\brief Функция присвоения значения переменной
	*	\param ctx - контекст
	*	\param eng - МИИП
	*	\return Результат выполнения в командный файл
	*/
	static QScriptValue writeProperty(QScriptContext* ctx, QScriptEngine*eng);
	/**
	*	\brief Оператор вывода в протокол испытаний
	*	\param ctx - контекст
	*	\param eng - МИИП
	*	\return Результат выполнения в командный файл
	*/
	static QScriptValue textToFile(QScriptContext* ctx, QScriptEngine*eng);
	/**
	*	\brief Функция ожидания
	*	\param ctx - контекст
	*	\param eng - МИИП
	*	\return Результат выполнения в командный файл
	*/
	static QScriptValue waitTime(QScriptContext* ctx, QScriptEngine*eng);
	/**
	*	\brief Оператор пропуска НПК
	*	\param ctx - контекст
	*	\param eng - МИИП
	*	\return Результат выполнения в командный файл
	*/
	static QScriptValue skipNPK(QScriptContext* ctx, QScriptEngine*eng);
	/**
	*	\brief Оператор преобразования формата времени
	*	\param ctx - контекст
	*	\param eng - МИИП
	*	\return Результат выполнения в командный файл
	*/
	static QScriptValue convertTime(QScriptContext* ctx, QScriptEngine*eng);
	/**
	*	\brief Оператор восстановления значений переменных
	*	\param ctx - контекст
	*	\param eng - МИИП
	*	\return Результат выполнения в командный файл
	*/
	static QScriptValue restoreVars(QScriptContext* ctx, QScriptEngine*eng);
	/**
	*	\brief Оператор записи значений переменных на жесткий диск
	*	\param ctx - контекст
	*	\param eng - МИИП
	*	\return Результат выполнения в командный файл
	*/
	static QScriptValue storeVars(QScriptContext* ctx, QScriptEngine*eng);
	/**
	*	\brief Исполнение командного файла МИИПом
	*	\param fileName - имя файла
	*/
	void evaluateFile(QString fileName, QScriptEngine* _engine);
	void protocolEngineErrors(QScriptEngine* eng);
	void userDialogClosed()
	{
		user_ready = true;
	}
	void toAM()
	{
		returnFromDialog = true;
	}
public slots:
	/**
	*	\brief Продолжить выполнение процесса управления
	*/
	void resume();
	/**
	*	\brief Выйти в ДИАЛОГ для ручного контроля с последующим возвратом в процесс управления
	*/
	void toDM();
	/**
	*	\brief Прекратить выполнение текущего процесса управления с возвратом в меню, из которого был вызван процесс
	*/
	void stopEvaluate();
	/**
	*	\brief Повторение выполнения оператора СПО, выставившего признак ошибки
	*/
	void restartLC();
	void disableExceptionMsg()
	{
		exception_msg = false;
	}
signals:
	/**
	*	\brief Сигнал о завершении исполнения командного файла в автоматическом режиме
	*	\param stopped - флаг принудительного завершения исполнения
	*/
	void execFinishAM(bool stopped);
private:
	bool exception_msg;
	void waitUser(HANDLE hHandle, bool to_dialog_mode = false);
	bool returnFromDialog;
	bool user_ready;
	///Набор именных временных интервалов
	QMap<QString,int> time_map;
	///Синхронизация задания и выдачи полного имени командного файла
	QMutex mutex;
	///Таблица связи имен команд с их заголовками
	str_map com_map; 
	///Главный МИИП. По умолчанию устанавливается внутрипотоковый МИИП. Может быть задан извне.
	QScriptEngine* engine;
	///Режим работы
	th_mode mode;
	///Флаг отмены исполнения ИКФ
	bool stopped;
	///Флаг отладки
	bool debug;
	///Флаг прекращения работы потока
	bool flag;
	///Путь (папка)текущего ИКФ
	QString curPath;
	///Последняя исполненная директива
	QVariantMap last_com;
	///Список привязки имен функции перехвата директив из ИКФ с их реализацией
	str_fs_map fs_map;
	///Настройки хранения переменных
	QSettings* vars_settings;
	///Набор именных индикаторов
	QMap<QString,QStringList> indicators;
	/**
	*	\brief Подключение функции перехвата директив из ИКФ к МИИП
	*	\param eng - МИИП
	*	\param name - имя директивы
	*	\param header - заголовок директивы
	*	\param fs - сигнатура функции
	*	\param flags - флаги режима работы функции
	*/
	void connectFunctionToEngine(QScriptEngine* eng,QString name,QString header,QScriptEngine::FunctionSignature fs, const QScriptValue::PropertyFlags &flags);
	static void errorToProtocol(int params_count)
	{
		LOGSMODEL::Instance().addProtocol(QString("Ошибка выполнения директивы: неверное количество входных параметров(%1 вместо 2)").arg(params_count));
	}
};


/**
 *!\class DataStructure
 *	\brief Класс ответственный за межпотоковое взаимодействие
 *	Порождает три дополнительных потока исполнения(ГПИД, поток ИКФ
 *	и поток исполнения директив в диалоговом режиме), а также предоставляет им свои ресурсы для обмена данными
 *	
 */
class DataStructure: public QObject,public boost::noncopyable
{
	Q_OBJECT
public:
	friend struct Loki::CreateUsingNew<DataStructure>;
	///Конструктор класса DataStructure
	DataStructure(QObject* parent=0):QObject(parent),
									mainThreadStopExe(CreateEventA(0,false,false,"MThreadStopExe")),
									mainThreadStartExe(CreateEventA(0,false,false,"MThreadStartExe")),
									autoThreadExec(CreateEventA(0,false,false,"AutoExecThread")),
									dialogThreadExec(CreateEventA(0,false,false,"DialogExecThread")),
									serverErrorEvent(CreateEventA(0,false,false,"ErrorEvent")),
									devicesStatus(CreateEventA(0,false,false,"Status")),
									inputDataEvent(CreateEventA(0,false,false,"InputDataEvent")),
									backToAM(CreateEventA(0,false,false,"BackToAM")),
									connectToServer(CreateEventA(0,false,false,"connectToServer")),
									allConnections(false)
	{
	}
	///Деструктор класса DataStructure
	~DataStructure(){}
	HANDLE devicesStatus;
	///Событие "размораживания" потока ИКФ
	HANDLE autoThreadExec;
	///Событие возвращения из диалогового режима в автоматический
	HANDLE backToAM;
	///Событие "размораживания" потока исполнения директив в диалоговом режиме
	HANDLE dialogThreadExec;
	///Событие появления ошибки на сервере при исполнении директивы
	HANDLE serverErrorEvent;
	///Событие завершения ввода оператором значения переменной(параметра)
	HANDLE inputDataEvent;
	///Событие "размораживания" главного потока исполнения директив
	HANDLE mainThreadStartExe;
	///Событие завершения исполнения директивы главным потоком
	HANDLE mainThreadStopExe;
	///Событие соединения с сервером
	HANDLE connectToServer;
	/**
	*	\brief Остановка всех потоков исполнения
	*/
	void stopThreads()
	{	
		a_th.stopThread();
		d_th.stopThread();
		main_th.stopThread();
	}
	/**
	*	\brief Запуск всех потоков исполнения
	*/
	void startThreads()
	{
		a_th.start();
		d_th.start();
		main_th.start();
	}
	/**
	*	\brief Функция выдачи результата о подключении к серверу.
	*	\return Результат подключения к серверу
	*/
	bool getServerConnectionResult(){return scResult;}
	/**
	*	\brief Функция возвращает флаг завершения всех попыток подключений
	*	\return Флаг завершения всех попыток подключений
	*/
	bool isConnectedToServer(){return allConnections;}
	/**
	*	\brief функция выставления флага завершения всех попыток подключений 
	*/
	void acceptConnectionToServer(bool _result);
	/**
	*	\brief функция возврата указателя на поток ИКФ
	*	\return Указатель на поток ИКФ
	*/
	AutoExecThread& getAutoExecThread(){return a_th;}
	/**
	*	\brief функция возврата указателя на главный поток
	*	\return Указатель на главный поток
	*/
	mainExecThread* getMainExecThread(){return &main_th;}
	/**
	 *	\brief Установка режима работы потока
	 *	\param md - режим работы
	 */
	void setUserThreadMode(th_mode md);
	/**
	 *	\brief Загрузка директивы. Необходимо для обмена данными между потоками исполнения директив
 	 *	\param _name - имя директивы
 	 *	\param _head - заголовок директивы
	 *	\param _values - значения параметров
	 *	\param _show_values - отображаемые значения параметров
 	 *	\param _logging - флаг протоколирования
	 */
	void writeStructure(QString _name, QString _head, QVariantList _values, QString _show_values,bool _logging);
	/**
	 *	\brief Выгрузка директивы. Необходимо для обмена данными между потоками исполнения директив
 	 *	\param _name - имя директивы
 	 *	\param _head - заголовок директивы
	 *	\param _values - значения параметров
	 *	\param _show_values - отображаемые значения параметров
  	 *	\param _logging - флаг протоколирования
	 */
	void readStructure(QString& _name,QString& _head, QVariantList& _values,QString& _show_values,bool& _logging);
	/**
	 *	\brief Задание полного имени командного файла
 	 *	\param _filePath - полное имя командного файла
	 */
	void setFilePath(QString _filePath){filePath = _filePath;}
	/**
	 *	\brief Возврат полного имени командного файла
 	 *	\return Полное имя командного файла
	 */
	QString getFilePath(){return filePath;}
	 /**
	 *	\brief Запись результата выполнения директивы
 	 *	\param _serverResult - результат выполнения директивы
	 */
	void writeRes(QVariant _serverResult);
	 /**
	 *	\brief Возврат результата выполнения директивы
 	 *	\return Результат выполнения директивы
	 */
	QVariant readRes();
	 /**
	 *	\brief Запись параметра подключения к серверу. 
	 *	Используется в ГПИД при подключении к серверу.
	 *	\param serverParam - параметр подключения
	 */
	void writeServerConnectParam(QString serverParam){serverConnectParam=serverParam;}
	 /**
	 *	\brief Запись параметра подключения к серверу 2. 
	 *	Используется в ГПИД при подключении к серверу 2.
	 *	\param serverParam - параметр подключения
	 */
	void writeServer2ConnectParam(QString serverParam){server2ConnectParam=serverParam;}
	/**
	 *	\brief Чтение параметра подключения к серверу. 
	 *	Используется в ГПИД при подключении к серверу.
	 * 	\return Параметр подключения
	 */
	QString readServerConnectParam(){return serverConnectParam;}
	/**
	 *	\brief Чтение параметра подключения к серверу 2. 
	 *	Используется в ГПИД при подключении к серверу 2.
	 * 	\return Параметр подключения
	 */
	QString readServer2ConnectParam(){return server2ConnectParam;}
	/**
	 *	\brief Тестирование модулей устройств МКПА
	 */
	void testModules();
	 /**
	 *	\brief Сохранение общего спсика устойств
	 *	Используется в ГПИД для обеспечения доступа к данным сервера из других потоков
	 *	\param _modules - данные по устройствам
	 */
	void setModules(QVariantList _modules){all_modules = _modules;}
	 /**
	 *	\brief Сохранение списка устройств для тестирования
	 *	Используется в ГПИД для обеспечения доступа к данным сервера из других потоков
	 *	\param _modules - данные по устройствам
	 */
	void setOptModules(QVariantList _modules){test_modules = _modules;}
	 /**
	 *	\brief Сохранение списка устройств для назначения зависимых модулей
	 *	Используется в ГПИД для обеспечения доступа к данным сервера из других потоков
	 *	\param _modules - данные по устройствам
	 */
	void setDepModules(QVariantList _dep_modules){dep_modules = _dep_modules;}
	 /**
	 *	\brief Получение общего списка устройств
	 *	Используется в ГПИД для обеспечения доступа к данным сервера из других потоков
	 *	\return Данные по устройствам
	 */
	QVariantList getModulesAsVariantList() const
	{
		return all_modules;
	}

	bool hasDevices() const
	{
		return !all_modules.isEmpty();
	}
	
	/**
	 *	\brief Получение списка устройств для тестирования
	 *	Используется в ГПИД для обеспечения доступа к данным сервера из других потоков
	 *	\return Данные по устройствам
	 */
	QVariantList getOptModules(){return test_modules;}
	 /**
	 *	\brief Получение списка устройств для назначения зависимых модулей
	 *	Используется в ГПИД для обеспечения доступа к данным сервера из других потоков
	 *	\return Данные по устройствам
	 */
	QVariantList getDepModules(){return dep_modules;}

	///Обновление  списков устройств
	void updateModuleList();
	///Получение статусов устройтв
	void getModulesStatus();
	///Передача серверу списка зависимых модулей
	void sendDepModules();
	///Установление соединения с сервером
	void setConnectToServer();
	QString getServerTime()
	{
		return main_th.getTimeMark();
	}
private:
	/// Флаг завершения всех попыток подключений к серверу
	bool allConnections;
	///Флаг результата подключения к серверу
	bool scResult;
	///Параметр подключения к серверу
	QString serverConnectParam;
	///Параметр подключения к серверу 2
	QString server2ConnectParam;
	///Результат выполнения директивы
	QVariant serverResult;
	///ГПИД
	mainExecThread main_th;
	///Поток ИКФ
	AutoExecThread a_th;
	///Поток исполнения директив в диалоговом режиме
	DialogExecThread d_th;
	///Синхронизация запись и выдачи результата исполнения последней директивы
	QMutex mutex;
	///Набор данных межпотокового взаимодействия. 
	///Используются для передачи из GUI потока в дополнительные потоки исполнения.
	///Заголовок директивы
	QString head;
	///Имя директивы
	QString name;
	///Список параметров директивы
	QVariantList values;
	///Отображаемые параметры команды
	QString show_values;
	///Полное имя командного файла
	QString filePath;
	///Флаг протоколирования
	bool logging;
	///Список устройств для тестирования
	QVariantList test_modules;
	///Список зависимых устройств
	QVariantList dep_modules;
	///Общий список устройств
	QVariantList all_modules;

	int last_device_number;
public slots:
	 /**
	 *	\brief Обработка сообщений от сервера о состоянии устройств
	 *
	 *	Производится обработка сообщения от сервера и запись текщуего состояния устройств в соответствующую модель #MKPA_state
	 *	\param device - идентификатор тестируемого устройства
	 *	\param Msg - сообщение с результатом тестирования устройства
	 *  \param time - временная метка
	 */
	void changeDeviceStatus(QString device, QString Msg,QString time);
	void trap(QString msg, int& code)//Перехватывает сигнал о недоступности монитора. Только в консольном режиме.
	{
		code = 2;
		LOGSMODEL::Instance().strToTestFile("Монитор не доступен.");
	}
signals:
	/**
	*	\brief Запрос на переподключение к COM объекту
	*	\param service_name - имя сервиса, соединение к которому закончилось ошибкой
	*/
	void askReconnect(int* ret_code, QString service_name);
	/**
	*	\brief Запрос на подтверждение действий
	*	\param Msg - сообщение
	*/
	void userAccept(int* flag, QString Msg);
	///Сигнал о завершении выполнения команды в диалоговом режиме
	void execFinishDM();
	/**
	*	\brief Сигнал блокировки/разблокировки отладчика при переходе в диалоговый режим
	*	\param block - флаг блокировки
	*/
	void setDebuggerBlock(bool block);
	/**
	*	\brief Сигнал вывода сообщения об изменении статуса устройством
	*	\param device - имя устройства
	*	\param state - статус устройства
	*/
	void makeToastMsg(QString device,QString state);
	/**
	*	\brief Сигнал закрытия окна инициализации
	*/
	void closeInit();
	/**
	*	\brief Сигнал смены режима работы
	*	\param modeName - режим работы
	*/
	void changemode(QString modeName);
	/**
	*	\brief Сигнал появления ошибки исполнения на сервере. Появляется по команде выбора альтернативы
	*	\param error - сообщение об ошибке
	*/
	void serverError(const QString& error);
	/**
	*	\brief Сигнал необходимости ввода данных,задание значения переменной(параметру), оператором (Автоматический режим
	*	\param text - информация о вводимом параметре
	*	\param name - имя параметра
	*	\param reg_limit - ограничения допустимых значений для переменной(параметра),задается в виде мини программы понятной МИИПу
	*/
	void inputValue(const QString& text,const QString& name,const QString& reg_limit);
	/**
	*	\brief Сигнал окончания тестирования устройства
	*	\param module - имя модуля
	*	\param device - имя устройства
	*	\param Msg - сообщение о результатах тестирования
	*/
	void testRes(QString module, QString device, QString Msg);
};


#endif