#ifndef SRVCONTROLLER_H
#define SRVCONTROLLER_H
#include <QtCore>
#include <QTime>
#include "../AppServer.h"
#include "../common_functions/instruments.h"
#include "../client_options.h"

class slotObject;
class SrvData
{
public:
	SrvData(){}
	SrvData(QString _addr, QAxObject* _obj):
		addr(_addr), obj(_obj)
	{
}
	bool containsDirective(QString dir, bool is_property)
	{
		found = !obj->isNull() && doc.contains(is_property ? QString("object->property(\"%1\")").arg(dir) : dir);
		return found;
	}
	bool isFound()
	{
		return found;
	}
	QString generateDocs()
	{
		doc = obj ? obj->generateDocumentation() : "";
		return doc;
	}
	std::shared_ptr<QAxObject> getObj()
	{
		return obj;
	}
	QString getAddr()
	{
		return addr;
	}
	void setObj(std::shared_ptr<QAxObject> _obj)
	{
		obj.reset();
		obj = _obj;
	}
private:
	std::shared_ptr<QAxObject> obj;
	bool found;
	QString doc;
	QString addr;
};


class ServerController : public QObject
{
	Q_OBJECT
public:
	ServerController(const ClientOptions* options, QObject* parent = 0);
	~ServerController();
	/**
	 *	\brief Выдает указатель на север на котором присутствует функция(свойство)
	 *	Если найдена на двух северах(или не найдена вообще) то вернет NULL т.к. это запрещено.
	 *	\param header - заголовок функции/свойства
	 *	\param name - имя функции/свойства
	 *	\param is_property - флаг запроса свойства
	 *	\return Результат успешности нахождения функции/своства на серверах
	 */
	QAxObject* getServerContainsDirective(QString header, QString name, bool is_property = false);
	enum RET_CODE {CON_FAIL = 0,  CON_SUCCESS, CONTINUE = 2};
	///Список серверов : SRV1 - первый сервер; SRV2 - второй сервер
	enum Servers {SRV1 = 0, SRV2, SRV3};
	/**
	 *	\brief Выдает метку времени сервера
	 *	\return Метку времени сервера
	 */
	QString getTimeMark(bool& continue_work);
	/**
	 *	\brief Подключение к серверу
	 *	\param srv_num - номер сервера
	 */
	bool connect_srv(Servers srv_num);
	/**
	 *	\brief Подключение к монитору
	 */
	int connect_mon();
	/**
	 *	\brief Присоединение обработчиков сигналов сервера
	 */
	void signals_srv(QAxObject* srvObj);
	/**
	 *	\brief Сброс объекта сервера(до момента подключения к нему)
	 *	\param srv_num - номер сервера
	 *	\return Указатель на новый объект сервера
	 */
	QAxObject* reset_srv(Servers srv_num);
	/**
	 *	\brief Подключение к северам
	 *	\return Успешность подключения
	 */
	bool connect_to_servers();
	/**
	 *	\brief Тестирование устройств
	 */
	void test_modules();
	/**
	 *	\brief Передача выбранных зависимостей устройств на сервер
	 */
	void set_dep_modules();
	void reconfig_modules();
	/**
	 *	\brief Запрос состояний устройств
	 */
	void query_modules_status();
	/**
	 *	\brief Обновление списка доступных устройств
	 */
	void update_modules_list();	
	/**
	 *	\brief Отключение от северов
	 */
	void disconnect_servers();
	void connectIbep();
	void disconnectIbep();
private:
	QMap<Servers, SrvData*> srv_data_map;
	bool monitor_connection_lost;
	bool IsSrvAlive(Servers srv_num, QAxObject* srv, QString con_str, bool& is_new);
	/**
	 *	\brief Создание общего списка устройств двух серверов
	 *	\param first_list - список устройств первого сервера
	 *	\param second_list - список устройств второго сервера
	 */
	void mergeModulesList(QVariantList& first_list, QVariantList second_list);
	///Флаг необходимости разблокирования графического потока
	bool unblock_gui;
	///Обработчик сигналов от сервера, требующих передачи данных по ссылке
	std::shared_ptr<slotObject> slot_obj;
	///Выборанное пользователем дальнейшее действие при отсутствии подключения к серверу
	int ask_code;
	///Настройки программы
	const ClientOptions* op;
	///Время на сервере
	QString srv_time;
	///Указатель на монитор
	std::shared_ptr<commonLib::MonAppl> mon;
	///Указатель на сервер
	/*std::shared_ptr<comapp1Lib::MApplication> srv;
	///Указатель на сервер 2
	std::shared_ptr<comapp2Lib::MApplication> srv2;
	///Указатель на сервер 3
	std::shared_ptr<comapp3Lib::MApplication> srv3;*/
	///Документация на сервер
	/*QString srv_doc;
	///Документация на сервер 2
	QString srv2_doc;
	///Документация на сервер 3
	QString srv3_doc;*/
signals:
	void NPKError(int code, QString msg);
public slots:
	void stopWorking();
	void keepClientAlive(int& _code);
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
	void RemoteCallFromSrv3(QString name, QVariantList args);
};

#endif