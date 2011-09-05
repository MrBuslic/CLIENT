#ifndef EXECTHREAD_H
#define EXECTHREAD_H
#include <QtGui>
#include <QtCore>
#include <windows.h>
#include <loki/Singleton.h>
#include <boost/noncopyable.hpp>
#include <QScriptEngine>
#include "../main_page/configdialog.h"
#include "../logs/logs_model.h"
#include "../AppServer.h"
#include "../common.h"

///Режимы исполнения директив (AM - автоматический режим, DM - диалоговый режим)
enum th_mode {AM,DM};
enum mth_exe_mode {NORMAL,QUERY_MODULES_STATUS,UPDATE_MODULES_LIST,TEST_MODULES,TERMINATE};

class DataStructure;

typedef Loki::SingletonHolder<DataStructure, Loki::CreateUsingNew, Loki::NoDestroy> ITCObject;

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

/**
 *	\brief Поток исполнения директив в заданном режиме
 *	
 *	Является промежуточным звеном между главным потоком исполнения директив (ГПИД)
 *	и графическим интерфейсом пользователя. 
 *	Сформированный заголовок директивы с данными передается в ГПИД
 * 
 */
class UserExecThread: public QThread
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
	 *	\brief Установка режима работы потока
	 *	\param md - режим работы
	 */
	void setMode(th_mode md){mode = md;}
	/**
	 *	\brief Выдача режима работы потока
	 *	\return Возвращает режим работы
	 */
	int getMode(){return mode;}
	/**
	 *	\brief Задание конечного результата выполнения директивы.
	 *	Используется при повторных попытках исполнения директивы (при предыдущих ошибках исполнения).
	 *	\param _lastRes - конечный результат исполнения директивы
	 */
	void setLastRes(QVariant _lastRes){lastRes = _lastRes;}
	/**
	 *	\brief Получение конечного результата выполнения директивы.
	 *	\return Возвращает конечный результат выполнения директивы
	 */
	QVariant getLastRes(){return lastRes;}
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
	/**
	 *	\brief Подключение мехнизма исполнения интерпретируемой программы (МИИП)
 	 *	\param engine - МИИП
	 */
	void setEngine(QScriptEngine* engine);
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
	///Сигнал о завершении выполнения команды в диалоговом режиме
	void execFinishDM();
	///Сигнал о завершении выполнения команды в автоматическом режиме
	void execFinishAM(bool stopped);
private:
	///Режим работы
	th_mode mode;
	///Флаг отмены исполнения директив
	bool stopped;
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
	///Конечный результат выполнения директивы
	QVariant lastRes;
	///Стек команд
	QVariantList commandLIFO;
	///Стек имен ИКМ
	QStringList fileNameLIFO;
	//МИИП
	QScriptEngine* engine;
	///Список привязки имен функции перехвата команд из ИП с их реализацией
	QMap<QString, QScriptEngine::FunctionSignature> fs_map;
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
		u_th.stopThread();
		main_th.stopThread();
	}
	HANDLE devicesStatus;
	///Событие "размораживания" потока исполнения директив в заданном режиме
	HANDLE userThreadExec;
	///Событие появления ошибки на сервере при исполнении директивы
	HANDLE serverErrorEvent;
	///Событие "размораживания" главного потока исполнения директив
	HANDLE mainThreadStartExe;
	///Событие завершения исполнения директивы главным потоком
	HANDLE mainThreadStopExe;
	bool allTryToConnectFinished(){return allConnections;}
	void acceptConnection(){allConnections = true;}
	/**
	 *	\brief подача сигнала на выдачу интерфейса с альтернативами. 
	 *	Выводится при появлении события ошибки на сервере.
	 *	\param log_str - сообщение, с именем директивы в которой произошла ошибка
	 */
	void controlPanel(const QString& log_str){emit serverError("Ошибка оператора: "+log_str);}
	/**
	 *	\brief Выдача указателя на поток исполнения директив в заданном режиме 
	 *	\return Указатель на поток исполнения директив в заданном режиме
	 */
	UserExecThread* getUserExecThread(){return &u_th;};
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
	 *	\brief Подача сигнала о смене страницы (смене режима) и выдача информации об этом в протокол
	 *	\param msg - сообщение в протокол
	 *	\param pageName - имя страницы (режима)
	 */
	void changeExeMode(QString pageName){emit changeMode(pageName);}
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
	 *	\brief Задание пути к папке с файлом
 	 *	\param _filePath - путь к папке с файлом
	 */
	void setFilePath(QString _filePath){u_th.setCurPath(_filePath.left(_filePath.lastIndexOf('/')));};
	/**
	 *	\brief Задание имени файла
 	 *	\param _fileName - имя файла
	 */
	void setFileName(QString _fileName){fileName = _fileName;};
	/**
	 *	\brief Задание имени файла
 	 *	\param _fileName - имя файла
	 */
	QString getFileName(){return fileName;};
	void writeRes(QVariant _serverResult, QString _log_str);
	void readRes(QVariant& _serverResult, QString& _log_str);
	void setModules(QVariantList _modules){test_modules = _modules;}
	QVariantList getModules(){return test_modules;}
	void writeServerConnectParam(QString serverParam){serverConnectParam=serverParam;}
	QString readServerConnectParam(){return serverConnectParam;}
	void writeMonitorConnectParam(QString monitorParam){monitorConnectParam=monitorParam;}
	QString readMonitorConnectParam(){return monitorConnectParam;}
	void setServerConnectResult(bool _scResult){scResult = _scResult;}
	bool getServerConnectResult(){return scResult;}
	void setMonitorConnectResult(bool _mcResult){mcResult = _mcResult;}
	bool getMonitorConnectResult(){return mcResult;}
	void emitSignalChangeMode(QString modeName){emit changeMode(modeName);}
	void updateModuleList();
	void testModules();
	void getModulesStatus();
private:
	/// Флаг завершения всех попыток подключений
	bool allConnections;
	bool mcResult;
	bool scResult;
	QVariantList test_modules;
	QString serverConnectParam;
	QString monitorConnectParam;
	QString logStr;
	QVariant serverResult;
	mainExecThread main_th;
	UserExecThread u_th;
	QFile* statusLogFile;
	QString fileName;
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
	void closeInit();
	void changeMode(QString modeName);
	void serverError(const QString& error);
	void testRes(QString module, QString device, QString Msg);
};


#endif