#ifndef AUTOTHREAD_H
#define AUTOTHREAD_H
#include <QtCore>
#include <QScriptEngine>
#include <QScriptEngineDebugger>
#include "../logs/logs_model.h"
#include "../xmlreader/myxmlreader.h"
#include "../client_options.h"
#include "exec_params.h"
#include <Windows.h>
///Список сокращений
///МИИП - мехнизм исполнения интерпретируемой программы
///ГПИД - главный поток исполнения директив
///ИКФ - исполняющийся командный файл
///МКПА - многоцелевая контрольно-проверочная аппаратуры 

///Тип таблица связи имен функций их сигнатурой - QScriptValue f(QScriptContext *, QScriptEngine *)
typedef QMap<QString, QScriptEngine::FunctionSignature> str_fs_map;
///Тип таблица связи имен функций с их заголовком
typedef QMap<QString, QString> str_map;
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
	QScriptEngine* getEngine();
	/**
	 *	\brief Подключение МИИП
 	 *	\param _engine - МИИП
	 */
	void setEngine(QScriptEngine* _engine);
	/**
	 *	\brief Подключение всех индикаторов к ИМИП и переопределение функций
 	 *	\param _engine - МИИП
	 */
	void connectVarsToEngine(QScriptEngine* _engine);
	/**
	 *	\brief Временное хранение последней директивы посланной на исполнение
 	 *	\param name - имя директивы
 	 *	\param head - заголовок директивы
	 *	\param values - значения параметров
	 *	\param show_values - отображаемые значения параметров
	 */
	void setAutoModeLC(QString name, QString head, QVariantList values, QStringList show_values);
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
	*	При отсутствии переменной с таким именем возвращает 0.
	*	\param name - имя переменной
	*	\return Значение переменной
	*/
	QVariant getVarValue(const QString& name);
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
	*	\brief Функция присвоения значения переменной
	*	\param ctx - контекст
	*	\param eng - МИИП
	*	\return Результат выполнения в командный файл
	*/
	static QScriptValue writeProperty(QScriptContext* ctx, QScriptEngine* eng);
	/**
	*	\brief Оператор вывода в протокол испытаний
	*	\param ctx - контекст
	*	\param eng - МИИП
	*	\return Результат выполнения в командный файл
	*/
	static QScriptValue textToFile(QScriptContext* ctx, QScriptEngine* eng);
	/**
	*	\brief Функция ожидания
	*	\param ctx - контекст
	*	\param eng - МИИП
	*	\return Результат выполнения в командный файл
	*/
	static QScriptValue waitTime(QScriptContext* ctx, QScriptEngine* eng);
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
	*	\brief Исполнение командного файла МИИПом
	*	\param fileName - имя файла
	*	\param _engine - МИИП
	*	\param reset_nesting_level - флаг сброса текущего уровня вложенности
	*/
	void evaluateFile(QString fileName, QScriptEngine* _engine, bool reset_nesting_level = false);
	/**
	*	\brief Обработка ошибок, возникших при выполнении ИОКов
	*	\param eng - МИИП
	*/
	void protocolEngineErrors(QScriptEngine* eng);
	/**
	*	\brief Выставление флага завершение ввода пользователем данным
	*/
	void userDialogClosed()
	{
		user_ready = true;
	}
	/**
	*	\brief Выставление флага возвращения из диалогового режима
	*/
	void toAM();
	/**
	*	\brief Возвращает текущей уровень вложенности исполнения ИОКов
	*	\return Текущей уровень вложенности исполнения ИОКов
	*/
	int getNestingLvl()
	{
		return nesting_lvl;
	}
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
	*	\brief Возвращает флаг прерывания оператора "ОЖИДАНИЕ"
	*	\return Флаг прерывания оператора "ОЖИДАНИЕ"
	*/
	bool getInterruptWaitTime()
	{
		return int_wait;
	}
	/**
	*	\brief Возвращает полный список точек останова отладчика
	*	\return Список точек останова отладчика
	*/
	QList<BPInfo> getBreakPoints()
	{
		return bp_list;
	}
	/**
	*	\brief Выставление флага повторного запуска последней директивы
	*	\param needRestart - флаг повторного запуска последней директивы
	*/
	void setRestartFlag(bool needRestart)
	{
		need_restart = needRestart;
	}
	/**	
	*	\brief Возвращает флаг повторного запуска последней директивы
	*	\return Флаг повторного запуска последней директивы
	*/
	bool getRestartFlag()
	{
		return need_restart;
	}
public slots:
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
	/**
	*	\brief Выставляет флаг прерывания оператора "ОЖИДАНИЕ"
	*	\param interrupt_wait - прерывание оператора "ОЖИДАНИЕ"
	*/
	void setInterruptWaitTime(bool interrupt_wait = true)
	{
		int_wait = interrupt_wait;
	}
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
	/**
	*	\brief Выставление флага игнорирования исключения
	*	Используется для пропуска исключений, специально генерируемых для корректного завершения работы МИИП
	*/
	void disableExceptionMsg()
	{
		exception_msg = false;
	}
	/**
	*	\brief Выставление флага перехвате последней директивы оператором выбора альтернативных решений продолжения исполнения
	*	\param srv_err - флаг перехвата последней директивы в которой предполагается что произошла ошибка
	*/
	void setServerError(bool srv_err)
	{
		server_error = srv_err;
	}
signals:
	/**
	*	\brief Сигнал о начале исполнения процесса
	*	\param process_name - имя процесса
	*/
	void processExecuting(QString process_name);
	/**
	*	\brief Сигнал о возврате в родительский процесс
	*/
	void returnToPrevious();
	/**
	*	\brief Сигнал о завершении исполнения командного файла из редактора
	*/
	void finishEditorExec();
	/**
	*	\brief Сигнал о завершении исполнения командного файла в автоматическом режиме
	*	\param stopped - флаг принудительного завершения исполнения
	*/
	void execFinishAM(bool stopped);
private:
	///Флаг перехвата последней директивы в которой, предполагается что произошла ошибка
	bool server_error;
	///Текущий режим исполнения
	ExecParams::threadMode mode_before_dialog;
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
	///Флаг повторного исполнения последней директивы
	bool need_restart;
	///Список точек останова отладчика
	QList<BPInfo> bp_list;
	/**
	*	\brief Ищет включения других файлов и исполняет их
	*	\param fileName - имя файла
	*	\param cur_dir - текущая директория
	*/
	void findIncludes(QString fileName, QString cur_dir);
	///Текущий список включенных файлов
	QStringList include_files;
	///Флаг прерывания оператора "ОЖИДАНИЕ"
	bool int_wait;
	//Интервал опроса (в мсек) подтверждения окончания ввода данных оператором
	int user_wait_time;
	///Настройки программы
	const ClientOptions* op;
	///Дополнительный флаг отсекающий(специально созданные) сообщения об ошибках
	bool exception_msg;
	/**
	*	\brief Ожидание пользователя
	*	\param hHandle - дескриптор события
	*	\param to_dialog_mode - флаг возвращения в диалоговый режим
	*/
	void waitUser(HANDLE hHandle, bool to_dialog_mode = false);
	///Флаг необходимости возврата из диалогового режима
	bool returnFromDialog;
	///Флаг завершения ввода данных оператором
	bool user_ready;
	///Уровень вложенности
	int nesting_lvl;
	///Набор именных временных интервалов
	QMap<QString, int> time_map;
	///Таблица связи имен команд с их заголовками
	str_map com_map; 
	///Главный МИИП. По умолчанию устанавливается внутрипотоковый МИИП. Может быть задан извне.
	QScriptEngine* engine;
	///Режим исполнения
	ExecParams::threadMode mode;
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
	///Последняя исполненная директива
	QVariantMap last_at_com;
	///Список привязки имен функции перехвата директив из ИКФ с их реализацией
	str_fs_map fs_map;
	///Настройки хранения переменных
	std::shared_ptr<QSettings> vars_settings;
	///Набор именных индикаторов
	QMap<QString, QStringList> indicators;
	/**
	*	\brief Подключение функции перехвата директив из ИКФ к МИИП
	*	\param eng - МИИП
	*	\param name - имя директивы
	*	\param header - заголовок директивы
	*	\param fs - сигнатура функции
	*	\param flags - флаги режима работы функции
	*/
	void connectFunctionToEngine(QScriptEngine* eng, QString name, QString header, QScriptEngine::FunctionSignature fs, const QScriptValue::PropertyFlags &flags);
	/**
	*	\brief Формирование и выдача сообщения о неверном количестве параметров оператора
	*	\param params_count - текущее количество параметров
	*	\param need_params - требуемое количество параметров
	*	\param name - имя директивы
	*/
	static void errorToProtocol(int params_count, int need_params, QString name)
	{
		LOGSMODEL::Instance().addProtocol(QString("Ошибка выполнения директивы %1: неверное количество входных параметров(%2 вместо %3)").arg(name).arg(params_count).arg(need_params));
	}
};

#endif