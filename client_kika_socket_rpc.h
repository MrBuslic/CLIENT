#ifndef CLIENT_KIKA_SOCKET_RPC_H
#define CLIENT_KIKA_SOCKET_RPC_H

#include <QObject>
#include <QString>
#include <QTcpServer>
#include <QTcpSocket>
#include "AppServer.h"

#include <QWidget>
#include <QTextEdit>
#include <QWaitCondition>

#include "rpc_loger.h"
#include "socket_rpc.h"
class client_kika_Socket_RPC_SIGNAL_Object : public QObject
{
	Q_OBJECT
public:
	client_kika_Socket_RPC_SIGNAL_Object();
	~client_kika_Socket_RPC_SIGNAL_Object()
	{
	}
	void set_app(ClientKika* _app);

	void set_socket(QTcpSocket* _rpc_socket);
signals:
	void send_signal(QByteArray* _arr);
public slots:
	void onBoardTimeStep(int stepId, QDateTime time);
	void onBoardTimeState(bool state);
	void mkoExchange(QVariantList data);
	void simulatedSubscribersState(QVariantList a, QVariantList m, QVariantList s);
	void currentScript(QString name);
	void showInputDialog(QString context, QString& res);
	void showDialog(QString context, QVariantList buttonList, int defaultValue, int timeout, int& res);
	void code732(int code);
	void scripts(QVariantList names, QVariantList states);
	void sendCtrl(QString ctrl, int msgID, int bvsMode, int uvParam);

	void send_signal_slot(QByteArray* _arr);
	void read_data();
	void sock_error(QAbstractSocket::SocketError _err);
private:
	void send_signal_func(QByteArray* _arr);
	QTcpSocket* rpc_socket;
	QMutex signal_mutex;
	ClientKika* app;
	static int obj_num;
	static int call_number;
	QMap<QString, std::shared_ptr<SignalData> > data_map;
};


class client_kika_Socket_RPC_SIGNAL_Server : public QObject
{
	Q_OBJECT
public:
	client_kika_Socket_RPC_SIGNAL_Server(QString _conn_ip, int _conn_port);
	void set_app(ClientKika* _app)
	{
		app = _app;
	}
public slots:
	void tcp_slot();
private:
	QTcpServer* rpc_server;
	ClientKika* app;
	QList<std::shared_ptr<client_kika_Socket_RPC_SIGNAL_Object> > rpc_objects;
};

class client_kika_Socket_RPC_SIGNAL_Thread : public QThread
{
	Q_OBJECT
public:
	client_kika_Socket_RPC_SIGNAL_Thread();
	void set_app(ClientKika* _app)
	{
		app = _app;
	}
	void set_params(QString _conn_ip, int _conn_port)
	{
		conn_ip = _conn_ip;
		conn_port = _conn_port;
	}
	void run();
private:
	client_kika_Socket_RPC_SIGNAL_Server* rpc_srv;
	ClientKika* app;
	QString conn_ip;
	int conn_port;
};

class client_kika_Socket_RPC_SLOT_Object : public QObject
{
	Q_OBJECT
public:
	client_kika_Socket_RPC_SLOT_Object(ClientKika* _app, int socketDescriptor);
	~client_kika_Socket_RPC_SLOT_Object()
	{
	}
	typedef QVariant (client_kika_Socket_RPC_SLOT_Object::*OPERATOR_EXECUTOR)(QVariantList&);
	typedef QMap<QString, OPERATOR_EXECUTOR> OPERATORS_MAP;
public:
	QVariant QuerySlots(QVariantList& _values);
	QVariant test(QVariantList& _values);
	QVariant operabilityTest(QVariantList& _values);
	QVariant sendKPI(QVariantList& _values);
	QVariant subscriberCreate(QVariantList& _values);
	QVariant subscriberDelete(QVariantList& _values);
	QVariant subscriberExists(QVariantList& _values);
	QVariant simulatedAbonentSetData(QVariantList& _values);
	QVariant turnOnImca(QVariantList& _values);
	QVariant turnOffImca(QVariantList& _values);
	QVariant currentBoardTime(QVariantList& _values);
	QVariant boardTimeState(QVariantList& _values);
	QVariant readSubscriberData(QVariantList& _values);
	QVariant requestSimulatedSubscribersState(QVariantList& _values);
	QVariant scriptsInfo(QVariantList& _values);
	QVariant runScript(QVariantList& _values);
	QVariant stopScript(QVariantList& _values);
	QVariant startSimulatedSubscriber(QVariantList& _values);
	QVariant stopSimulatedSubscriber(QVariantList& _values);
	QVariant copyReport(QVariantList& _values);
	QVariant getArray(QVariantList& _values);
	QVariant script_finished(QVariantList& _values);
	QVariant onBoardTimeStep_slot(QVariantList& _values);
	QVariant onBoardTimeState_slot(QVariantList& _values);
	QVariant AbImitatorsListUpdate(QVariantList& _values);
	QVariant mkoExchange_slot(QVariantList& _values);
	QVariant setAttenuationLimit(QVariantList& _values);
	QVariant setAttenuationSuppression(QVariantList& _values);
	QVariant switchAntenna(QVariantList& _values);
	QVariant requestAttenuationPower(QVariantList& _values);
	QVariant getScript(QVariantList& _values);
	QVariant rcvMsg(QVariantList& _values);
public slots:
	void read_data();
	void sock_error(QAbstractSocket::SocketError _err);
private:
	OPERATORS_MAP operators_map;
	QTcpSocket* rpc_socket;
	ClientKika* app;
	bool with_return;
	static int obj_num;
};

class client_kika_Socket_RPC_SLOT_Thread : public QThread
{
	Q_OBJECT
public:
	client_kika_Socket_RPC_SLOT_Thread(ClientKika* _app, int _socketDescriptor);
	void run();
	std::shared_ptr<client_kika_Socket_RPC_SLOT_Object> get_obj(){ return rpc_obj; }
private:
	std::shared_ptr<client_kika_Socket_RPC_SLOT_Object> rpc_obj;
	ClientKika* app;
	int socketDescriptor;
	static int obj_num;
};

class client_kika_Socket_RPC_SLOT_Server : public QTcpServer
{
	Q_OBJECT
public:
	client_kika_Socket_RPC_SLOT_Server(QString _conn_ip, int _conn_port, ClientKika* _app);
protected:
	void incomingConnection(qintptr socketDescriptor) Q_DECL_OVERRIDE;
private:
	ClientKika* app;
	QList<std::shared_ptr<client_kika_Socket_RPC_SLOT_Thread> > rpc_objects;
};

class client_kika_Socket_RPC_SLOT_Server_Thread : public QThread
{
	Q_OBJECT
public:
	client_kika_Socket_RPC_SLOT_Server_Thread();
	void set_app(ClientKika* _app)
	{
		app = _app;
	}
	void set_params(QString _conn_ip, int _conn_port)
	{
		conn_ip = _conn_ip;
		conn_port = _conn_port;
	}
	void run();
private:
	client_kika_Socket_RPC_SLOT_Server* rpc_srv;
	ClientKika* app;
	QString conn_ip;
	int conn_port;

};
#endif
