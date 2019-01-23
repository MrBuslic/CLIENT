#ifndef EXEC_THREAD_H
#define EXEC_THREAD_H
#include <QtCore>
#include <QScriptEngine>
#include <QScriptEngineDebugger>
#include "../logs/logs_model.h"
#include "../xmlreader/myxmlreader.h"
#include "../client_options.h"
#include "exec_params.h"
#include "../AppServer.h"
#include "srvcontroller.h"
#include "../Ibep/IbepClass.h"
#include <QScriptEngineAgent>
///Список сокращений
///МИИП - мехнизм исполнения интерпретируемой программы
///ГПИД - главный поток исполнения директив
///ИКФ - исполняющийся командный файл
///МКПА - многоцелевая контрольно-проверочная аппаратуры 


class CmdAgent : public QScriptEngineAgent
{
public :
	CmdAgent(QScriptEngine* eng) : QScriptEngineAgent(eng)
	{
		
	}
	void contextPop()
	{
		execBV();
	}
	void contextPush()
	{
		execBV();
	}
	void functionEntry(qint64 /*scriptId*/)
	{
		execBV();
	}
	void functionExit(qint64 /*scriptId*/, const QScriptValue& /*returnValue*/)
	{
		execBV();
	}
	void addCommand(const QString& bv_cmd)
	{
		bv_cmd_queue.push_back(bv_cmd);
	}
private:
	void execBV();
	QStringList bv_cmd_queue;
};


///Тип таблица связи имен функций их сигнатурой - QScriptValue f(QScriptContext *, QScriptEngine *)
typedef QMap<QString, QScriptEngine::FunctionSignature> str_fs_map;
/**
 *!\class BPInfo
 *	\brief Свойства точки останова
 */
struct BPInfo
{
public:
	/**
	*	\brief Конструктор класса BPInfo
	*	\param fileName - имя файла
	*	\param lineNumber - номер строки
	*	\param ignoreCount - число пропусков
	*	\param _condition - состояние
	*	\param singleShot - флаг однократной реакции
	*	\param _enabled - вкл/выкл
	*/
	BPInfo(QString fileName, int lineNumber, int ignoreCount, QString _condition, bool singleShot, bool _enabled)
		: file_name(fileName), line_num(lineNumber), ignore(ignoreCount), condition(_condition), 
		single_shot(singleShot), enabled(_enabled) {}
	///Имя файла
	QString file_name;
	///Номер строки
	int line_num;
	///Число пропусков
	int ignore;
	///Состояние
	QString condition;
	///Флаг однократной реакции
	bool single_shot;
	///Вкл/Выкл
	bool enabled;
};
/**
 *!\class Evaluator
 *	\brief Исполнитель директив и файлов ИОК
 */
class Evaluator : public QObject
{
	Q_OBJECT
public:
	/**
	*	\brief Конструктор класса Evaluator
	*	\param options - настройки программы
	*	\param parent - родительский графический объект
	*/
	Evaluator(const ClientOptions* options, QObject* parent = 0);
	/// Деструктор класса Evaluator
	~Evaluator();
	/**
	*	Список текущих параметров:
	*	DEBUG - отладка
	*	NESTING_LVL - уровень вложенности процессов
	*	CURRENT_PATH - путь к текущему исполняемому файлу
	*	DIRECTIVE_SIGNAL - флаг подачи сигнала окончания исполнения директивы(вкл при начале выполнения из режима диалог)
	*	STOP_EVALUATE - флаг отмены исполнения ИКФ
	*/
	enum PARAMS {DEBUG = 0, NESTING_LVL, CURRENT_PATH, DIRECTIVE_SIGNAL, FROM_ALTERNATIVE, STOP_EVALUATE, NPK_ERROR, DOC_PATH};
	/**
	 *	\brief Выдает набор именных временных интервалов
	 *	\return Набор именных временных интервалов
	 */
	const QMap<QString, int> getTimeMap();
	/**
	 *	\brief Выдает значение параметра исполнителя
	 *	\param param - параметр исполнителя
	 *	\return Значение параметра
	 */
	QVariant getParam(Evaluator::PARAMS param);
	/**
	 *	\brief Устанавливает значение параметра исполнителя
	 *	\param param - параметр исполнителя
	 *	\param val - значение параметра
	 */
	void setParam(Evaluator::PARAMS param, QVariant val);
	/**
	 *	\brief Возврат указателя на МИИП
 	 *	\return Указатель на МИИП
	 */
	QScriptEngine* getEngine();
	/**
	 *	\brief Подключение МИИП
 	 *	\param _engine - МИИП
	 *	\param need_connect - флаг необходимости подключения ндикаторов и переопределения функций
	 */
	void setEngine(QScriptEngine* _engine, bool need_connect = true);
	/**
	 *	\brief Подключение всех индикаторов к МИИП и переопределение функций
 	 *	\param _engine - МИИП
	 */
	void connectVarsToEngine(QScriptEngine* _engine);
	/**
	*	\brief Запись значения переменной под заданным именем в файл
	*	\param name - имя переменной
	*	\param value - значение переменной
	*/
	void setVarValue(const QString& name, QVariant value);
	/**
	*	\brief Выдает значение переменной по имени 
	*	При отсутствии переменной с таким именем возвращает 0.
	*	\param name - имя переменной
	*	\return Значение переменной
	*/
	QVariant getVarValue(const QString& name);
	/**
	*	\brief Исполнение командного файла МИИПом
	*	\param fileName - имя файла
	*	\param _engine - МИИП
	*	\param reset_nesting_level - флаг сброса текущего уровня вложенности
	*/
	bool evaluateFile(QString fileName, QScriptEngine* _engine, bool reset_nesting_level = false);
	/**
	*	\brief Обработка ошибок, возникших при выполнении ИОКов
	*	\param eng - МИИП
	*/
	void protocolEngineErrors(QScriptEngine* eng);
	/**
	*	\brief Возвращает полный список точек останова отладчика
	*	\return Список точек останова отладчика
	*/
	QList<BPInfo> getBreakPoints();
	/**	
	*	\brief Исполняет текущую заданную директиву
	*/
	void evaluateDirective();
	/**	
	*	\brief Запуск исполнения
	*	Если текущий режим "Автомат" или "Редактор" исполняет файл название которого хранится в ITCObject
	*	Если текущий режим "Диалог" исполняет директиву, которая хранится в ITCObject
	*/
	void evaluate();
	/**	
	*	\brief Останавливает все процессы исполнения
	*/
	void abortAll();
	///Контроллер доступа к функциям серверов
	ServerController* srv_controller;
	///Синхронизация загрузки и выгрузки директив
	QMutex mutex;
	static bool twoBSReady();
public slots:
	/**	
	*	\brief Останавливает процесс исполнения
	*/
	void stopEvaluate();
	void npkError(int code, QString msg);
	/**
	*	\brief Выставление флага игнорирования исключения
	*	Используется для пропуска исключений, специально генерируемых для корректного завершения работы МИИП
	*/
	void disableExceptionMsg();
	/**
	*	\brief Задание точки останова
	*	\param fileName - имя файла
	*	\param lineNumber - номер строки
	*	\param hitCount - число попаданий
	*	\param ignoreCount - число пропусков
	*	\param condition - состояние
	*	\param single_shot - флаг однократности
	*	\param enabled - флаг доступности
	*/
	void setBreakPoint(QString fileName, int lineNumber, int ignoreCount, QString condition, bool single_shot, bool enabled);
	/**
	*	\brief Задание точки останова
	*	\param fileName - имя файла
	*	\param lineNumber - номер строки
	*/
	void removeBreakPoint(QString fileName, int lineNumber);
	static str_fs_map getIbepFsMap();
signals :
	/**
	*	\brief Сигнал о завершении исполнения командного файла из редактора
	*/
	void finishEditorExec();
	/**
	*	\brief Сигнал о завершении исполнения командного файла в автоматическом режиме
	*	\param stopped - флаг принудительного завершения исполнения
	*/
	void execFinishAM(bool stopped);
private :
	static bool ibepFuncCheck(QString name);
	QString document_path;
	QVariantList npk_err;
	static QVariant createEmptyVal(QString val_type, QVariant def_val);
	///Флаг подачи сигнала окончания исполнения директивы(вкл при начале выполнения из режима диалог)
	bool directiveSignal;
	/**
	*	\brief Чтение списка счетчиков наработки
	*/
	void readIndicators();
	/**
	*	\brief Создание списка привязки сервисных директив
	*/
	void setServiceDirectives();
	///Механизм параллельного(независимого от мехнизма исполнения интерпретируемой программы) исполнения отдельных директив
	QScriptEngine* dial_engine;
	/**
	*	\brief Задание значения переменной процесса
	*	\param ctx - контекст
	*	\param name - имя переменной
	*	\param val - значение
	*	\return Результат выполнения в командный файл
	*/
	static void findAndSetVar(QScriptContext* ctx, const QString& name, QScriptValue val);
	/**
	*	\brief Поиск переменной в процесса
	*	\param ctx - контекст
	*	\param name - имя переменной
	*	\return Значение найденной переменной
	*/
	static QScriptValue findVar(QScriptContext* ctx, const QString& name);
	///Список точек останова отладчика
	QList<BPInfo> bp_list;
	///Настройки программы
	const ClientOptions* op;
	///Дополнительный флаг отсекающий(специально созданные) сообщения об ошибках
	bool exception_msg;
	///Уровень вложенности
	int nesting_lvl;
	///Набор именных временных интервалов
	QMap<QString, int> time_map;
	///Таблица связи имен команд с их заголовками
	QList<ComDataForEval> com_list; 
	///Главный МИИП. По умолчанию устанавливается внутрипотоковый МИИП. Может быть задан извне.
	QScriptEngine* engine;
	///Флаг отмены исполнения ИКФ
	bool stopped;
	///Флаг отладки
	bool debug;
	///Флаг исполнения из окна выбора альтернативных действий
	bool from_alternative;
	///Путь (папка)текущего ИКФ
	QString curPath;
	///Список привязки имен функции сервисных директив с их реализацией
	str_fs_map fs_map;
	str_fs_map prop_ibep_map;
	///Настройки хранения переменных
	std::shared_ptr<QSettings> vars_settings;
	///Набор именных индикаторов
	QMap<QString, QString> indicators;
	/**
	*	\brief Подключение функции перехвата директив из ИКФ к МИИП
	*	\param eng - МИИП
	*	\param name - имя директивы
	*	\param header - заголовок директивы
	*	\param fs - сигнатура функции
	*	\param flags - флаги режима работы функции
	*/
	void connectFunctionToEngine(QScriptEngine* eng, ComDataForEval com_data, QScriptEngine::FunctionSignature fs, const QScriptValue::PropertyFlags &flags);
	/**
	*	\brief Формирование и выдача сообщения о неверном количестве параметров оператора
	*	\param params_count - текущее количество параметров
	*	\param need_params - требуемое количество параметров
	*	\param name - имя директивы
	*/
	static void errorToProtocol(int params_count, int need_params, QString name);
public : 
	void updateCommands();
	QString getIndicatorHead(const QString& _name);
	QSettings* getSettings();
		/**
	*	\brief Функция исполнение директив исполняемых сервером
	*	\param ctx - контекст
	*	\param eng - МИИП
	*	\return Результат выполнения в командный файл
	*/
	static QScriptValue execFunction(QScriptContext* ctx, QScriptEngine* eng); 
	/**
	*	\brief Оператор инициализации режима ДИАЛОГ
	*	\param ctx - контекст
	*	\param eng - МИИП
	*	\return Результат выполнения в командный файл
	*/
	static QScriptValue toDialog(QScriptContext* ctx, QScriptEngine* eng);
	/**
	*	\brief Оператор окончания процесса
	*	\param ctx - контекст
	*	\param eng - МИИП
	*	\return Результат выполнения в командный файл
	*/
	static QScriptValue exit(QScriptContext* ctx, QScriptEngine* eng);
	/**
	*	\brief Функция прекращения выполнения текущего процесса и всех вызвавших его процессов. 
	*	Управление передается в меню, из которого был вызван процесс верхнего уровня.
	*	\param ctx - контекст
	*	\param eng - МИИП
	*	\return Результат выполнения в командный файл
	*/
	static QScriptValue stop(QScriptContext* ctx, QScriptEngine* eng);
	/**
	*	\brief Функция запускает процесс с указанным именем, по окончании которого возвратить управление в текущий процесс.
	*	Оператор инициализации процесса
	*	\param ctx - контекст
	*	\param eng - МИИП
	*	\return Результат выполнения в командный файл
	*/
	static QScriptValue execScript(QScriptContext* ctx, QScriptEngine* eng);
	/**
	*	\brief Задание значения переменной(параметру) с заданными условиями
	*	Оператор ввода
	*	\param ctx - контекст
	*	\param eng - МИИП
	*	\return Результат выполнения в командный файл
	*/
	static QScriptValue inInform(QScriptContext* ctx, QScriptEngine* eng);
	/**
	*	\brief Оператор вывода в протокол процесса
	*	\param ctx - контекст
	*	\param eng - МИИП
	*	\return Результат выполнения в командный файл
	*/
	static QScriptValue printText(QScriptContext* ctx, QScriptEngine* eng);
	/**
	*	\brief Вывод панели альтернативных решений продолжения исполнения командного файла
	*	Выдает меню со списком альтернатив
	*	\param ctx - контекст
	*	\param eng - МИИП
	*	\return Результат выполнения в командный файл
	*/
	static QScriptValue alternative(QScriptContext* ctx, QScriptEngine* eng);
	/**
	*	\brief Функция чтения уровеня вложенности процесса
	*	\param ctx - контекст
	*	\param eng - МИИП
	*	\return Результат выполнения в командный файл
	*/
	static QScriptValue readNestingLvl(QScriptContext* ctx, QScriptEngine* eng);
	/**
	*	\brief Функция чтения значения переменной
	*	\param ctx - контекст
	*	\param eng - МИИП
	*	\return Результат выполнения в командный файл
	*/
	static QScriptValue readProperty(QScriptContext* ctx, QScriptEngine* eng);
	/**
	*	\brief Функция обработки ошибки записи в переменную только для чтения
	*	\param ctx - контекст
	*	\param eng - МИИП
	*/
	static QScriptValue writePropertyErrorCatch(QScriptContext* ctx, QScriptEngine* eng);
	/**
	*	\brief Оператор вывода в протокол испытаний
	*	\param ctx - контекст
	*	\param eng - МИИП
	*	\return Результат выполнения в командный файл
	*/
	static QScriptValue textToFile(QScriptContext* ctx, QScriptEngine* eng);
	/**
	*	\brief Оператор пропуска НПК
	*	\param ctx - контекст
	*	\param eng - МИИП
	*	\return Результат выполнения в командный файл
	*/
	static QScriptValue skipNPK(QScriptContext* ctx, QScriptEngine* eng);
	/**
	*	\brief Оператор преобразования формата времени
	*	\param ctx - контекст
	*	\param eng - МИИП
	*	\return Результат выполнения в командный файл
	*/
	static QScriptValue convertTime(QScriptContext* ctx, QScriptEngine* eng);
	/**
	*	\brief Оператор восстановления значений переменных
	*	\param ctx - контекст
	*	\param eng - МИИП
	*	\return Результат выполнения в командный файл
	*/
	static QScriptValue restoreVars(QScriptContext* ctx, QScriptEngine* eng);
	static QScriptValue restoreVarsFromFile(QScriptContext* ctx, QScriptEngine* eng);
	static QScriptValue storeVarsToFile(QScriptContext* ctx, QScriptEngine* eng);
	/**
	*	\brief Оператор записи значений переменных на жесткий диск
	*	\param ctx - контекст
	*	\param eng - МИИП
	*	\return Результат выполнения в командный файл
	*/
	static QScriptValue storeVars(QScriptContext* ctx, QScriptEngine* eng);
	/**
	*	\brief Оператор множественного выбора
	*	\param ctx - контекст
	*	\param eng - МИИП
	*	\return Результат выполнения в командный файл
	*/
	static QScriptValue chooseVal(QScriptContext* ctx, QScriptEngine* eng);
	/**
	*	\brief Оператор выставления длины автоматического отступа
	*	\param ctx - контекст
	*	\param eng - МИИП
	*	\return Результат выполнения в командный файл
	*/
	static QScriptValue setPadding(QScriptContext* ctx, QScriptEngine* eng);
	/**
	*	\brief Оператор получения длины автоматического отступа
	*	\param ctx - контекст
	*	\param eng - МИИП
	*	\return Результат выполнения в командный файл
	*/
	static QScriptValue getPadding(QScriptContext* ctx, QScriptEngine* eng);
	/**
	*	\brief Оператор начала записи сообщений журнала и протокола в файл с общим именем
	*	\param ctx - контекст
	*	\param eng - МИИП
	*	\return Результат выполнения в командный файл
	*/
	static QScriptValue startReceiveLogs(QScriptContext* ctx, QScriptEngine* eng);
	/**
	*	\brief Оператор окончания записи сообщений журнала и протокола в файл с общим именем
	*	\param ctx - контекст
	*	\param eng - МИИП
	*	\return Результат выполнения в командный файл
	*/
	static QScriptValue stopReceiveLogs(QScriptContext* ctx, QScriptEngine* eng);
	static QScriptValue readFileToByteArray(QScriptContext* ctx, QScriptEngine* eng);
	static QScriptValue writeByteArrayToFile(QScriptContext* ctx, QScriptEngine* eng);
	static QScriptValue intToDbl(QScriptContext* ctx, QScriptEngine* eng);
	static QScriptValue dblToInt(QScriptContext* ctx, QScriptEngine* eng);
	static QScriptValue setMKOShow(QScriptContext* ctx, QScriptEngine* eng);
	static QScriptValue ibepState(QScriptContext* ctx, QScriptEngine* eng);
	static QScriptValue ibepInf(QScriptContext* ctx, QScriptEngine* eng);
	static QScriptValue connectToIbep(QScriptContext* ctx, QScriptEngine* eng);
	static QScriptValue disconnectFromIbep(QScriptContext* ctx, QScriptEngine* eng);
	static QScriptValue setIbepU(QScriptContext* ctx, QScriptEngine* eng);
	static QScriptValue connectSwitchedBus(QScriptContext* ctx, QScriptEngine* eng);
	static QScriptValue disconnectSwitchedBus(QScriptContext* ctx, QScriptEngine* eng);
	static QScriptValue connectNotSwitchedBus(QScriptContext* ctx, QScriptEngine* eng);
	static QScriptValue disconnectNotSwitchedBus(QScriptContext* ctx, QScriptEngine* eng);
	static QScriptValue setNPKPower(QScriptContext* ctx, QScriptEngine* eng);
	static QScriptValue sendIUKP(QScriptContext* ctx, QScriptEngine* eng);
	static QScriptValue getI(QScriptContext* ctx, QScriptEngine* eng);
	static QScriptValue getIUKP(QScriptContext* ctx, QScriptEngine* eng);
	static QScriptValue getP(QScriptContext* ctx, QScriptEngine* eng);
	static QScriptValue getU(QScriptContext* ctx, QScriptEngine* eng);
	static QScriptValue getRmin(QScriptContext* ctx, QScriptEngine* eng);
	static QScriptValue getRplus(QScriptContext* ctx, QScriptEngine* eng);
	static QScriptValue setMkoProxyState(QScriptContext* ctx, QScriptEngine* eng);
	static QScriptValue clientWait(QScriptContext* ctx, QScriptEngine* eng);
private:
	static QScriptValue execFunctionInternal(QScriptContext* ctx, QScriptEngine*eng);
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
	*	\brief Конструктор класса AutoExecThread
	*	\param parent - родительский объект
	*/
	AutoExecThread(QObject* parent = 0);
	~AutoExecThread();
	/**	
	*	Список действий при альтернативном выборе:
	*	RESUME - продолжить исполнение
	*	RESTART - перевыполнить последнюю директиву
	*	MOVE_TO_DM - перейти в режим "Диалог"
	*	STOP - остановить исполнение
	*/
	enum Alternatives {RESUME = 0, RESTART, MOVE_TO_DM, STOP};
	/**
	*	Переменные исполнения
	*	SERVER_ERROR - флаг об ошибке при выполнении последней директивы
	*	LAST_COMMAND - последняя директива, прошедшая исполнение
	*	ALTERNATIVE - флаг выполнения действий из оператора альтернативного выбора
	*	REMOTE_ENGINE - флаг запуска исполнения из другого потока(при отладке из графического потока)
	*	RETURN_PARAMS - параметры директивы после её исполнения(ради возвращаемых параметров)
	*	LAST_IND_NAME - имя запрашиваемого индикатора(счетчика наработки)
	*/
	enum exec_params {SERVER_ERROR = 0, LAST_COMMAND, ALTERNATIVE, REMOTE_ENGINE, RETURN_PARAMS, LAST_IND_NAME};
	/**
	*	Режимы работы:
	*	NORMAL - обычный режим исполнения директив
	*	QUERY_MODULES_STATUS - запрос состояний устройств
	*	UPDATE_MODULES_LIST - обновление списка доступных устройств
	*	TEST_MODULES - тестирование устройств
	*	SET_DEP_MODULES - передача выбранных зависимостей устройств на сервера
	*	CONNECT_SERVER - подключение к северам
	*	EVENT_LOOP - ожидание событий
	*	TIME_MARK - запрос временной метки с серверов
	*	PROPERTY - запрос свойств серверов
	*/
	enum exe_mode {NORMAL = 0, QUERY_MODULES_STATUS, UPDATE_MODULES_LIST, TEST_MODULES, SET_DEP_MODULES, CONNECT_SERVER, EVENT_LOOP, TIME_MARK, PROPERTY, RECONFIG_MODULES};
	/**
	 *	\brief Установка режима работы потока
	 *	\param md - режим работы
	 */
	void addMode(exe_mode md);
	int getCurrentMode();
	/**
	 *	\brief Запустить поток
	 */
	void run();
	/**
	 *	\brief Остановить поток
	 */
	void stopThread();
	/**
	*	\brief Выставление флага возвращения из диалогового режима
	*/
	void toAM();
	/**
	*	\brief Задание настроек
	*	Задание интервала опроса (в мсек) подтверждения окончания ввода данных оператором
	*	\param options - настройки программы
	*/
	void setOptions(const ClientOptions* options)
	{
		op = options;
	}
	/**
	*	\brief Возвращает указатель на исполнитель директив и файлов ИОК
	*	\return Указатель на исполнитель директив и файлов ИОК
	*/
	Evaluator* getEvaluator();
	/**
	*	\brief Установка параметра потока исполнения
	*	\param param - имя параметра
	*	\param val - значение
	*/
	void setParam(exec_params param, QVariant val);
	/**
	*	\brief Запрос значения параметра потока исполнения
	*	\param param - имя параметра
	*	\return Значение параметра
	*/
	QVariant getParam(exec_params param);
	void savePreviousExecMode();
public slots:
	/**
	*	\brief Продолжить выполнение процесса управления
	*/
	void resume();
		/**
	*	\brief Прекратить выполнение текущего процесса управления с возвратом в меню, из которого был вызван процесс
	*/
	void stopEvaluateAlt();
	/**
	*	\brief Повторение выполнения оператора СПО, выставившего признак ошибки
	*/
	void restartLC();
	/**
	*	\brief Выйти в ДИАЛОГ для ручного контроля с последующим возвратом в процесс управления
	*/
	void toDM();
signals:
	void stopDialogExec();
	/**
	*	\brief Сигнал о начале исполнения процесса
	*	\param process_name - имя процесса
	*/
	void processExecuting(QString process_name);
	/**
	*	\brief Сигнал о возврате в родительский процесс
	*/
	void returnToPrevious();
private:
	int cur_mode;
	QList<exe_mode> exec_queue;
	///Имя последнего запрашиваемого своства сервера
	QString last_ind_name;
	///Список параметров директивы после её выполнения(ради возвращаемых параметров)
	QVariantList ret_vals;
	///Флаг удаленного запуска исполнения(при отладке из графического потока)
	bool remote_engine;
	///Текущее выбранное действие при альтернативном выборе
	Alternatives cur_alt;
	///Флаг перехвата последней директивы в которой, предполагается что произошла ошибка
	bool server_error;
	///Последняя исполненная директива
	QVariantMap last_com;
	///Исполнитель директив и файлов ИОК
	Evaluator* atev;
	///Настройки программы
	const ClientOptions* op;
	///Синхронизация загрузки и выгрузки директив
	QMutex mutex;
	///Предыдущий режим исполнения
	ExecParams::threadMode mode_before_dialog;
	 ///Флаг продолжения работы потока(true - продолжить работу, false - завершить поток)
	bool execute;
};

#endif