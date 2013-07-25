#ifndef SRVCONTROLLER_H
#define SRVCONTROLLER_H
#include <QtCore>
#include <QTime>
#include <QtGui>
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
	void setObj(QAxObject* _obj)
	{
		obj.reset();
		obj = std::shared_ptr<QAxObject>(_obj);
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
	///Список серверов : SRV1 - первый сервер; SRV2 - второй сервер, SRV3 - МЕЦ сервер, SRV4 - БКОИ сервер
	enum Servers {SRV1 = 0, SRV2, SRV3, SRV4};
	///Список дополнительных серверов : MON - монитор; MBK07 - РМ МБК07
	enum AdditionalServers {MON = 10, MBK07};
	/**
	 *	\brief Выдает метку времени сервера
	 *	\return Метку времени сервера
	 */
	QString getTimeMark(bool& continue_work);
	/**
	 *	\brief Подключение к серверу
	 *	\param srv_num - номер сервера
	 *	\param with_check - флаг необходимости проверки подключения
	 */
	bool connect_srv(Servers srv_num, bool with_check = true);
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
private:
	void testSrvModules(Servers srv_num);
	QVariantList getSrvModules(Servers srv_num);
	void queryModulesStatusFromSrv(Servers srv_num);
	void reconfigModulesToSrv(Servers srv_num);
	void setDepModulesToSrv(Servers srv_num);
	void connectSrvToAnother(Servers srv_num, QAxObject* srv);
	void addMainServers();
	void addAdditionalServers();
	QMap<QString, int> add_srv_map;
	QList<int> add_srvs;
	QAxObject* getNewSrvObj(int srv_num);
	QMap<Servers, SrvData*> srv_data_map;
	bool monitor_connection_lost;
	void addSrv(int srv);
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
	/**
	 *	\brief Вызов функции(оператора) сервера
	 *	\param name - имя функции(оператора)
	 *	\param args - список аргументов
	 *	\param res - результат выполнения
	 *	\param srv_num - номер сервера
	 */
	void RemoteCallsrv(QString name, QVariantList args, int& res, Servers srv_num);
signals:
	void NPKError(int code, QString msg);
public slots:
	void keepClientAlive(int& _code);
	/**
	 *	\brief Вызов функции(оператора) первого сервера
	 *	\param name - имя функции(оператора)
	 *	\param args - список аргументов
	 *	\param res - результат выполнения
	 */
	void RemoteCallsrv1(QString name, QVariantList args, int& res);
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