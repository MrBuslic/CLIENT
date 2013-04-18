#ifndef MAINTHREAD_H
#define MAINTHREAD_H
#include <QtCore>
#include <boost/shared_ptr.hpp>
#include "../AppServer.h"
#include "../common_functions/instruments.h"
#include "../client_options.h"
/**
*	Список сокращений:
*	МИИП - мехнизм исполнения интерпретируемой программы
*	ГПИД - главный поток исполнения директив
*	ИКФ - исполняющийся командный файл
*	МКПА - многоцелевая контрольно-проверочная аппаратуры 
*/
/**
*	Режимы работы ГПИД:
*	NORMAL - обычный режим исполнения директив
*	QUERY_MODULES_STATUS - запрос состояний устройств
*	UPDATE_MODULES_LIST - обновление списка доступных устройств
*	TEST_MODULES - тестирование устройств
*	SET_DEP_MODULES - передача выбранных зависимостей устройств на сервер
*	CONNECT_SERVER - подключение к северам
*	EVENT_LOOP - ожидание событий
*	TIME_MARK - запрос временной метки с сервера
*/
enum mth_exe_mode {NORMAL, QUERY_MODULES_STATUS, UPDATE_MODULES_LIST, TEST_MODULES, SET_DEP_MODULES, CONNECT_SERVER, EVENT_LOOP, TIME_MARK, PROPERTY};

class slotObject;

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
	///Список серверов
	enum Servers {SRV1 = 0, SRV2};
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
	 *	\param unblockGUI - флаг необходимости разблокирования графического потока
	 */
	void exe(bool unblockGUI = false, mth_exe_mode md = NORMAL);
	/**
	 *	\brief Завершение потока
	 *
	 */
	void stopThread();
	/**
	 *	\brief Перевод потока в режим ожидания событий
	 *
	 */
	void startEventLoop();
	/**
	 *	\brief Выдает метку времени сервера
	 *	\return Метку времени сервера
	 */
	QString getTimeMark();
	/**
	 *	\brief Задает настройки потока
	 *	\param options - настройки программы
	 */
	void setOptions(const ClientOptions* options)
	{
		op = options;
	}
	/**
	 *	\brief Подключение к серверу
	 *	\param srv_num - номер сервера
	 */
	bool connect_srv(Servers srv_num);
	/**
	 *	\brief Присоединение обработчиков сигналов сервера
	 *	\param srv_num - номер сервера
	 */
	void signals_srv(Servers srv_num);
	/**
	 *	\brief Сброс объекта сервера(до момента подключения к нему)
	 *	\param srv_num - номер сервера
	 */
	void reset_srv(Servers srv_num);
private:
	/**
	 *	\brief Создание общего списка устройств двух серверов
	 *	\param first_list - список устройств первого сервера
	 *	\param second_list - список устройств второго сервера
	 */
	void mergeModulesList(QVariantList& first_list, QVariantList second_list);
	///Флаг необходимости разблокирования графического потока
	bool unblock_gui;
	///Обработчик сигналов от сервера, требующих передачи данных по ссылке
	boost::shared_ptr<slotObject> slot_obj;
	///Выборанное пользователем дальнейшее действие при отсутствии подключения к серверу
	int ask_code;
	///Настройки программы
	const ClientOptions* op;
	///Время на сервере
	QString srv_time;
	///Указатель на сервер
	boost::shared_ptr<comapp1Lib::MApplication> srv;
	///Указатель на сервер 2
	boost::shared_ptr<comapp2Lib::MApplication> srv2;
	///Документация на сервер
	QString srv_doc;
	///Документация на сервер 2
	QString srv2_doc;
	 ///Флаг продолжения работы потока(true - продолжить работу, false - завершить поток)
	bool execute;
	///Синхронизация загрузки и выгрузки директив
	QMutex mutex;
	///Режим работы главного поток исполнения директив
	mth_exe_mode mode;
	///Флаг перехода в режим ожидания
	bool event_flag;
		/**
	 *	\brief Поиск функции/свойства на серверах
	 *	Возвращает true - если функция найдена на одном из серверов.
	 *	Если найдена на двух северах(или не найдена вообще) то вернет false т.к. это запрещено.
	 *	\param head - заголовок функции/свойства
	 *	\param msg_head - описание искомого параметра
	 *	\param cur_srv - номер сервера на котором была найдена функция/свойство.
	 *	\return Результат успешности нахождения функции/своства на серверах
	 */
	bool findDirectiveInServer(const QString& head, const QString& msg_head, Servers& cur_srv);
public slots:
	/**
	 *	\brief Вызов функции(оператора) первого сервера
	 *	\param name - имя функции(оператора)
	 *	\param args - список аргументов
	 *	\param res - результат выполнения
	 */
	void RemoteCallsrv(QString name, QVariantList args, int& res);
	/**
	 *	\brief Вызов функции(оператора) второго сервера
	 *	\param name - имя функции(оператора)
	 *	\param args - список аргументов
	 *	\param res - результат выполнения
	 */
	void RemoteCallsrv2(QString name, QVariantList args, int& res);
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
	///Флаг продолжения работы потока
	bool execute;
};
#endif