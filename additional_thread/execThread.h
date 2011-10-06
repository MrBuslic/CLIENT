#ifndef EXECTHREAD_H
#define EXECTHREAD_H
#include <QtGui>
#include <QtCore>
#include <windows.h>
#include <loki/Singleton.h>
#include <boost/noncopyable.hpp>
#include <QScriptEngine>
#include <QScriptEngineDebugger>
#include "../main_page/configdialog.h"
#include "../logs/logs_model.h"
#include "../AppServer.h"
#include "../common.h"

class MyMsg : public QMessageBox
{
	Q_OBJECT
public:
	MyMsg(QString _text);
private:
	int i;
	QTimer* updateTimer;
	QString text;
public slots:
	void updateText();
};

typedef QMap<QString, QScriptEngine::FunctionSignature> str_fs_map;
typedef QMap<QString,QString> str_map;
///Режимы исполнения директив (AM - автоматический режим, DM - диалоговый режим)
enum th_mode {AM,DM};
enum mth_exe_mode {NORMAL,QUERY_MODULES_STATUS,UPDATE_MODULES_LIST,TEST_MODULES,TERMINATE,SET_DEP_MODULES};

class DataStructure;

typedef Loki::SingletonHolder<DataStructure, Loki::CreateUsingNew, Loki::NoDestroy> ITCObject;

class monitorInitThread: public QThread
{
	Q_OBJECT
public:
};

/**
 *	\brief Главный поток исполнения директив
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
	 *	\brief Выдача режима работы потока
	 *	\return Возвращает режим работы
	 */
	int getMode(){return mode;}
	/**
	 *	\brief Запустить поток
	 *
	 */
	void run();
	/**
	 *	\brief Исполнение директив
	 *
	 */
	static void exe();
	/**
	 *	\brief Остановка потока
	 *
	 */
	void stopThread();
private:
	QMutex mutex;
	mth_exe_mode mode;
	/**
	 *	\brief Флаг выполнения потока
	 *
	 *  true - работать, false - остановить поток
	 */
	bool flag;

};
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
signals:
	///Сигнал о завершении выполнения команды в диалоговом режиме
	void execFinishDM();
};

/**
 *	\brief Поток исполнения директив в заданном режиме
 *	
 *	Является промежуточным звеном между главным потоком исполнения директив (ГПИД)
 *	и графическим интерфейсом пользователя. 
 *	Сформированный заголовок директивы с данными передается в ГПИД
 * 
 */
class AutoExecThread: public QThread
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
	/**
	 *	\brief Очистка очереди исполнения текущего командного файла
	 */
	void clearCurProgram(){currentProgram.clear();}
	/**
	 *	\brief Прямое выставление текущей команды
 	 *	\param program - список строк ИКМ
 	 *	\param fileName - имя ИКМ
	 */
	void setCurrentProgram(QStringList program,QString fileName);
	/**
	 *	\brief Выдача пути (папки) текущего исполняющегося командного файла (ИКМ)
	 *	\return Возвращает путь к текущему ИКМ
	 */
	QString getCurPath(){return curPath;}
	/**
	 *	\brief Задание пути (папки) для следующего ИКМ
	 *	\param path - путь к папке с ИКМ
	 */
	void setCurPath(QString path){curPath = path;}
	/**
	 *	\brief Добавление в начало стека неисполненных директив командного файла.
 	 *	\param program - список строк ИКМ
 	 *	\param fileName - имя ИКМ
	 */
	void addProgramToStack(QStringList program,QString fileName);
	/**
	 *	\brief Временно отложить исполнение текущего командного файла.
	 *	Добавление в начало стека неисполненных директив текущего исполняющегося командного файла.
	 */
	void delayCurrentCommand(){addProgramToStack(currentProgram,curFileName);}
	void loadProgram();
	/**
	 *	\brief Подключение мехнизма исполнения интерпретируемой программы (МИИП)
 	 *	\param engine - МИИП
	 */
	void setEngine(QScriptEngine* _engine);
	/**
	 *	\brief Временное хранение последней исполненной директивы
 	 *	\param name - имя директивы
 	 *	\param head - заголовок директивы
	 *	\param values - значения параметров
	 */
	void setAutoModeLC(QString name,QString head,QVariantList values);
	///Функции перехвата команд из ИП 
	/**
	*	\brief Функция исполнение директив исполняемых сервером
	*	\param ctx - контекст
	*	\param eng - МИИП
	*	\return Возвращает результат выполнения в ИП
	*/
	static QScriptValue execFunction(QScriptContext* ctx, QScriptEngine*eng); 
	/**
	*	\brief Функция перехода в диалоговый режим
	*	\param ctx - контекст
	*	\param eng - МИИП
	*	\return Возвращает результат выполнения в ИП
	*/
	static QScriptValue toDialog(QScriptContext* ctx, QScriptEngine*eng);
	/**
	*	\brief Функция прекращения выполнения текущего процесса
	*	и продолжение выполнения вызвавшего его процесса (для процесса верхнего уровня - закончить выполнение контроля).
	*	\param ctx - контекст
	*	\param eng - МИИП
	*	\return Возвращает результат выполнения в ИП
	*/
	static QScriptValue exit(QScriptContext* ctx, QScriptEngine*eng);
	/**
	*	\brief Функция прекращения выполнения текущего процесса и всех вызвавших его процессов. 
	*	Управление передается в меню, из которого был вызван процесс верхнего уровня.
	*	\param ctx - контекст
	*	\param eng - МИИП
	*/
	static QScriptValue stop(QScriptContext* ctx, QScriptEngine*eng);
	/**
	*	\brief Функция запускает процесс с указанным именем, по окончании которого возвратить управление в текущий процесс.
	*	\param ctx - контекст
	*	\param eng - МИИП
	*	\return Возвращает результат выполнения в ИП
	*/
	static QScriptValue execScript(QScriptContext* ctx, QScriptEngine*eng);
	/**
	*	\brief НЕ РЕАЛИЗОВАНА
	*	\return Возвращает результат выполнения в ИП
	*/
	static QScriptValue inInform(QScriptContext* ctx, QScriptEngine*eng);
	static QScriptValue printText(QScriptContext* ctx, QScriptEngine*eng);
	static QScriptValue alternative(QScriptContext* ctx, QScriptEngine*eng);
	void setDebug(bool _debug){debug = _debug;}
	bool isDebug(){return debug;}
	void clearCommandStack();
public slots:
	///Обработка кнопок меню с ошибкой исполнения команд на сервере в автоматическом режиме
	/**
	*	\brief Продолжить выполнение процесса управления, не обращая внимания на результат выполнения оператора СПО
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
signals:
	///Сигнал о завершении выполнения команды в автоматическом режиме
	void execFinishAM(bool stopped);
private:
	QMutex mutex;
	QScriptEngine* this_engine;
	str_map com_map; 
	QScriptEngine* engine;
	///Режим работы
	th_mode mode;
	///Флаг отмены исполнения директив
	bool stopped;
	bool debug;
	///Флаг прекращения работы потока
	bool flag;
	///Имя текущего ИКМ
	QString curFileName;
	///Путь (папка)текущего ИКМ
	QString curPath;
	///Список строк ИКМ
	QStringList currentProgram;
	///Последняя исполненная директива
	QVariantMap last_com;
	///Стек команд
	QVariantList commandLIFO;
	///Стек имен ИКМ
	QStringList fileNameLIFO;
	///Список привязки имен функции перехвата команд из ИП с их реализацией
	str_fs_map fs_map;
	///Подключение функции перехвата команд из ИП к МИИП
	void connectDirectivesToEngine(QScriptEngine* eng,QString name,QString header);
};


/**
 *	\brief Класс ответственный за межпотоковое взаимодействие
 *	Порождает два потока исполнения и предоставляет им свои ресурсы для обмена данными
 *	
 */
class DataStructure: public QObject,public boost::noncopyable
{
	Q_OBJECT
public:
	friend struct Loki::CreateUsingNew<DataStructure>;
	DataStructure(QObject* parent=0);
	~DataStructure()
	{
		statusLogFile->close();
		a_th.stopThread();
		d_th.stopThread();
		main_th.stopThread();
	}
	HANDLE devicesStatus;
	///Событие "размораживания" потока исполнения директив в заданном режиме
	HANDLE autoThreadExec;
	HANDLE backToAM;
	HANDLE dialogThreadExec;
	///Событие появления ошибки на сервере при исполнении директивы
	HANDLE serverErrorEvent;
	HANDLE inputDataEvent;
	///Событие "размораживания" главного потока исполнения директив
	HANDLE mainThreadStartExe;
	///Событие завершения исполнения директивы главным потоком
	HANDLE mainThreadStopExe;
	HANDLE debuggerIsTouched;
	bool allTryToConnectFinished(){return allConnections;}
	void acceptConnection(){allConnections = true;}
	AutoExecThread* getAutoExecThread(){return &a_th;};
	/**
	 *	\brief Установка режима работы потока
	 *	\param md - режим работы
	 */
	void setUserThreadMode(th_mode md);
	/**
	 *	\brief Подача сигнала закрытия окна инициализации
	 */
	void closeIniDial(){emit closeInit();}
	/**
	 *	\brief Запись директивы в ресурсы для обмена данными между потоками исполнения директив
 	 *	\param name - имя директивы
 	 *	\param head - заголовок директивы
	 *	\param values - значения параметров
	 */
	void writeStructure(QString _name, QString _head, QVariantList _values);
	/**
	 *	\brief Чтение директивы из ресурсов для обмена данными между потоками исполнения директив
 	 *	\param name - имя директивы
 	 *	\param head - заголовок директивы
	 *	\param values - значения параметров
	 */
	void readStructure(QString& _name,QString& _head, QVariantList& _values);
	/**
	 *	\brief Задание полного пути с полным именем файла
 	 *	\param _filePath - полный путь к файлу
	 */
	void setFilePath(QString _filePath){filePath = _filePath;}
	QString getFilePath(){return filePath;}
	void writeRes(QVariant _serverResult, QString _log_str);
	void readRes(QVariant& _serverResult, QString& _log_str);
	void setModules(QVariantList _modules){all_modules = _modules;}
	void setOptModules(QVariantList _modules){test_modules = _modules;}
	void setDepModules(QVariantList _dep_modules){dep_modules = _dep_modules;}
	QVariantList getModules(){return all_modules;}
	QVariantList getOptModules(){return test_modules;}
	QVariantList getDepModules(){return dep_modules;}
	void writeServerConnectParam(QString serverParam){serverConnectParam=serverParam;}
	QString readServerConnectParam(){return serverConnectParam;}
	void setServerConnectResult(bool _scResult){scResult = _scResult;}
	bool getServerConnectResult(){return scResult;}
	void updateModuleList();
	void testModules();
	void getModulesStatus();
	void sendDepModules();
	void emitChangeMode(QString modeName){emit changemode(modeName);}
private:
	/// Флаг завершения всех попыток подключений
	bool allConnections;
	bool scResult;
	QVariantList test_modules;
	QVariantList dep_modules;
	QVariantList all_modules;
	QString serverConnectParam;
	QString logStr;
	QVariant serverResult;
	mainExecThread main_th;
	AutoExecThread a_th;
	DialogExecThread d_th;
	QFile* statusLogFile;
	QString fileName;
	QString filePath;
	QMutex mutex;
	QString head;
	QString name;
	QVariantList values;
	void statusChangeToFile(const QString& time);
public slots:
	 /**
	 *	\brief Обработка сообщений от сервера с требованием подтверждения пользователя
	 *
	 *	\param Msg - сообщение с запросом на подтверждение
	 *	\param flag - указатель на результат подтверждения
	 */
	void userAccept(QString Msg, bool& flag);
	 /**
	 *	\brief Обработка сообщений от сервера о состоянии устройств
	 *
	 *	Производится обработка сообщения от сервера и запись текщуего состояния устройств в соответствующую модель #MKPA_state
	 *	\param device - идентификатор тестируемого устройства
	 *	\param Msg - сообщение с результатом тестирования устройства
	 */
	void changeDeviceStatus(QString device, QString Msg,QString time);
	/**
	*	\brief Функция добавления сообщения в Протокол
	*	\param str - сообщение
	*/
	void toProtocols(QString str)
	{
		LOGSMODEL::Instance().addProtocol(str);
	}
	/**
	*	\brief Функция добавления сообщения в Журнал
	*	\param str - сообщение
	*/
	void toLogs(QString str)
	{
		LOGSMODEL::Instance().addLog(str);
	}
signals:
	void execFinishDM();
	void setDebuggerBlock(bool block);
	void makeToastMsg(QString device,QString msg);
	void closeInit();
	void changemode(QString modeName);
	void serverError(const QString& error);
	void inputValue(const QString& text,const QString& name,const QString& reg_limit);
	void testRes(QString module, QString device, QString Msg);
};


#endif