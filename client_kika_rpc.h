#ifndef CLIENT_KIKA_RPC_H
#define CLIENT_KIKA_RPC_H
#include "socket_rpc.h"


class RPC_client_kika_SLOT_Object : public RPC_SLOT_Object
{
	Q_OBJECT
public:
	RPC_client_kika_SLOT_Object(QString _addr, int _port) : RPC_SLOT_Object(_addr, _port) {this->QObject::setObjectName("client_kika_slot_obj");}
	virtual void connect_to_server();
	////////////////////////////////////
public slots:
	int test(int a);
	int operabilityTest(int& state);
	int sendKPI(const QVariantList data, int way);
	int subscriberCreate(int addr, int mko);
	int subscriberDelete(int addr, int mko);
	int subscriberExists(int addr, int mko);
	int simulatedAbonentSetData(int mko, int addr, int saddr, int time, const QVariantList data);
	bool turnOnImca();
	bool turnOffImca();
	int currentBoardTime(int& stepId, QDateTime& time);
	int boardTimeState();
	int readSubscriberData(int mko, int addr, int saddr, int wordnum, int& rw, QVariantList& data);
	int requestSimulatedSubscribersState(QVariantList& data_a, QVariantList& data_m, QVariantList& data_s);
	int scriptsInfo(QVariantList& n, QVariantList& s);
	int runScript(QString filename);
	int stopScript();
	int startSimulatedSubscriber(int addr);
	int stopSimulatedSubscriber(int addr);
	int copyReport(const QString filename, QDateTime time_start, QDateTime time_stop, QVariantList include_filt, QVariantList exclude_filt, int isJournal);
	int getArray(int time, int way, int aid, QVariantList& array);
	void script_finished();
	void onBoardTimeStep_slot(int stepId, QDateTime time);
	void onBoardTimeState_slot(int state);
	void AbImitatorsListUpdate(QVariantList ab_list);
	void mkoExchange_slot(QVariantList _data);
	int setAttenuationLimit(int direction, double top, double bottom);
	int setAttenuationSuppression(int direction, int supression);
	int switchAntenna(int direction, QString port);
	int requestAttenuationPower(double& bkupiPower, double& riusPower);
	int getScript(QString filename);
	int rcvMsg(int msgID);
	////////////////////////////////////
};

class RPC_client_kika_SLOT_Thread : public RPC_SLOT_Thread
{
	Q_OBJECT
public:
	RPC_client_kika_SLOT_Thread() : RPC_SLOT_Thread() {this->QObject::setObjectName("client_kika_slot_thr");}
	void run();
	SLOT_OBJ_PTR get_obj() {return std::static_pointer_cast<RPC_SLOT_Object, RPC_client_kika_SLOT_Object>(rpc_obj);}
	std::shared_ptr<RPC_client_kika_SLOT_Object> get_client_kika_obj() {return rpc_obj;}
private:
	std::shared_ptr<RPC_client_kika_SLOT_Object> rpc_obj;

};

class RPC_client_kika_SIGNAL_Object : public RPC_SIGNAL_Object
{
	Q_OBJECT
public:
	RPC_client_kika_SIGNAL_Object(QString _addr, int _port) : RPC_SIGNAL_Object(_addr, _port)
	{
		this->QObject::setObjectName("client_kika_signal_obj");
		connect(this, SIGNAL(connect_signal(QString, bool)), this, SLOT(send_connect(QString, bool)), Qt::BlockingQueuedConnection); 
	}
	virtual void connect_to_server();
public slots:
	void read_data();
	void send_connect(QString signal_name, bool _connect);
protected:
	void connectNotify(const QMetaMethod & signal);
	void disconnectNotify(const QMetaMethod & signal);
signals:
	void connect_signal(QString signal_name, bool _connect);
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
};

class RPC_client_kika_SIGNAL_Thread : public RPC_SIGNAL_Thread
{
	Q_OBJECT
public:
	RPC_client_kika_SIGNAL_Thread() : RPC_SIGNAL_Thread() {this->QObject::setObjectName("client_kika_signal_thr");}
	void run();
	SIGNAL_OBJ_PTR get_obj() {return std::static_pointer_cast<RPC_SIGNAL_Object, RPC_client_kika_SIGNAL_Object>(rpc_obj);}
private:
	std::shared_ptr<RPC_client_kika_SIGNAL_Object> rpc_obj;
};

#endif
