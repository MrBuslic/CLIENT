#ifndef SRVCONTROLLER_H
#define SRVCONTROLLER_H
#include <QtCore>
#include <QTime>
#include <QtGui>
#include "../AppServer.h"
#include "../common_functions/instruments.h"
#include "../client_options.h"
#include <QTcpSocket>
#include <QWaitCondition>
#include "../../ServerSide/Server/Srv1/comapp1_rpc.h"
#include "../../ServerSide/Server/Srv2/comapp2_rpc.h"
#include "../../ServerSide/Server/ASN/asn_server_rpc.h"
#include "../../ServerSide/Server/KPRDM/kprdm_server_rpc.h"
#include "../../ServerSide/Server/FrameSrv/comappFrame_rpc.h"
#include "../../ServerSide/Server/KPA_MCH1/kpa_mch1_rpc.h"
#include "../../ServerSide/Server/KPA_MCH2/kpa_mch2_rpc.h"
#include "../../ServerSide/Server/TEST1003srv/test1003srv_rpc.h"
#include "../../ServerSide/Server/PK_SEP/pk_sep_rpc.h"
#include "../../ServerSide/Server/mbk04/mbk04_rpc.h"
#include "../../ServerSide/Server/mbk02/mbk02_rpc.h"
#include "../../ServerSide/Server/KsoiBkoi1/bkoi1_rpc.h"
#include "../../ServerSide/Server/KsoiBkoi2/bkoi2_rpc.h"
#include "../../ServerSide/Server/KsoiBkoi3/bkoi3_rpc.h"


class slotObject;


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
	RPC_SLOT_Object* getServerContainsDirective(const QString& header, const QString& name, int& srv_num, bool is_property = false);
	enum RET_CODE {CON_FAIL = 0,  CON_SUCCESS, CONTINUE = 2};
	///Список серверов : SRV1 - первый сервер; SRV2 - второй сервер, SRV3 - Кадровый сервер, SRV5 - КПА-МЧ2
        ///SRV6 - сервер РМ МБК04, SRV7 - КСО БКОИ1, SRV8 - КСО БКОИ2, SRV9 - КСО БКОИ3, SRV10 - КПАМЧ1, SRV11 - 1003, SRV12 - PK_SEP, SRV13 - MBK02, SRV14 - ASN
        enum Servers {SRV1 = 0, SRV2, SRV3, SRV4, SRV5, SRV6, SRV7, SRV8, SRV9, SRV10, SRV11, SRV12, SRV13, SRV14, SRV15};
	///Список дополнительных серверов : MON - монитор; MBK07 - РМ МБК07
	enum AdditionalServers {MON = 20, MBK07};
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
	void signals_srv(RPC_SIGNAL_Object* srvObj);
	/**
	 *	\brief Сброс объекта сервера(до момента подключения к нему)
	 *	\param srv_num - номер сервера
	 *	\return Указатель на новый объект сервера
	 */
	RPC_SLOT_Object* reset_srv(Servers srv_num);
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
	RPC_SLOT_Object* getSrvByNum(Servers srv_num);
	RPC_SIGNAL_Object* getSrvByNumSignal(Servers srv_num);
	void disconnectNPK();
	void connectNPK();
	bool serversHas(const QString& directive);
private:
	void testSrvModules(Servers srv_num);
	QVariantList getSrvModules(Servers srv_num);
	void queryModulesStatusFromSrv(Servers srv_num);
	void reconfigModulesToSrv(Servers srv_num);
	void setDepModulesToSrv(Servers srv_num);
	void connectSrvToAnother(Servers srv_num);
	void addMainServers();
	void addAdditionalServers();
	QMap<QString, int> add_srv_map;
	QList<int> add_srvs;
	//QAxObject* getNewSrvObj(int srv_num);
	QMap<Servers, SrvData*> srv_data_map;
	//bool monitor_connection_lost;
	void addSrv(int srv);
	bool IsSrvAlive(Servers srv_num, RPC_SLOT_Object* srv, bool& is_new);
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
	bool receive_npk;
	int monitor_connect_res;
signals:
	void NPKError(int code, QString msg);
public slots:
	/**
	 *	\brief Вызов функции(оператора) сервера
	 *	\param name - имя функции(оператора)
	 *	\param args - список аргументов
	 *	\param res - результат выполнения
	 *	\param srv_num - номер сервера
	 */
	void RemoteCallsrv(QString name, QVariantList& args, int& res);
	void reconnectToMonitor();
	void thr_err_slot(QAbstractSocket::SocketError _err);
};

#endif
