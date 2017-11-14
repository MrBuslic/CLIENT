#include "client_kika_rpc.h"

void RPC_client_kika_SLOT_Object::connect_to_server()
{
	SRPCSignalClass::Instance().toLog(QString("client_kika slot connecting %1 %2").arg(addr).arg(port));
	_sock = std::shared_ptr<QTcpSocket>(new QTcpSocket);
	_sock->connectToHost(addr,port);
	if (_sock->waitForConnected(3000))
	{
		connected = true;
		SRPCSignalClass::Instance().toLog("client_kika slot connected");
	}
	else
	{
		connected = false;
		SRPCSignalClass::Instance().toLog(QString("client_kika slot connection failed %1 %2").arg(_sock->error()).arg(_sock->errorString()));
	}
}

void RPC_client_kika_SIGNAL_Object::connect_to_server()
{
	SRPCSignalClass::Instance().toLog(QString("client_kika signal connecting %1 %2").arg(addr).arg(port));
	_sock = std::shared_ptr<QTcpSocket>(new QTcpSocket);
	_sock->connectToHost(addr,port);
	if (_sock->waitForConnected(3000))
	{
		connected = true;
		connect(_sock.get(), SIGNAL(readyRead()), this, SLOT(read_data()));
		SRPCSignalClass::Instance().toLog("client_kika signal connected");
	}
	else
	{
		connected = false;
		SRPCSignalClass::Instance().toLog(QString("client_kika signal connection failed %1 %2").arg(_sock->error()).arg(_sock->errorString()));
	}
}

void RPC_client_kika_SLOT_Thread::run()
{
	rpc_obj = std::shared_ptr<RPC_client_kika_SLOT_Object>(new RPC_client_kika_SLOT_Object(addr, port));
	rpc_obj->connect_to_server();
	exec();
}

void RPC_client_kika_SIGNAL_Thread::run()
{
	rpc_obj = std::shared_ptr<RPC_client_kika_SIGNAL_Object>(new RPC_client_kika_SIGNAL_Object(addr, port));
	rpc_obj->connect_to_server();
	exec();
}

void RPC_client_kika_SIGNAL_Object::send_connect(QString signal_name, bool _connect)
{
	QByteArray tmp_arr2;
	QDataStream tmp_stream2(&tmp_arr2, QIODevice::WriteOnly);
	if (_connect) tmp_stream2 << QString("connect"); else tmp_stream2 << QString("disconnect");
	tmp_stream2 << signal_name;
	QByteArray tmp_arr3;
	QDataStream tmp_stream3(&tmp_arr3, QIODevice::WriteOnly);
	tmp_stream3 << tmp_arr2.size();
	_sock->write(tmp_arr3 + tmp_arr2);
	_sock->waitForBytesWritten(3000);
}

void RPC_client_kika_SIGNAL_Object::connectNotify(const QMetaMethod & signal)
{
	if (signal == QMetaMethod::fromSignal(&RPC_client_kika_SIGNAL_Object::onBoardTimeStep)) {
		SRPCSignalClass::Instance().toLog("onBoardTimeStep connected");
		emit connect_signal("onBoardTimeStep(int, QDateTime)", true);
	}
	else
	if (signal == QMetaMethod::fromSignal(&RPC_client_kika_SIGNAL_Object::onBoardTimeState)) {
		SRPCSignalClass::Instance().toLog("onBoardTimeState connected");
		emit connect_signal("onBoardTimeState(bool)", true);
	}
	else
	if (signal == QMetaMethod::fromSignal(&RPC_client_kika_SIGNAL_Object::mkoExchange)) {
		SRPCSignalClass::Instance().toLog("mkoExchange connected");
		emit connect_signal("mkoExchange(QVariantList)", true);
	}
	else
	if (signal == QMetaMethod::fromSignal(&RPC_client_kika_SIGNAL_Object::simulatedSubscribersState)) {
		SRPCSignalClass::Instance().toLog("simulatedSubscribersState connected");
		emit connect_signal("simulatedSubscribersState(QVariantList, QVariantList, QVariantList)", true);
	}
	else
	if (signal == QMetaMethod::fromSignal(&RPC_client_kika_SIGNAL_Object::currentScript)) {
		SRPCSignalClass::Instance().toLog("currentScript connected");
		emit connect_signal("currentScript(QString)", true);
	}
	else
	if (signal == QMetaMethod::fromSignal(&RPC_client_kika_SIGNAL_Object::showInputDialog)) {
		SRPCSignalClass::Instance().toLog("showInputDialog connected");
		emit connect_signal("showInputDialog(QString, QString&)", true);
	}
	else
	if (signal == QMetaMethod::fromSignal(&RPC_client_kika_SIGNAL_Object::showDialog)) {
		SRPCSignalClass::Instance().toLog("showDialog connected");
		emit connect_signal("showDialog(QString, QVariantList, int, int, int&)", true);
	}
	else
	if (signal == QMetaMethod::fromSignal(&RPC_client_kika_SIGNAL_Object::code732)) {
		SRPCSignalClass::Instance().toLog("code732 connected");
		emit connect_signal("code732(int)", true);
	}
	else
	if (signal == QMetaMethod::fromSignal(&RPC_client_kika_SIGNAL_Object::scripts)) {
		SRPCSignalClass::Instance().toLog("scripts connected");
		emit connect_signal("scripts(QVariantList, QVariantList)", true);
	}
	else
	if (signal == QMetaMethod::fromSignal(&RPC_client_kika_SIGNAL_Object::sendCtrl)) {
		SRPCSignalClass::Instance().toLog("sendCtrl connected");
		emit connect_signal("sendCtrl(QString, int, int, int)", true);
	}
}

void RPC_client_kika_SIGNAL_Object::disconnectNotify(const QMetaMethod & signal)
{
	if (signal == QMetaMethod::fromSignal(&RPC_client_kika_SIGNAL_Object::onBoardTimeStep)) {
		SRPCSignalClass::Instance().toLog("onBoardTimeStep disconnected");
		//emit connect_signal("onBoardTimeStep(int, QDateTime)", false);
	}
	else
	if (signal == QMetaMethod::fromSignal(&RPC_client_kika_SIGNAL_Object::onBoardTimeState)) {
		SRPCSignalClass::Instance().toLog("onBoardTimeState disconnected");
		//emit connect_signal("onBoardTimeState(bool)", false);
	}
	else
	if (signal == QMetaMethod::fromSignal(&RPC_client_kika_SIGNAL_Object::mkoExchange)) {
		SRPCSignalClass::Instance().toLog("mkoExchange disconnected");
		//emit connect_signal("mkoExchange(QVariantList)", false);
	}
	else
	if (signal == QMetaMethod::fromSignal(&RPC_client_kika_SIGNAL_Object::simulatedSubscribersState)) {
		SRPCSignalClass::Instance().toLog("simulatedSubscribersState disconnected");
		//emit connect_signal("simulatedSubscribersState(QVariantList, QVariantList, QVariantList)", false);
	}
	else
	if (signal == QMetaMethod::fromSignal(&RPC_client_kika_SIGNAL_Object::currentScript)) {
		SRPCSignalClass::Instance().toLog("currentScript disconnected");
		//emit connect_signal("currentScript(QString)", false);
	}
	else
	if (signal == QMetaMethod::fromSignal(&RPC_client_kika_SIGNAL_Object::showInputDialog)) {
		SRPCSignalClass::Instance().toLog("showInputDialog disconnected");
		//emit connect_signal("showInputDialog(QString, QString&)", false);
	}
	else
	if (signal == QMetaMethod::fromSignal(&RPC_client_kika_SIGNAL_Object::showDialog)) {
		SRPCSignalClass::Instance().toLog("showDialog disconnected");
		//emit connect_signal("showDialog(QString, QVariantList, int, int, int&)", false);
	}
	else
	if (signal == QMetaMethod::fromSignal(&RPC_client_kika_SIGNAL_Object::code732)) {
		SRPCSignalClass::Instance().toLog("code732 disconnected");
		//emit connect_signal("code732(int)", false);
	}
	else
	if (signal == QMetaMethod::fromSignal(&RPC_client_kika_SIGNAL_Object::scripts)) {
		SRPCSignalClass::Instance().toLog("scripts disconnected");
		//emit connect_signal("scripts(QVariantList, QVariantList)", false);
	}
	else
	if (signal == QMetaMethod::fromSignal(&RPC_client_kika_SIGNAL_Object::sendCtrl)) {
		SRPCSignalClass::Instance().toLog("sendCtrl disconnected");
		//emit connect_signal("sendCtrl(QString, int, int, int)", false);
	}
}

void RPC_client_kika_SIGNAL_Object::read_data()
{
	int tmp_size;
	while (_sock->bytesAvailable())
	{
		int tmp_bytes = _sock->bytesAvailable();
		while (tmp_bytes < 4)
		{
			_sock->waitForReadyRead(100);
			tmp_bytes = _sock->bytesAvailable();
		}
		QByteArray tmp_size_arr = _sock->read(4);
		QDataStream tmp_size_stream(&tmp_size_arr, QIODevice::ReadOnly);
		tmp_size_stream >> tmp_size;
		while (1)
		{
			tmp_bytes = _sock->bytesAvailable();
			if (tmp_bytes >= tmp_size)
				break;
			_sock->waitForReadyRead(500);
		}
		SRPCSignalClass::Instance().toLog(QString("%1 signal new data %2 bytes").arg(objectName()).arg(tmp_size));
		QByteArray tmp_arr = _sock->read(tmp_size);
		QDataStream tmp_stream(&tmp_arr, QIODevice::ReadOnly);
		while(!tmp_stream.atEnd())
		{
			QString op_name;
			tmp_stream >> op_name;

			SRPCSignalClass::Instance().toLog("client_kika new signal " + op_name);

			if (op_name == "onBoardTimeStep(int, QDateTime)")
			{
				int stepId;
				tmp_stream >> stepId;
				QDateTime time;
				tmp_stream >> time;
				emit onBoardTimeStep(stepId, time);
				QByteArray tmp_arr2;
				QDataStream tmp_stream2(&tmp_arr2, QIODevice::WriteOnly);
				tmp_stream2 << op_name;
				QByteArray tmp_arr3;
				QDataStream tmp_stream3(&tmp_arr3, QIODevice::WriteOnly);
				tmp_stream3 << tmp_arr2.size();
				_sock->write(tmp_arr3 + tmp_arr2);
				_sock->waitForBytesWritten(3000);
				SRPCSignalClass::Instance().toLog("client_kika signal finished " + op_name);
			}
			if (op_name == "onBoardTimeState(bool)")
			{
				bool state;
				tmp_stream >> state;
				emit onBoardTimeState(state);
				QByteArray tmp_arr2;
				QDataStream tmp_stream2(&tmp_arr2, QIODevice::WriteOnly);
				tmp_stream2 << op_name;
				QByteArray tmp_arr3;
				QDataStream tmp_stream3(&tmp_arr3, QIODevice::WriteOnly);
				tmp_stream3 << tmp_arr2.size();
				_sock->write(tmp_arr3 + tmp_arr2);
				_sock->waitForBytesWritten(3000);
				SRPCSignalClass::Instance().toLog("client_kika signal finished " + op_name);
			}
			if (op_name == "mkoExchange(QVariantList)")
			{
				QVariantList data;
				tmp_stream >> data;
				emit mkoExchange(data);
				QByteArray tmp_arr2;
				QDataStream tmp_stream2(&tmp_arr2, QIODevice::WriteOnly);
				tmp_stream2 << op_name;
				QByteArray tmp_arr3;
				QDataStream tmp_stream3(&tmp_arr3, QIODevice::WriteOnly);
				tmp_stream3 << tmp_arr2.size();
				_sock->write(tmp_arr3 + tmp_arr2);
				_sock->waitForBytesWritten(3000);
				SRPCSignalClass::Instance().toLog("client_kika signal finished " + op_name);
			}
			if (op_name == "simulatedSubscribersState(QVariantList, QVariantList, QVariantList)")
			{
				QVariantList a;
				tmp_stream >> a;
				QVariantList m;
				tmp_stream >> m;
				QVariantList s;
				tmp_stream >> s;
				emit simulatedSubscribersState(a, m, s);
				QByteArray tmp_arr2;
				QDataStream tmp_stream2(&tmp_arr2, QIODevice::WriteOnly);
				tmp_stream2 << op_name;
				QByteArray tmp_arr3;
				QDataStream tmp_stream3(&tmp_arr3, QIODevice::WriteOnly);
				tmp_stream3 << tmp_arr2.size();
				_sock->write(tmp_arr3 + tmp_arr2);
				_sock->waitForBytesWritten(3000);
				SRPCSignalClass::Instance().toLog("client_kika signal finished " + op_name);
			}
			if (op_name == "currentScript(QString)")
			{
				QString name;
				tmp_stream >> name;
				emit currentScript(name);
				QByteArray tmp_arr2;
				QDataStream tmp_stream2(&tmp_arr2, QIODevice::WriteOnly);
				tmp_stream2 << op_name;
				QByteArray tmp_arr3;
				QDataStream tmp_stream3(&tmp_arr3, QIODevice::WriteOnly);
				tmp_stream3 << tmp_arr2.size();
				_sock->write(tmp_arr3 + tmp_arr2);
				_sock->waitForBytesWritten(3000);
				SRPCSignalClass::Instance().toLog("client_kika signal finished " + op_name);
			}
			if (op_name == "showInputDialog(QString, QString&)")
			{
				QString context;
				tmp_stream >> context;
				QString res;
				tmp_stream >> res;
				emit showInputDialog(context, res);
				QByteArray tmp_arr2;
				QDataStream tmp_stream2(&tmp_arr2, QIODevice::WriteOnly);
				tmp_stream2 << op_name;
				QVariantList return_list;
				return_list << QVariant(context);
				return_list << QVariant(res);
				tmp_stream2 << return_list;
				QByteArray tmp_arr3;
				QDataStream tmp_stream3(&tmp_arr3, QIODevice::WriteOnly);
				tmp_stream3 << tmp_arr2.size();
				_sock->write(tmp_arr3 + tmp_arr2);
				_sock->waitForBytesWritten(3000);
				SRPCSignalClass::Instance().toLog("client_kika signal finished " + op_name);
			}
			if (op_name == "showDialog(QString, QVariantList, int, int, int&)")
			{
				QString context;
				tmp_stream >> context;
				QVariantList buttonList;
				tmp_stream >> buttonList;
				int defaultValue;
				tmp_stream >> defaultValue;
				int timeout;
				tmp_stream >> timeout;
				int res;
				tmp_stream >> res;
				emit showDialog(context, buttonList, defaultValue, timeout, res);
				QByteArray tmp_arr2;
				QDataStream tmp_stream2(&tmp_arr2, QIODevice::WriteOnly);
				tmp_stream2 << op_name;
				QVariantList return_list;
				return_list << QVariant(context);
				return_list << QVariant(buttonList);
				return_list << QVariant(defaultValue);
				return_list << QVariant(timeout);
				return_list << QVariant(res);
				tmp_stream2 << return_list;
				QByteArray tmp_arr3;
				QDataStream tmp_stream3(&tmp_arr3, QIODevice::WriteOnly);
				tmp_stream3 << tmp_arr2.size();
				_sock->write(tmp_arr3 + tmp_arr2);
				_sock->waitForBytesWritten(3000);
				SRPCSignalClass::Instance().toLog("client_kika signal finished " + op_name);
			}
			if (op_name == "code732(int)")
			{
				int code;
				tmp_stream >> code;
				emit code732(code);
				QByteArray tmp_arr2;
				QDataStream tmp_stream2(&tmp_arr2, QIODevice::WriteOnly);
				tmp_stream2 << op_name;
				QByteArray tmp_arr3;
				QDataStream tmp_stream3(&tmp_arr3, QIODevice::WriteOnly);
				tmp_stream3 << tmp_arr2.size();
				_sock->write(tmp_arr3 + tmp_arr2);
				_sock->waitForBytesWritten(3000);
				SRPCSignalClass::Instance().toLog("client_kika signal finished " + op_name);
			}
			if (op_name == "scripts(QVariantList, QVariantList)")
			{
				QVariantList names;
				tmp_stream >> names;
				QVariantList states;
				tmp_stream >> states;
				emit scripts(names, states);
				QByteArray tmp_arr2;
				QDataStream tmp_stream2(&tmp_arr2, QIODevice::WriteOnly);
				tmp_stream2 << op_name;
				QByteArray tmp_arr3;
				QDataStream tmp_stream3(&tmp_arr3, QIODevice::WriteOnly);
				tmp_stream3 << tmp_arr2.size();
				_sock->write(tmp_arr3 + tmp_arr2);
				_sock->waitForBytesWritten(3000);
				SRPCSignalClass::Instance().toLog("client_kika signal finished " + op_name);
			}
			if (op_name == "sendCtrl(QString, int, int, int)")
			{
				QString ctrl;
				tmp_stream >> ctrl;
				int msgID;
				tmp_stream >> msgID;
				int bvsMode;
				tmp_stream >> bvsMode;
				int uvParam;
				tmp_stream >> uvParam;
				emit sendCtrl(ctrl, msgID, bvsMode, uvParam);
				QByteArray tmp_arr2;
				QDataStream tmp_stream2(&tmp_arr2, QIODevice::WriteOnly);
				tmp_stream2 << op_name;
				QByteArray tmp_arr3;
				QDataStream tmp_stream3(&tmp_arr3, QIODevice::WriteOnly);
				tmp_stream3 << tmp_arr2.size();
				_sock->write(tmp_arr3 + tmp_arr2);
				_sock->waitForBytesWritten(3000);
				SRPCSignalClass::Instance().toLog("client_kika signal finished " + op_name);
			}
		}
	}
}

/////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////

int RPC_client_kika_SLOT_Object::test(int a)
{
	if(!connected) return 1;
	QVariantList tmp_list;
	tmp_list << QVariant(a);
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call test");
	dynamic_call("test(int)", tmp_list);
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call finished test");
	return res.toInt();
}
int RPC_client_kika_SLOT_Object::operabilityTest(int& state)
{
	if(!connected) return 1;
	QVariantList tmp_list;
	tmp_list << QVariant(state);
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call operabilityTest");
	dynamic_call("operabilityTest(int&)", tmp_list);
	state = tmp_list.at(0).toInt();
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call finished operabilityTest");
	return res.toInt();
}
int RPC_client_kika_SLOT_Object::sendKPI(const QVariantList data, int way)
{
	if(!connected) return 1;
	QVariantList tmp_list;
	tmp_list << QVariant(data);
	tmp_list << QVariant(way);
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call sendKPI");
	dynamic_call("sendKPI(QVariantList, int)", tmp_list);
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call finished sendKPI");
	return res.toInt();
}
int RPC_client_kika_SLOT_Object::subscriberCreate(int addr, int mko)
{
	if(!connected) return 1;
	QVariantList tmp_list;
	tmp_list << QVariant(addr);
	tmp_list << QVariant(mko);
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call subscriberCreate");
	dynamic_call("subscriberCreate(int, int)", tmp_list);
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call finished subscriberCreate");
	return res.toInt();
}
int RPC_client_kika_SLOT_Object::subscriberDelete(int addr, int mko)
{
	if(!connected) return 1;
	QVariantList tmp_list;
	tmp_list << QVariant(addr);
	tmp_list << QVariant(mko);
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call subscriberDelete");
	dynamic_call("subscriberDelete(int, int)", tmp_list);
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call finished subscriberDelete");
	return res.toInt();
}
int RPC_client_kika_SLOT_Object::subscriberExists(int addr, int mko)
{
	if(!connected) return 1;
	QVariantList tmp_list;
	tmp_list << QVariant(addr);
	tmp_list << QVariant(mko);
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call subscriberExists");
	dynamic_call("subscriberExists(int, int)", tmp_list);
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call finished subscriberExists");
	return res.toInt();
}
int RPC_client_kika_SLOT_Object::simulatedAbonentSetData(int mko, int addr, int saddr, int time, const QVariantList data)
{
	if(!connected) return 1;
	QVariantList tmp_list;
	tmp_list << QVariant(mko);
	tmp_list << QVariant(addr);
	tmp_list << QVariant(saddr);
	tmp_list << QVariant(time);
	tmp_list << QVariant(data);
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call simulatedAbonentSetData");
	dynamic_call("simulatedAbonentSetData(int, int, int, int, QVariantList)", tmp_list);
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call finished simulatedAbonentSetData");
	return res.toInt();
}
bool RPC_client_kika_SLOT_Object::turnOnImca()
{
	QVariantList tmp_list;
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call turnOnImca");
	dynamic_call("turnOnImca()", tmp_list);
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call finished turnOnImca");
	return res.toBool();
}
bool RPC_client_kika_SLOT_Object::turnOffImca()
{
	QVariantList tmp_list;
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call turnOffImca");
	dynamic_call("turnOffImca()", tmp_list);
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call finished turnOffImca");
	return res.toBool();
}
int RPC_client_kika_SLOT_Object::currentBoardTime(int& stepId, QDateTime& time)
{
	if(!connected) return 1;
	QVariantList tmp_list;
	tmp_list << QVariant(stepId);
	tmp_list << QVariant(time);
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call currentBoardTime");
	dynamic_call("currentBoardTime(int&, QDateTime&)", tmp_list);
	stepId = tmp_list.at(0).toInt();
	time = tmp_list.at(1).toDateTime();
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call finished currentBoardTime");
	return res.toInt();
}
int RPC_client_kika_SLOT_Object::boardTimeState()
{
	if(!connected) return 1;
	QVariantList tmp_list;
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call boardTimeState");
	dynamic_call("boardTimeState()", tmp_list);
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call finished boardTimeState");
	return res.toInt();
}
int RPC_client_kika_SLOT_Object::readSubscriberData(int mko, int addr, int saddr, int wordnum, int& rw, QVariantList& data)
{
	if(!connected) return 1;
	QVariantList tmp_list;
	tmp_list << QVariant(mko);
	tmp_list << QVariant(addr);
	tmp_list << QVariant(saddr);
	tmp_list << QVariant(wordnum);
	tmp_list << QVariant(rw);
	tmp_list << QVariant(data);
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call readSubscriberData");
	dynamic_call("readSubscriberData(int, int, int, int, int&, QVariantList&)", tmp_list);
	rw = tmp_list.at(4).toInt();
	data = tmp_list.at(5).toList();
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call finished readSubscriberData");
	return res.toInt();
}
int RPC_client_kika_SLOT_Object::requestSimulatedSubscribersState(QVariantList& data_a, QVariantList& data_m, QVariantList& data_s)
{
	if(!connected) return 1;
	QVariantList tmp_list;
	tmp_list << QVariant(data_a);
	tmp_list << QVariant(data_m);
	tmp_list << QVariant(data_s);
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call requestSimulatedSubscribersState");
	dynamic_call("requestSimulatedSubscribersState(QVariantList&, QVariantList&, QVariantList&)", tmp_list);
	data_a = tmp_list.at(0).toList();
	data_m = tmp_list.at(1).toList();
	data_s = tmp_list.at(2).toList();
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call finished requestSimulatedSubscribersState");
	return res.toInt();
}
int RPC_client_kika_SLOT_Object::scriptsInfo(QVariantList& n, QVariantList& s)
{
	if(!connected) return 1;
	QVariantList tmp_list;
	tmp_list << QVariant(n);
	tmp_list << QVariant(s);
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call scriptsInfo");
	dynamic_call("scriptsInfo(QVariantList&, QVariantList&)", tmp_list);
	n = tmp_list.at(0).toList();
	s = tmp_list.at(1).toList();
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call finished scriptsInfo");
	return res.toInt();
}
int RPC_client_kika_SLOT_Object::runScript(QString filename)
{
	if(!connected) return 1;
	QVariantList tmp_list;
	tmp_list << QVariant(filename);
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call runScript");
	dynamic_call("runScript(QString)", tmp_list);
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call finished runScript");
	return res.toInt();
}
int RPC_client_kika_SLOT_Object::stopScript()
{
	if(!connected) return 1;
	QVariantList tmp_list;
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call stopScript");
	dynamic_call("stopScript()", tmp_list);
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call finished stopScript");
	return res.toInt();
}
int RPC_client_kika_SLOT_Object::startSimulatedSubscriber(int addr)
{
	if(!connected) return 1;
	QVariantList tmp_list;
	tmp_list << QVariant(addr);
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call startSimulatedSubscriber");
	dynamic_call("startSimulatedSubscriber(int)", tmp_list);
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call finished startSimulatedSubscriber");
	return res.toInt();
}
int RPC_client_kika_SLOT_Object::stopSimulatedSubscriber(int addr)
{
	if(!connected) return 1;
	QVariantList tmp_list;
	tmp_list << QVariant(addr);
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call stopSimulatedSubscriber");
	dynamic_call("stopSimulatedSubscriber(int)", tmp_list);
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call finished stopSimulatedSubscriber");
	return res.toInt();
}
int RPC_client_kika_SLOT_Object::copyReport(const QString filename, QDateTime time_start, QDateTime time_stop, QVariantList include_filt, QVariantList exclude_filt, int isJournal)
{
	if(!connected) return 1;
	QVariantList tmp_list;
	tmp_list << QVariant(filename);
	tmp_list << QVariant(time_start);
	tmp_list << QVariant(time_stop);
	tmp_list << QVariant(include_filt);
	tmp_list << QVariant(exclude_filt);
	tmp_list << QVariant(isJournal);
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call copyReport");
	dynamic_call("copyReport(QString, QDateTime, QDateTime, QVariantList, QVariantList, int)", tmp_list);
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call finished copyReport");
	return res.toInt();
}
int RPC_client_kika_SLOT_Object::getArray(int time, int way, int aid, QVariantList& array)
{
	if(!connected) return 1;
	QVariantList tmp_list;
	tmp_list << QVariant(time);
	tmp_list << QVariant(way);
	tmp_list << QVariant(aid);
	tmp_list << QVariant(array);
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call getArray");
	dynamic_call("getArray(int, int, int, QVariantList&)", tmp_list);
	array = tmp_list.at(3).toList();
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call finished getArray");
	return res.toInt();
}
void RPC_client_kika_SLOT_Object::script_finished()
{
	QVariantList tmp_list;
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call script_finished");
	dynamic_call("script_finished()", tmp_list);
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call finished script_finished");
}
void RPC_client_kika_SLOT_Object::onBoardTimeStep_slot(int stepId, QDateTime time)
{
	QVariantList tmp_list;
	tmp_list << QVariant(stepId);
	tmp_list << QVariant(time);
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call onBoardTimeStep_slot");
	dynamic_call("onBoardTimeStep_slot(int, QDateTime)", tmp_list);
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call finished onBoardTimeStep_slot");
}
void RPC_client_kika_SLOT_Object::onBoardTimeState_slot(int state)
{
	QVariantList tmp_list;
	tmp_list << QVariant(state);
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call onBoardTimeState_slot");
	dynamic_call("onBoardTimeState_slot(int)", tmp_list);
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call finished onBoardTimeState_slot");
}
void RPC_client_kika_SLOT_Object::AbImitatorsListUpdate(QVariantList ab_list)
{
	QVariantList tmp_list;
	tmp_list << QVariant(ab_list);
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call AbImitatorsListUpdate");
	dynamic_call("AbImitatorsListUpdate(QVariantList)", tmp_list);
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call finished AbImitatorsListUpdate");
}
void RPC_client_kika_SLOT_Object::mkoExchange_slot(QVariantList _data)
{
	QVariantList tmp_list;
	tmp_list << QVariant(_data);
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call mkoExchange_slot");
	dynamic_call("mkoExchange_slot(QVariantList)", tmp_list);
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call finished mkoExchange_slot");
}
int RPC_client_kika_SLOT_Object::setAttenuationLimit(int direction, double top, double bottom)
{
	if(!connected) return 1;
	QVariantList tmp_list;
	tmp_list << QVariant(direction);
	tmp_list << QVariant(top);
	tmp_list << QVariant(bottom);
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call setAttenuationLimit");
	dynamic_call("setAttenuationLimit(int, double, double)", tmp_list);
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call finished setAttenuationLimit");
	return res.toInt();
}
int RPC_client_kika_SLOT_Object::setAttenuationSuppression(int direction, int supression)
{
	if(!connected) return 1;
	QVariantList tmp_list;
	tmp_list << QVariant(direction);
	tmp_list << QVariant(supression);
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call setAttenuationSuppression");
	dynamic_call("setAttenuationSuppression(int, int)", tmp_list);
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call finished setAttenuationSuppression");
	return res.toInt();
}
int RPC_client_kika_SLOT_Object::switchAntenna(int direction, QString port)
{
	if(!connected) return 1;
	QVariantList tmp_list;
	tmp_list << QVariant(direction);
	tmp_list << QVariant(port);
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call switchAntenna");
	dynamic_call("switchAntenna(int, QString)", tmp_list);
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call finished switchAntenna");
	return res.toInt();
}
int RPC_client_kika_SLOT_Object::requestAttenuationPower(double& bkupiPower, double& riusPower)
{
	if(!connected) return 1;
	QVariantList tmp_list;
	tmp_list << QVariant(bkupiPower);
	tmp_list << QVariant(riusPower);
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call requestAttenuationPower");
	dynamic_call("requestAttenuationPower(double&, double&)", tmp_list);
	bkupiPower = tmp_list.at(0).toDouble();
	riusPower = tmp_list.at(1).toDouble();
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call finished requestAttenuationPower");
	return res.toInt();
}
int RPC_client_kika_SLOT_Object::getScript(QString filename)
{
	if(!connected) return 1;
	QVariantList tmp_list;
	tmp_list << QVariant(filename);
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call getScript");
	dynamic_call("getScript(QString)", tmp_list);
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call finished getScript");
	return res.toInt();
}
int RPC_client_kika_SLOT_Object::rcvMsg(int msgID)
{
	if(!connected) return 1;
	QVariantList tmp_list;
	tmp_list << QVariant(msgID);
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call rcvMsg");
	dynamic_call("rcvMsg(int)", tmp_list);
	SRPCSignalClass::Instance().toLog("client_kika dynamic_call finished rcvMsg");
	return res.toInt();
}

/////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////

