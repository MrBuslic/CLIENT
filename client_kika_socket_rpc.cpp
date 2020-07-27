	#include "client_kika_socket_rpc.h"

int client_kika_Socket_RPC_SLOT_Object::obj_num = 0;
int client_kika_Socket_RPC_SIGNAL_Object::obj_num = 0;
int client_kika_Socket_RPC_SIGNAL_Object::call_number = 0;
int client_kika_Socket_RPC_SLOT_Thread::obj_num = 0;

	client_kika_Socket_RPC_SIGNAL_Thread::client_kika_Socket_RPC_SIGNAL_Thread() : QThread()
	{
		setObjectName("client_kika_Socket_RPC_SIGNAL_Thread");
	}

	void client_kika_Socket_RPC_SIGNAL_Thread::run()
	{
		rpc_srv = new client_kika_Socket_RPC_SIGNAL_Server(conn_ip, conn_port);
		rpc_srv->set_app(app);
		SRPCSignalClass::Instance().toLog("client_kika signal thread started");
		exec();
	}

	client_kika_Socket_RPC_SIGNAL_Server::client_kika_Socket_RPC_SIGNAL_Server(QString _conn_ip, int _conn_port)
	{
		rpc_server = new QTcpServer;
		connect(rpc_server, SIGNAL(newConnection()), this, SLOT(tcp_slot()));
		rpc_server->listen(((_conn_ip == "") ? QHostAddress::Any : QHostAddress(_conn_ip)), _conn_port);
		SRPCSignalClass::Instance().toLog(QString("signal server started listen ip %1 port %2").arg(_conn_ip).arg(_conn_port));

	}

	void client_kika_Socket_RPC_SIGNAL_Server::tcp_slot()
	{
		SRPCSignalClass::Instance().toLog("client_kika signal client connected");
		std::shared_ptr<client_kika_Socket_RPC_SIGNAL_Object> tmp_obj(new client_kika_Socket_RPC_SIGNAL_Object);
		tmp_obj->set_app(app);
		tmp_obj->set_socket(rpc_server->nextPendingConnection());
		rpc_objects << tmp_obj;
	}

	client_kika_Socket_RPC_SLOT_Server_Thread::client_kika_Socket_RPC_SLOT_Server_Thread() : QThread()
	{
		setObjectName("Socket_RPC_SLOT_Server_Thread");
	}

	client_kika_Socket_RPC_SLOT_Server::client_kika_Socket_RPC_SLOT_Server(QString _conn_ip, int _conn_port, ClientKika* _app) : QTcpServer(), app(_app)
	{
		listen(((_conn_ip == "") ? QHostAddress::Any : QHostAddress(_conn_ip)), _conn_port);
		SRPCSignalClass::Instance().toLog(QString("slot server started listen ip %1 port %2").arg(_conn_ip).arg(_conn_port));
	}


	void client_kika_Socket_RPC_SLOT_Server_Thread::run()
	{
		rpc_srv = new client_kika_Socket_RPC_SLOT_Server(conn_ip, conn_port, app);
		SRPCSignalClass::Instance().toLog("client_kika slot thread started");
		exec();
	}

	void client_kika_Socket_RPC_SLOT_Thread::run()
	{
		rpc_obj = std::shared_ptr<client_kika_Socket_RPC_SLOT_Object>(new client_kika_Socket_RPC_SLOT_Object(app, socketDescriptor));
		exec();
	}

	client_kika_Socket_RPC_SLOT_Thread::client_kika_Socket_RPC_SLOT_Thread(ClientKika* _app, int _socketDescriptor) : app(_app), socketDescriptor(_socketDescriptor)
	{
	setObjectName(QString("client_kika_Socket_RPC_SLOT_Thread_%1").arg(obj_num++));
	}

	void client_kika_Socket_RPC_SLOT_Server::incomingConnection(qintptr socketDescriptor)
	{
		SRPCSignalClass::Instance().toLog("client_kika slot client connected");
		std::shared_ptr<client_kika_Socket_RPC_SLOT_Thread> tmp_obj(new client_kika_Socket_RPC_SLOT_Thread(app, socketDescriptor));
		tmp_obj->start();
		rpc_objects << tmp_obj;
	}

	client_kika_Socket_RPC_SLOT_Object::client_kika_Socket_RPC_SLOT_Object(ClientKika* _app, int socketDescriptor) : QObject(), with_return(false), app(_app)
	{
	setObjectName(QString("client_kika_SLOT_Object_%1").arg(obj_num++));
		operators_map["QuerySlots()"] = &client_kika_Socket_RPC_SLOT_Object::QuerySlots;
		///////////////////////////////////////////////////////////////////////
		operators_map["test(int)"] = &client_kika_Socket_RPC_SLOT_Object::test;
		operators_map["operabilityTest(int&)"] = &client_kika_Socket_RPC_SLOT_Object::operabilityTest;
		operators_map["sendKPI(QVariantList, int)"] = &client_kika_Socket_RPC_SLOT_Object::sendKPI;
		operators_map["subscriberCreate(int, int)"] = &client_kika_Socket_RPC_SLOT_Object::subscriberCreate;
		operators_map["subscriberDelete(int, int)"] = &client_kika_Socket_RPC_SLOT_Object::subscriberDelete;
		operators_map["subscriberExists(int, int)"] = &client_kika_Socket_RPC_SLOT_Object::subscriberExists;
		operators_map["simulatedAbonentSetData(int, int, int, int, QVariantList)"] = &client_kika_Socket_RPC_SLOT_Object::simulatedAbonentSetData;
		operators_map["turnOnImca()"] = &client_kika_Socket_RPC_SLOT_Object::turnOnImca;
		operators_map["turnOffImca()"] = &client_kika_Socket_RPC_SLOT_Object::turnOffImca;
		operators_map["currentBoardTime(int&, QDateTime&)"] = &client_kika_Socket_RPC_SLOT_Object::currentBoardTime;
		operators_map["boardTimeState()"] = &client_kika_Socket_RPC_SLOT_Object::boardTimeState;
		operators_map["readSubscriberData(int, int, int, int, int&, QVariantList&)"] = &client_kika_Socket_RPC_SLOT_Object::readSubscriberData;
		operators_map["requestSimulatedSubscribersState(QVariantList&, QVariantList&, QVariantList&)"] = &client_kika_Socket_RPC_SLOT_Object::requestSimulatedSubscribersState;
		operators_map["scriptsInfo(QVariantList&, QVariantList&)"] = &client_kika_Socket_RPC_SLOT_Object::scriptsInfo;
		operators_map["runScript(QString)"] = &client_kika_Socket_RPC_SLOT_Object::runScript;
		operators_map["stopScript()"] = &client_kika_Socket_RPC_SLOT_Object::stopScript;
		operators_map["startSimulatedSubscriber(int)"] = &client_kika_Socket_RPC_SLOT_Object::startSimulatedSubscriber;
		operators_map["stopSimulatedSubscriber(int)"] = &client_kika_Socket_RPC_SLOT_Object::stopSimulatedSubscriber;
		operators_map["copyReport(QString, QDateTime, QDateTime, QVariantList, QVariantList, int)"] = &client_kika_Socket_RPC_SLOT_Object::copyReport;
		operators_map["getArray(int, int, int, QVariantList&)"] = &client_kika_Socket_RPC_SLOT_Object::getArray;
		operators_map["script_finished()"] = &client_kika_Socket_RPC_SLOT_Object::script_finished;
		operators_map["onBoardTimeStep_slot(int, QDateTime)"] = &client_kika_Socket_RPC_SLOT_Object::onBoardTimeStep_slot;
		operators_map["onBoardTimeState_slot(int)"] = &client_kika_Socket_RPC_SLOT_Object::onBoardTimeState_slot;
		operators_map["AbImitatorsListUpdate(QVariantList)"] = &client_kika_Socket_RPC_SLOT_Object::AbImitatorsListUpdate;
		operators_map["mkoExchange_slot(QVariantList)"] = &client_kika_Socket_RPC_SLOT_Object::mkoExchange_slot;
		operators_map["setAttenuationLimit(int, double, double)"] = &client_kika_Socket_RPC_SLOT_Object::setAttenuationLimit;
		operators_map["setAttenuationSuppression(int, int)"] = &client_kika_Socket_RPC_SLOT_Object::setAttenuationSuppression;
		operators_map["switchAntenna(int, QString)"] = &client_kika_Socket_RPC_SLOT_Object::switchAntenna;
		operators_map["requestAttenuationPower(double&, double&)"] = &client_kika_Socket_RPC_SLOT_Object::requestAttenuationPower;
		operators_map["getScript(QString)"] = &client_kika_Socket_RPC_SLOT_Object::getScript;
		operators_map["rcvMsg(int)"] = &client_kika_Socket_RPC_SLOT_Object::rcvMsg;
		///////////////////////////////////////////////////////////////////////
		///////////////////////////////////////////////////////////////////////
		rpc_socket = new QTcpSocket();
		rpc_socket->setSocketDescriptor(socketDescriptor);
		connect(rpc_socket, SIGNAL(readyRead()), this, SLOT(read_data()));
		connect(rpc_socket, SIGNAL(error(QAbstractSocket::SocketError)), this, SLOT(sock_error(QAbstractSocket::SocketError)));
	}

	client_kika_Socket_RPC_SIGNAL_Object::client_kika_Socket_RPC_SIGNAL_Object() : QObject()
	{
		setObjectName(QString("client_kika_SIGNAL_Object_%1").arg(obj_num++));
		connect(this, SIGNAL(send_signal(QByteArray*)), this, SLOT(send_signal_slot(QByteArray*)), Qt::BlockingQueuedConnection);
	}

	void client_kika_Socket_RPC_SIGNAL_Object::send_signal_func(QByteArray* _arr)
	{
		QMutexLocker locker(&signal_mutex);
		emit send_signal(_arr);
	}

	void client_kika_Socket_RPC_SLOT_Object::sock_error(QAbstractSocket::SocketError _err)
	{
		SRPCSignalClass::Instance().toLog(QString("%1 SLOT SOCK ERROR!!! %2").arg(this->objectName()).arg(_err));
	}

	void client_kika_Socket_RPC_SIGNAL_Object::set_socket(QTcpSocket* _rpc_socket)
	{
		rpc_socket = _rpc_socket;
		connect(rpc_socket, SIGNAL(readyRead()), this, SLOT(read_data()));
		connect(rpc_socket, SIGNAL(error(QAbstractSocket::SocketError)), this, SLOT(sock_error(QAbstractSocket::SocketError)));
	}

	void client_kika_Socket_RPC_SIGNAL_Object::sock_error(QAbstractSocket::SocketError _err)
	{
		SRPCSignalClass::Instance().toLog(QString("%1 SIGNAL SOCK ERROR!!! %2").arg(this->objectName()).arg(_err));
		if (_err == QAbstractSocket::SocketError::SocketTimeoutError)
			return;
		disconnect(app, SIGNAL(onBoardTimeStep(int, QDateTime)), this, SLOT(onBoardTimeStep(int, QDateTime)));
		disconnect(app, SIGNAL(onBoardTimeState(bool)), this, SLOT(onBoardTimeState(bool)));
		disconnect(app, SIGNAL(mkoExchange(QVariantList)), this, SLOT(mkoExchange(QVariantList)));
		disconnect(app, SIGNAL(simulatedSubscribersState(QVariantList, QVariantList, QVariantList)), this, SLOT(simulatedSubscribersState(QVariantList, QVariantList, QVariantList)));
		disconnect(app, SIGNAL(currentScript(QString)), this, SLOT(currentScript(QString)));
		disconnect(app, SIGNAL(showInputDialog(QString, QString&)), this, SLOT(showInputDialog(QString, QString&)));
		disconnect(app, SIGNAL(showDialog(QString, QVariantList, int, int, int&)), this, SLOT(showDialog(QString, QVariantList, int, int, int&)));
		disconnect(app, SIGNAL(code732(int)), this, SLOT(code732(int)));
		disconnect(app, SIGNAL(scripts(QVariantList, QVariantList)), this, SLOT(scripts(QVariantList, QVariantList)));
		disconnect(app, SIGNAL(sendCtrl(QString, int, int, int)), this, SLOT(sendCtrl(QString, int, int, int)));
	}
	void client_kika_Socket_RPC_SIGNAL_Object::set_app(ClientKika* _app)
	{
		app = _app;
		connect(app, SIGNAL(onBoardTimeStep(int, QDateTime)), this, SLOT(onBoardTimeStep(int, QDateTime)), Qt::DirectConnection);
		data_map.insert("onBoardTimeStep(int, QDateTime)", std::shared_ptr<SignalData>(new SignalData()));
		connect(app, SIGNAL(onBoardTimeState(bool)), this, SLOT(onBoardTimeState(bool)), Qt::DirectConnection);
		data_map.insert("onBoardTimeState(bool)", std::shared_ptr<SignalData>(new SignalData()));
		connect(app, SIGNAL(mkoExchange(QVariantList)), this, SLOT(mkoExchange(QVariantList)), Qt::DirectConnection);
		data_map.insert("mkoExchange(QVariantList)", std::shared_ptr<SignalData>(new SignalData()));
		connect(app, SIGNAL(simulatedSubscribersState(QVariantList, QVariantList, QVariantList)), this, SLOT(simulatedSubscribersState(QVariantList, QVariantList, QVariantList)), Qt::DirectConnection);
		data_map.insert("simulatedSubscribersState(QVariantList, QVariantList, QVariantList)", std::shared_ptr<SignalData>(new SignalData()));
		connect(app, SIGNAL(currentScript(QString)), this, SLOT(currentScript(QString)), Qt::DirectConnection);
		data_map.insert("currentScript(QString)", std::shared_ptr<SignalData>(new SignalData()));
		connect(app, SIGNAL(showInputDialog(QString, QString&)), this, SLOT(showInputDialog(QString, QString&)), Qt::DirectConnection);
		data_map.insert("showInputDialog(QString, QString&)", std::shared_ptr<SignalData>(new SignalData()));
		connect(app, SIGNAL(showDialog(QString, QVariantList, int, int, int&)), this, SLOT(showDialog(QString, QVariantList, int, int, int&)), Qt::DirectConnection);
		data_map.insert("showDialog(QString, QVariantList, int, int, int&)", std::shared_ptr<SignalData>(new SignalData()));
		connect(app, SIGNAL(code732(int)), this, SLOT(code732(int)), Qt::DirectConnection);
		data_map.insert("code732(int)", std::shared_ptr<SignalData>(new SignalData()));
		connect(app, SIGNAL(scripts(QVariantList, QVariantList)), this, SLOT(scripts(QVariantList, QVariantList)), Qt::DirectConnection);
		data_map.insert("scripts(QVariantList, QVariantList)", std::shared_ptr<SignalData>(new SignalData()));
		connect(app, SIGNAL(sendCtrl(QString, int, int, int)), this, SLOT(sendCtrl(QString, int, int, int)), Qt::DirectConnection);
		data_map.insert("sendCtrl(QString, int, int, int)", std::shared_ptr<SignalData>(new SignalData()));

	}

	void client_kika_Socket_RPC_SLOT_Object::read_data()
	{
		//LARGE_INTEGER _freq;
		//LARGE_INTEGER tmp1;
		//LARGE_INTEGER tmp2;
		int tmp_size;
		int tmp_bytes = rpc_socket->bytesAvailable();
		if (tmp_bytes < 4)
			return;
		QByteArray tmp_size_arr = rpc_socket->read(4);
		QDataStream tmp_size_stream(&tmp_size_arr, QIODevice::ReadOnly);
		tmp_size_stream >> tmp_size;
		while (1)
		{
			tmp_bytes = rpc_socket->bytesAvailable();
			if (tmp_bytes >= tmp_size)
			break;
			rpc_socket->waitForReadyRead(500);
		}
		SRPCSignalClass::Instance().toLog(QString(" %1 new data %2 bytes").arg(objectName()).arg(tmp_size));
		QByteArray tmp_arr = rpc_socket->read(tmp_size);
		QDataStream tmp_stream(&tmp_arr, QIODevice::ReadOnly);
		int call_n;
		tmp_stream >> call_n;
		QString op_name;
		tmp_stream >> op_name;
		SRPCSignalClass::Instance().toLog(QString("%1 op_name %2 call_n %3").arg(objectName()).arg(op_name).arg(call_n));
		OPERATORS_MAP::iterator op_itr = operators_map.find(op_name);
		QVariant res = 1;
		with_return = false;
		QVariantList var_list;
		tmp_stream >> var_list;
		if (op_itr != operators_map.end())
			res = (this->*op_itr.value())(var_list);
		//QueryPerformanceCounter(&tmp2);
		//double tmp_time = (tmp2.QuadPart-tmp1.QuadPart)*1e6/_freq.QuadPart;
		//qDebug() << tmp_time;
		QByteArray tmp_arr2;
		QDataStream tmp_stream2(&tmp_arr2, QIODevice::WriteOnly);
		if (!with_return)
		{
			tmp_stream2 << QString("response");
			tmp_stream2 << res;
		}
		else
		{
			tmp_stream2 << QString("response_return");
			tmp_stream2 << res;
			tmp_stream2 << var_list;
		}
		QByteArray tmp_arr3;
		QDataStream tmp_stream3(&tmp_arr3, QIODevice::WriteOnly);
		tmp_stream3 << tmp_arr2.size();
		rpc_socket->write(tmp_arr3+tmp_arr2);
		for (int i = 0; i<3; ++i)
		{
			if (rpc_socket->waitForBytesWritten(3000))
				break; 
			else
				SRPCSignalClass::Instance().toLog(QString(" == == == == == == == == == == == == == = %1 response wait failed %2").arg(objectName()).arg(rpc_socket->errorString()));
		}
		SRPCSignalClass::Instance().toLog(QString(" %1 %2 call_n %3 response sent %4 %5 %6").arg(objectName()).arg(op_name).arg(call_n).arg(tmp_arr2.size()).arg(tmp_arr3.size()).arg(tmp_arr3.data())); 
	}

	void client_kika_Socket_RPC_SIGNAL_Object::send_signal_slot(QByteArray* _arr)
	{
		rpc_socket->write(*_arr);
		rpc_socket->waitForBytesWritten(3000);
	}

	void client_kika_Socket_RPC_SIGNAL_Object::read_data()
	{
		int tmp_size;
		while (rpc_socket->bytesAvailable())
		{
			int tmp_bytes = rpc_socket->bytesAvailable();
			while (tmp_bytes < 4)
			{
				rpc_socket->waitForReadyRead(100);
				tmp_bytes = rpc_socket->bytesAvailable();
			}
			QByteArray tmp_size_arr = rpc_socket->read(4);
			QDataStream tmp_size_stream(&tmp_size_arr, QIODevice::ReadOnly);
			tmp_size_stream >> tmp_size;
			while (1)
			{
				tmp_bytes = rpc_socket->bytesAvailable();
				if (tmp_bytes >= tmp_size)
					break;
				rpc_socket->waitForReadyRead(100);
			}
			QByteArray tmp_arr = rpc_socket->read(tmp_size);
			QDataStream tmp_stream(&tmp_arr, QIODevice::ReadOnly);
			QVariantList signal_data;
			QString signal_name;
			tmp_stream >> signal_name;
			if (signal_name == "connect")
			{
				tmp_stream >> signal_name;
				if (!data_map.contains(signal_name))
					return;
				SRPCSignalClass::Instance().toLog(QString("%1 connect signal %2").arg(objectName()).arg(signal_name));
				data_map[signal_name]->signal_needed = true;
			}
			else
			if (signal_name == "disconnect")
			{
				tmp_stream >> signal_name;
				if (!data_map.contains(signal_name))
					return;
				SRPCSignalClass::Instance().toLog(QString("%1 disconnect signal %2").arg(objectName()).arg(signal_name));
				data_map[signal_name]->signal_needed = false;
			}
			else
			{
				if (!data_map.contains(signal_name))
					return;
				auto& descriptor = *data_map[signal_name].get();
				SRPCSignalClass::Instance().toLog(QString("%1 signal %2 received data").arg(objectName()).arg(signal_name));
				if (signal_name.toLocal8Bit().size() != tmp_size)
					tmp_stream >> signal_data;
				descriptor.signal_data = signal_data;
//				data_map[signal_name]->cond.wakeAll();
				descriptor.mutex.unlock();
			}
		}
	}
	/////////////////////////////////////////////////////////////////////////////////////////////////////////
	/////////////////////////////////////////////////////////////////////////////////////////////////////////
	/////////////////////////////////////////////////////////////////////////////////////////////////////////
	/////////////////////////////////////////////////////////////////////////////////////////////////////////

	void client_kika_Socket_RPC_SIGNAL_Object::onBoardTimeStep(int stepId, QDateTime time)
	{
		auto& descriptor = *data_map["onBoardTimeStep(int, QDateTime)"].get();
		if (!descriptor.signal_needed)
			return;
		QByteArray tmp_arr;
		QDataStream tmp_stream(&tmp_arr, QIODevice::WriteOnly);
		tmp_stream << QString("onBoardTimeStep(int, QDateTime)");
		tmp_stream << (++call_number);
		SRPCSignalClass::Instance().toLog(QString("%1 from thread %2 send_signal onBoardTimeStep  call_number %3").arg(objectName()).arg(QThread::currentThread()->objectName()).arg(call_number));
		tmp_stream << stepId;
		SRPCSignalClass::Instance().toLog(QString("onBoardTimeStep  call_number %2 stepId =  %1").arg(RPCSignalClass::QVariantToString(stepId)).arg(call_number));
		tmp_stream << time;
		SRPCSignalClass::Instance().toLog(QString("onBoardTimeStep  call_number %2 time =  %1").arg(RPCSignalClass::QVariantToString(time)).arg(call_number));
		QByteArray tmp_arr2;
		QDataStream tmp_stream2(&tmp_arr2, QIODevice::WriteOnly);
		tmp_stream2 << tmp_arr.size();
		tmp_arr2 += tmp_arr;
		descriptor.mutex.lock();
		send_signal_func(&tmp_arr2);
		SRPCSignalClass::Instance().toLog(QString("%1 send_signal onBoardTimeStep sended").arg(objectName()));
		descriptor.mutex.lock();
		descriptor.mutex.unlock();
		SRPCSignalClass::Instance().toLog(QString("%1 send_signal onBoardTimeStep finished").arg(objectName()));
	}
	void client_kika_Socket_RPC_SIGNAL_Object::onBoardTimeState(bool state)
	{
		auto& descriptor = *data_map["onBoardTimeState(bool)"].get();
		if (!descriptor.signal_needed)
			return;
		QByteArray tmp_arr;
		QDataStream tmp_stream(&tmp_arr, QIODevice::WriteOnly);
		tmp_stream << QString("onBoardTimeState(bool)");
		tmp_stream << (++call_number);
		SRPCSignalClass::Instance().toLog(QString("%1 from thread %2 send_signal onBoardTimeState  call_number %3").arg(objectName()).arg(QThread::currentThread()->objectName()).arg(call_number));
		tmp_stream << state;
		SRPCSignalClass::Instance().toLog(QString("onBoardTimeState  call_number %2 state =  %1").arg(RPCSignalClass::QVariantToString(state)).arg(call_number));
		QByteArray tmp_arr2;
		QDataStream tmp_stream2(&tmp_arr2, QIODevice::WriteOnly);
		tmp_stream2 << tmp_arr.size();
		tmp_arr2 += tmp_arr;
		descriptor.mutex.lock();
		send_signal_func(&tmp_arr2);
		SRPCSignalClass::Instance().toLog(QString("%1 send_signal onBoardTimeState sended").arg(objectName()));
		descriptor.mutex.lock();
		descriptor.mutex.unlock();
		SRPCSignalClass::Instance().toLog(QString("%1 send_signal onBoardTimeState finished").arg(objectName()));
	}
	void client_kika_Socket_RPC_SIGNAL_Object::mkoExchange(QVariantList data)
	{
		auto& descriptor = *data_map["mkoExchange(QVariantList)"].get();
		if (!descriptor.signal_needed)
			return;
		QByteArray tmp_arr;
		QDataStream tmp_stream(&tmp_arr, QIODevice::WriteOnly);
		tmp_stream << QString("mkoExchange(QVariantList)");
		tmp_stream << (++call_number);
		SRPCSignalClass::Instance().toLog(QString("%1 from thread %2 send_signal mkoExchange  call_number %3").arg(objectName()).arg(QThread::currentThread()->objectName()).arg(call_number));
		tmp_stream << data;
		SRPCSignalClass::Instance().toLog(QString("mkoExchange  call_number %2 data =  %1").arg(RPCSignalClass::QVariantToString(data)).arg(call_number));
		QByteArray tmp_arr2;
		QDataStream tmp_stream2(&tmp_arr2, QIODevice::WriteOnly);
		tmp_stream2 << tmp_arr.size();
		tmp_arr2 += tmp_arr;
		descriptor.mutex.lock();
		send_signal_func(&tmp_arr2);
		SRPCSignalClass::Instance().toLog(QString("%1 send_signal mkoExchange sended").arg(objectName()));
		descriptor.mutex.lock();
		descriptor.mutex.unlock();
		SRPCSignalClass::Instance().toLog(QString("%1 send_signal mkoExchange finished").arg(objectName()));
	}
	void client_kika_Socket_RPC_SIGNAL_Object::simulatedSubscribersState(QVariantList a, QVariantList m, QVariantList s)
	{
		auto& descriptor = *data_map["simulatedSubscribersState(QVariantList, QVariantList, QVariantList)"].get();
		if (!descriptor.signal_needed)
			return;
		QByteArray tmp_arr;
		QDataStream tmp_stream(&tmp_arr, QIODevice::WriteOnly);
		tmp_stream << QString("simulatedSubscribersState(QVariantList, QVariantList, QVariantList)");
		tmp_stream << (++call_number);
		SRPCSignalClass::Instance().toLog(QString("%1 from thread %2 send_signal simulatedSubscribersState  call_number %3").arg(objectName()).arg(QThread::currentThread()->objectName()).arg(call_number));
		tmp_stream << a;
		SRPCSignalClass::Instance().toLog(QString("simulatedSubscribersState  call_number %2 a =  %1").arg(RPCSignalClass::QVariantToString(a)).arg(call_number));
		tmp_stream << m;
		SRPCSignalClass::Instance().toLog(QString("simulatedSubscribersState  call_number %2 m =  %1").arg(RPCSignalClass::QVariantToString(m)).arg(call_number));
		tmp_stream << s;
		SRPCSignalClass::Instance().toLog(QString("simulatedSubscribersState  call_number %2 s =  %1").arg(RPCSignalClass::QVariantToString(s)).arg(call_number));
		QByteArray tmp_arr2;
		QDataStream tmp_stream2(&tmp_arr2, QIODevice::WriteOnly);
		tmp_stream2 << tmp_arr.size();
		tmp_arr2 += tmp_arr;
		descriptor.mutex.lock();
		send_signal_func(&tmp_arr2);
		SRPCSignalClass::Instance().toLog(QString("%1 send_signal simulatedSubscribersState sended").arg(objectName()));
		descriptor.mutex.lock();
		descriptor.mutex.unlock();
		SRPCSignalClass::Instance().toLog(QString("%1 send_signal simulatedSubscribersState finished").arg(objectName()));
	}
	void client_kika_Socket_RPC_SIGNAL_Object::currentScript(QString name)
	{
		auto& descriptor = *data_map["currentScript(QString)"].get();
		if (!descriptor.signal_needed)
			return;
		QByteArray tmp_arr;
		QDataStream tmp_stream(&tmp_arr, QIODevice::WriteOnly);
		tmp_stream << QString("currentScript(QString)");
		tmp_stream << (++call_number);
		SRPCSignalClass::Instance().toLog(QString("%1 from thread %2 send_signal currentScript  call_number %3").arg(objectName()).arg(QThread::currentThread()->objectName()).arg(call_number));
		tmp_stream << name;
		SRPCSignalClass::Instance().toLog(QString("currentScript  call_number %2 name =  %1").arg(RPCSignalClass::QVariantToString(name)).arg(call_number));
		QByteArray tmp_arr2;
		QDataStream tmp_stream2(&tmp_arr2, QIODevice::WriteOnly);
		tmp_stream2 << tmp_arr.size();
		tmp_arr2 += tmp_arr;
		descriptor.mutex.lock();
		send_signal_func(&tmp_arr2);
		SRPCSignalClass::Instance().toLog(QString("%1 send_signal currentScript sended").arg(objectName()));
		descriptor.mutex.lock();
		descriptor.mutex.unlock();
		SRPCSignalClass::Instance().toLog(QString("%1 send_signal currentScript finished").arg(objectName()));
	}
	void client_kika_Socket_RPC_SIGNAL_Object::showInputDialog(QString context, QString& res)
	{
		auto& descriptor = *data_map["showInputDialog(QString, QString&)"].get();
		if (!descriptor.signal_needed)
			return;
		QByteArray tmp_arr;
		QDataStream tmp_stream(&tmp_arr, QIODevice::WriteOnly);
		tmp_stream << QString("showInputDialog(QString, QString&)");
		tmp_stream << (++call_number);
		SRPCSignalClass::Instance().toLog(QString("%1 from thread %2 send_signal showInputDialog  call_number %3").arg(objectName()).arg(QThread::currentThread()->objectName()).arg(call_number));
		tmp_stream << context;
		SRPCSignalClass::Instance().toLog(QString("showInputDialog  call_number %2 context =  %1").arg(RPCSignalClass::QVariantToString(context)).arg(call_number));
		tmp_stream << res;
		SRPCSignalClass::Instance().toLog(QString("showInputDialog  call_number %2 res =  %1").arg(RPCSignalClass::QVariantToString(res)).arg(call_number));
		QByteArray tmp_arr2;
		QDataStream tmp_stream2(&tmp_arr2, QIODevice::WriteOnly);
		tmp_stream2 << tmp_arr.size();
		tmp_arr2 += tmp_arr;
		descriptor.mutex.lock();
		send_signal_func(&tmp_arr2);
		SRPCSignalClass::Instance().toLog(QString("%1 send_signal showInputDialog sended").arg(objectName()));
		descriptor.mutex.lock();
		descriptor.mutex.unlock();
		res = data_map["showInputDialog(QString, QString&)"]->signal_data.at(1).toString();
		SRPCSignalClass::Instance().toLog(QString("%1 send_signal showInputDialog finished").arg(objectName()));
	}
	void client_kika_Socket_RPC_SIGNAL_Object::showDialog(QString context, QVariantList buttonList, int defaultValue, int timeout, int& res)
	{
		auto& descriptor = *data_map["showDialog(QString, QVariantList, int, int, int&)"].get();
		if (!descriptor.signal_needed)
			return;
		QByteArray tmp_arr;
		QDataStream tmp_stream(&tmp_arr, QIODevice::WriteOnly);
		tmp_stream << QString("showDialog(QString, QVariantList, int, int, int&)");
		tmp_stream << (++call_number);
		SRPCSignalClass::Instance().toLog(QString("%1 from thread %2 send_signal showDialog  call_number %3").arg(objectName()).arg(QThread::currentThread()->objectName()).arg(call_number));
		tmp_stream << context;
		SRPCSignalClass::Instance().toLog(QString("showDialog  call_number %2 context =  %1").arg(RPCSignalClass::QVariantToString(context)).arg(call_number));
		tmp_stream << buttonList;
		SRPCSignalClass::Instance().toLog(QString("showDialog  call_number %2 buttonList =  %1").arg(RPCSignalClass::QVariantToString(buttonList)).arg(call_number));
		tmp_stream << defaultValue;
		SRPCSignalClass::Instance().toLog(QString("showDialog  call_number %2 defaultValue =  %1").arg(RPCSignalClass::QVariantToString(defaultValue)).arg(call_number));
		tmp_stream << timeout;
		SRPCSignalClass::Instance().toLog(QString("showDialog  call_number %2 timeout =  %1").arg(RPCSignalClass::QVariantToString(timeout)).arg(call_number));
		tmp_stream << res;
		SRPCSignalClass::Instance().toLog(QString("showDialog  call_number %2 res =  %1").arg(RPCSignalClass::QVariantToString(res)).arg(call_number));
		QByteArray tmp_arr2;
		QDataStream tmp_stream2(&tmp_arr2, QIODevice::WriteOnly);
		tmp_stream2 << tmp_arr.size();
		tmp_arr2 += tmp_arr;
		descriptor.mutex.lock();
		send_signal_func(&tmp_arr2);
		SRPCSignalClass::Instance().toLog(QString("%1 send_signal showDialog sended").arg(objectName()));
		descriptor.mutex.lock();
		descriptor.mutex.unlock();
		res = data_map["showDialog(QString, QVariantList, int, int, int&)"]->signal_data.at(4).toInt();
		SRPCSignalClass::Instance().toLog(QString("%1 send_signal showDialog finished").arg(objectName()));
	}
	void client_kika_Socket_RPC_SIGNAL_Object::code732(int code)
	{
		auto& descriptor = *data_map["code732(int)"].get();
		if (!descriptor.signal_needed)
			return;
		QByteArray tmp_arr;
		QDataStream tmp_stream(&tmp_arr, QIODevice::WriteOnly);
		tmp_stream << QString("code732(int)");
		tmp_stream << (++call_number);
		SRPCSignalClass::Instance().toLog(QString("%1 from thread %2 send_signal code732  call_number %3").arg(objectName()).arg(QThread::currentThread()->objectName()).arg(call_number));
		tmp_stream << code;
		SRPCSignalClass::Instance().toLog(QString("code732  call_number %2 code =  %1").arg(RPCSignalClass::QVariantToString(code)).arg(call_number));
		QByteArray tmp_arr2;
		QDataStream tmp_stream2(&tmp_arr2, QIODevice::WriteOnly);
		tmp_stream2 << tmp_arr.size();
		tmp_arr2 += tmp_arr;
		descriptor.mutex.lock();
		send_signal_func(&tmp_arr2);
		SRPCSignalClass::Instance().toLog(QString("%1 send_signal code732 sended").arg(objectName()));
		descriptor.mutex.lock();
		descriptor.mutex.unlock();
		SRPCSignalClass::Instance().toLog(QString("%1 send_signal code732 finished").arg(objectName()));
	}
	void client_kika_Socket_RPC_SIGNAL_Object::scripts(QVariantList names, QVariantList states)
	{
		auto& descriptor = *data_map["scripts(QVariantList, QVariantList)"].get();
		if (!descriptor.signal_needed)
			return;
		QByteArray tmp_arr;
		QDataStream tmp_stream(&tmp_arr, QIODevice::WriteOnly);
		tmp_stream << QString("scripts(QVariantList, QVariantList)");
		tmp_stream << (++call_number);
		SRPCSignalClass::Instance().toLog(QString("%1 from thread %2 send_signal scripts  call_number %3").arg(objectName()).arg(QThread::currentThread()->objectName()).arg(call_number));
		tmp_stream << names;
		SRPCSignalClass::Instance().toLog(QString("scripts  call_number %2 names =  %1").arg(RPCSignalClass::QVariantToString(names)).arg(call_number));
		tmp_stream << states;
		SRPCSignalClass::Instance().toLog(QString("scripts  call_number %2 states =  %1").arg(RPCSignalClass::QVariantToString(states)).arg(call_number));
		QByteArray tmp_arr2;
		QDataStream tmp_stream2(&tmp_arr2, QIODevice::WriteOnly);
		tmp_stream2 << tmp_arr.size();
		tmp_arr2 += tmp_arr;
		descriptor.mutex.lock();
		send_signal_func(&tmp_arr2);
		SRPCSignalClass::Instance().toLog(QString("%1 send_signal scripts sended").arg(objectName()));
		descriptor.mutex.lock();
		descriptor.mutex.unlock();
		SRPCSignalClass::Instance().toLog(QString("%1 send_signal scripts finished").arg(objectName()));
	}
	void client_kika_Socket_RPC_SIGNAL_Object::sendCtrl(QString ctrl, int msgID, int bvsMode, int uvParam)
	{
		auto& descriptor = *data_map["sendCtrl(QString, int, int, int)"].get();
		if (!descriptor.signal_needed)
			return;
		QByteArray tmp_arr;
		QDataStream tmp_stream(&tmp_arr, QIODevice::WriteOnly);
		tmp_stream << QString("sendCtrl(QString, int, int, int)");
		tmp_stream << (++call_number);
		SRPCSignalClass::Instance().toLog(QString("%1 from thread %2 send_signal sendCtrl  call_number %3").arg(objectName()).arg(QThread::currentThread()->objectName()).arg(call_number));
		tmp_stream << ctrl;
		SRPCSignalClass::Instance().toLog(QString("sendCtrl  call_number %2 ctrl =  %1").arg(RPCSignalClass::QVariantToString(ctrl)).arg(call_number));
		tmp_stream << msgID;
		SRPCSignalClass::Instance().toLog(QString("sendCtrl  call_number %2 msgID =  %1").arg(RPCSignalClass::QVariantToString(msgID)).arg(call_number));
		tmp_stream << bvsMode;
		SRPCSignalClass::Instance().toLog(QString("sendCtrl  call_number %2 bvsMode =  %1").arg(RPCSignalClass::QVariantToString(bvsMode)).arg(call_number));
		tmp_stream << uvParam;
		SRPCSignalClass::Instance().toLog(QString("sendCtrl  call_number %2 uvParam =  %1").arg(RPCSignalClass::QVariantToString(uvParam)).arg(call_number));
		QByteArray tmp_arr2;
		QDataStream tmp_stream2(&tmp_arr2, QIODevice::WriteOnly);
		tmp_stream2 << tmp_arr.size();
		tmp_arr2 += tmp_arr;
		descriptor.mutex.lock();
		send_signal_func(&tmp_arr2);
		SRPCSignalClass::Instance().toLog(QString("%1 send_signal sendCtrl sended").arg(objectName()));
		descriptor.mutex.lock();
		descriptor.mutex.unlock();
		SRPCSignalClass::Instance().toLog(QString("%1 send_signal sendCtrl finished").arg(objectName()));
	}
	/////////////////////////////////////////////////////////////////////////////////////////////////////////
	/////////////////////////////////////////////////////////////////////////////////////////////////////////
	QVariant client_kika_Socket_RPC_SLOT_Object::QuerySlots(QVariantList& _values)
	{
		QString tmp_string;
		int _count = operators_map.keys().count();
		for (int i = 0; i < _count; ++i)
			tmp_string += operators_map.keys().at(i);
		return tmp_string;
	}
	/////////////////////////////////////////////////////////////////////////////////////////////////////////

	QVariant client_kika_Socket_RPC_SLOT_Object::test(QVariantList& _values)
	{
		try
		{
			SRPCSignalClass::Instance().toLog(QString("%1 _values = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(_values)));
			int a = _values.at(0).value<int>();
			int res = app->test(a);
			SRPCSignalClass::Instance().toLog(QString("%1 return = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(res)));
			return res;
		}
		catch(const std::exception &)
		{
			return 1;
		}
		catch(...)
		{
			return 1;
		}
	}
	QVariant client_kika_Socket_RPC_SLOT_Object::operabilityTest(QVariantList& _values)
	{
		try
		{
			SRPCSignalClass::Instance().toLog(QString("%1 _values = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(_values)));
			int state = _values.at(0).value<int>();
			int res = app->operabilityTest(state);
			_values[0] = state;
			SRPCSignalClass::Instance().toLog(QString("%1 state = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(_values[0])));
			with_return = true;
			SRPCSignalClass::Instance().toLog(QString("%1 return = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(res)));
			return res;
		}
		catch(const std::exception &)
		{
			return 1;
		}
		catch(...)
		{
			return 1;
		}
	}
	QVariant client_kika_Socket_RPC_SLOT_Object::sendKPI(QVariantList& _values)
	{
		try
		{
			SRPCSignalClass::Instance().toLog(QString("%1 _values = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(_values)));
			QVariantList data = _values.at(0).value<QVariantList>();
			int way = _values.at(1).value<int>();
			int res = app->sendKPI(data, way);
			SRPCSignalClass::Instance().toLog(QString("%1 return = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(res)));
			return res;
		}
		catch(const std::exception &)
		{
			return 1;
		}
		catch(...)
		{
			return 1;
		}
	}
	QVariant client_kika_Socket_RPC_SLOT_Object::subscriberCreate(QVariantList& _values)
	{
		try
		{
			SRPCSignalClass::Instance().toLog(QString("%1 _values = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(_values)));
			int addr = _values.at(0).value<int>();
			int mko = _values.at(1).value<int>();
			int res = app->subscriberCreate(addr, mko);
			SRPCSignalClass::Instance().toLog(QString("%1 return = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(res)));
			return res;
		}
		catch(const std::exception &)
		{
			return 1;
		}
		catch(...)
		{
			return 1;
		}
	}
	QVariant client_kika_Socket_RPC_SLOT_Object::subscriberDelete(QVariantList& _values)
	{
		try
		{
			SRPCSignalClass::Instance().toLog(QString("%1 _values = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(_values)));
			int addr = _values.at(0).value<int>();
			int mko = _values.at(1).value<int>();
			int res = app->subscriberDelete(addr, mko);
			SRPCSignalClass::Instance().toLog(QString("%1 return = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(res)));
			return res;
		}
		catch(const std::exception &)
		{
			return 1;
		}
		catch(...)
		{
			return 1;
		}
	}
	QVariant client_kika_Socket_RPC_SLOT_Object::subscriberExists(QVariantList& _values)
	{
		try
		{
			SRPCSignalClass::Instance().toLog(QString("%1 _values = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(_values)));
			int addr = _values.at(0).value<int>();
			int mko = _values.at(1).value<int>();
			int res = app->subscriberExists(addr, mko);
			SRPCSignalClass::Instance().toLog(QString("%1 return = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(res)));
			return res;
		}
		catch(const std::exception &)
		{
			return 1;
		}
		catch(...)
		{
			return 1;
		}
	}
	QVariant client_kika_Socket_RPC_SLOT_Object::simulatedAbonentSetData(QVariantList& _values)
	{
		try
		{
			SRPCSignalClass::Instance().toLog(QString("%1 _values = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(_values)));
			int mko = _values.at(0).value<int>();
			int addr = _values.at(1).value<int>();
			int saddr = _values.at(2).value<int>();
			int time = _values.at(3).value<int>();
			QVariantList data = _values.at(4).value<QVariantList>();
			int res = app->simulatedAbonentSetData(mko, addr, saddr, time, data);
			SRPCSignalClass::Instance().toLog(QString("%1 return = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(res)));
			return res;
		}
		catch(const std::exception &)
		{
			return 1;
		}
		catch(...)
		{
			return 1;
		}
	}
	QVariant client_kika_Socket_RPC_SLOT_Object::turnOnImca(QVariantList& _values)
	{
		try
		{
			bool res = app->turnOnImca();
			SRPCSignalClass::Instance().toLog(QString("%1 return = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(res)));
			return res;
		}
		catch(const std::exception &)
		{
			return false;
		}
		catch(...)
		{
			return false;
		}
	}
	QVariant client_kika_Socket_RPC_SLOT_Object::turnOffImca(QVariantList& _values)
	{
		try
		{
			bool res = app->turnOffImca();
			SRPCSignalClass::Instance().toLog(QString("%1 return = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(res)));
			return res;
		}
		catch(const std::exception &)
		{
			return false;
		}
		catch(...)
		{
			return false;
		}
	}
	QVariant client_kika_Socket_RPC_SLOT_Object::currentBoardTime(QVariantList& _values)
	{
		try
		{
			SRPCSignalClass::Instance().toLog(QString("%1 _values = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(_values)));
			int stepId = _values.at(0).value<int>();
			QDateTime time = _values.at(1).value<QDateTime>();
			int res = app->currentBoardTime(stepId, time);
			_values[0] = stepId;
			SRPCSignalClass::Instance().toLog(QString("%1 stepId = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(_values[0])));
			_values[1] = time;
			SRPCSignalClass::Instance().toLog(QString("%1 time = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(_values[1])));
			with_return = true;
			SRPCSignalClass::Instance().toLog(QString("%1 return = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(res)));
			return res;
		}
		catch(const std::exception &)
		{
			return 1;
		}
		catch(...)
		{
			return 1;
		}
	}
	QVariant client_kika_Socket_RPC_SLOT_Object::boardTimeState(QVariantList& _values)
	{
		try
		{
			int res = app->boardTimeState();
			SRPCSignalClass::Instance().toLog(QString("%1 return = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(res)));
			return res;
		}
		catch(const std::exception &)
		{
			return 1;
		}
		catch(...)
		{
			return 1;
		}
	}
	QVariant client_kika_Socket_RPC_SLOT_Object::readSubscriberData(QVariantList& _values)
	{
		try
		{
			SRPCSignalClass::Instance().toLog(QString("%1 _values = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(_values)));
			int mko = _values.at(0).value<int>();
			int addr = _values.at(1).value<int>();
			int saddr = _values.at(2).value<int>();
			int wordnum = _values.at(3).value<int>();
			int rw = _values.at(4).value<int>();
			QVariantList data = _values.at(5).value<QVariantList>();
			int res = app->readSubscriberData(mko, addr, saddr, wordnum, rw, data);
			_values[4] = rw;
			SRPCSignalClass::Instance().toLog(QString("%1 rw = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(_values[4])));
			_values[5] = data;
			SRPCSignalClass::Instance().toLog(QString("%1 data = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(_values[5])));
			with_return = true;
			SRPCSignalClass::Instance().toLog(QString("%1 return = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(res)));
			return res;
		}
		catch(const std::exception &)
		{
			return 1;
		}
		catch(...)
		{
			return 1;
		}
	}
	QVariant client_kika_Socket_RPC_SLOT_Object::requestSimulatedSubscribersState(QVariantList& _values)
	{
		try
		{
			SRPCSignalClass::Instance().toLog(QString("%1 _values = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(_values)));
			QVariantList data_a = _values.at(0).value<QVariantList>();
			QVariantList data_m = _values.at(1).value<QVariantList>();
			QVariantList data_s = _values.at(2).value<QVariantList>();
			int res = app->requestSimulatedSubscribersState(data_a, data_m, data_s);
			_values[0] = data_a;
			SRPCSignalClass::Instance().toLog(QString("%1 data_a = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(_values[0])));
			_values[1] = data_m;
			SRPCSignalClass::Instance().toLog(QString("%1 data_m = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(_values[1])));
			_values[2] = data_s;
			SRPCSignalClass::Instance().toLog(QString("%1 data_s = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(_values[2])));
			with_return = true;
			SRPCSignalClass::Instance().toLog(QString("%1 return = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(res)));
			return res;
		}
		catch(const std::exception &)
		{
			return 1;
		}
		catch(...)
		{
			return 1;
		}
	}
	QVariant client_kika_Socket_RPC_SLOT_Object::scriptsInfo(QVariantList& _values)
	{
		try
		{
			SRPCSignalClass::Instance().toLog(QString("%1 _values = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(_values)));
			QVariantList n = _values.at(0).value<QVariantList>();
			QVariantList s = _values.at(1).value<QVariantList>();
			int res = app->scriptsInfo(n, s);
			_values[0] = n;
			SRPCSignalClass::Instance().toLog(QString("%1 n = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(_values[0])));
			_values[1] = s;
			SRPCSignalClass::Instance().toLog(QString("%1 s = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(_values[1])));
			with_return = true;
			SRPCSignalClass::Instance().toLog(QString("%1 return = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(res)));
			return res;
		}
		catch(const std::exception &)
		{
			return 1;
		}
		catch(...)
		{
			return 1;
		}
	}
	QVariant client_kika_Socket_RPC_SLOT_Object::runScript(QVariantList& _values)
	{
		try
		{
			SRPCSignalClass::Instance().toLog(QString("%1 _values = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(_values)));
			QString filename = _values.at(0).value<QString>();
			int res = app->runScript(filename);
			SRPCSignalClass::Instance().toLog(QString("%1 return = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(res)));
			return res;
		}
		catch(const std::exception &)
		{
			return 1;
		}
		catch(...)
		{
			return 1;
		}
	}
	QVariant client_kika_Socket_RPC_SLOT_Object::stopScript(QVariantList& _values)
	{
		try
		{
			int res = app->stopScript();
			SRPCSignalClass::Instance().toLog(QString("%1 return = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(res)));
			return res;
		}
		catch(const std::exception &)
		{
			return 1;
		}
		catch(...)
		{
			return 1;
		}
	}
	QVariant client_kika_Socket_RPC_SLOT_Object::startSimulatedSubscriber(QVariantList& _values)
	{
		try
		{
			SRPCSignalClass::Instance().toLog(QString("%1 _values = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(_values)));
			int addr = _values.at(0).value<int>();
			int res = app->startSimulatedSubscriber(addr);
			SRPCSignalClass::Instance().toLog(QString("%1 return = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(res)));
			return res;
		}
		catch(const std::exception &)
		{
			return 1;
		}
		catch(...)
		{
			return 1;
		}
	}
	QVariant client_kika_Socket_RPC_SLOT_Object::stopSimulatedSubscriber(QVariantList& _values)
	{
		try
		{
			SRPCSignalClass::Instance().toLog(QString("%1 _values = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(_values)));
			int addr = _values.at(0).value<int>();
			int res = app->stopSimulatedSubscriber(addr);
			SRPCSignalClass::Instance().toLog(QString("%1 return = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(res)));
			return res;
		}
		catch(const std::exception &)
		{
			return 1;
		}
		catch(...)
		{
			return 1;
		}
	}
	QVariant client_kika_Socket_RPC_SLOT_Object::copyReport(QVariantList& _values)
	{
		try
		{
			SRPCSignalClass::Instance().toLog(QString("%1 _values = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(_values)));
			QString filename = _values.at(0).value<QString>();
			QDateTime time_start = _values.at(1).value<QDateTime>();
			QDateTime time_stop = _values.at(2).value<QDateTime>();
			QVariantList include_filt = _values.at(3).value<QVariantList>();
			QVariantList exclude_filt = _values.at(4).value<QVariantList>();
			int isJournal = _values.at(5).value<int>();
			int res = app->copyReport(filename, time_start, time_stop, include_filt, exclude_filt, isJournal);
			SRPCSignalClass::Instance().toLog(QString("%1 return = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(res)));
			return res;
		}
		catch(const std::exception &)
		{
			return 1;
		}
		catch(...)
		{
			return 1;
		}
	}
	QVariant client_kika_Socket_RPC_SLOT_Object::getArray(QVariantList& _values)
	{
		try
		{
			SRPCSignalClass::Instance().toLog(QString("%1 _values = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(_values)));
			int time = _values.at(0).value<int>();
			int way = _values.at(1).value<int>();
			int aid = _values.at(2).value<int>();
			QVariantList array = _values.at(3).value<QVariantList>();
			int res = app->getArray(time, way, aid, array);
			_values[3] = array;
			SRPCSignalClass::Instance().toLog(QString("%1 array = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(_values[3])));
			with_return = true;
			SRPCSignalClass::Instance().toLog(QString("%1 return = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(res)));
			return res;
		}
		catch(const std::exception &)
		{
			return 1;
		}
		catch(...)
		{
			return 1;
		}
	}
	QVariant client_kika_Socket_RPC_SLOT_Object::script_finished(QVariantList& _values)
	{
		try
		{
			app->script_finished();
			return 0;
		}
		catch(const std::exception &)
		{
			return 0;
		}
		catch(...)
		{
			return 0;
		}
	}
	QVariant client_kika_Socket_RPC_SLOT_Object::onBoardTimeStep_slot(QVariantList& _values)
	{
		try
		{
			SRPCSignalClass::Instance().toLog(QString("%1 _values = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(_values)));
			int stepId = _values.at(0).value<int>();
			QDateTime time = _values.at(1).value<QDateTime>();
			app->onBoardTimeStep_slot(stepId, time);
			return 0;
		}
		catch(const std::exception &)
		{
			return 0;
		}
		catch(...)
		{
			return 0;
		}
	}
	QVariant client_kika_Socket_RPC_SLOT_Object::onBoardTimeState_slot(QVariantList& _values)
	{
		try
		{
			SRPCSignalClass::Instance().toLog(QString("%1 _values = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(_values)));
			int state = _values.at(0).value<int>();
			app->onBoardTimeState_slot(state);
			return 0;
		}
		catch(const std::exception &)
		{
			return 0;
		}
		catch(...)
		{
			return 0;
		}
	}
	QVariant client_kika_Socket_RPC_SLOT_Object::AbImitatorsListUpdate(QVariantList& _values)
	{
		try
		{
			SRPCSignalClass::Instance().toLog(QString("%1 _values = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(_values)));
			QVariantList ab_list = _values.at(0).value<QVariantList>();
			app->AbImitatorsListUpdate(ab_list);
			return 0;
		}
		catch(const std::exception &)
		{
			return 0;
		}
		catch(...)
		{
			return 0;
		}
	}
	QVariant client_kika_Socket_RPC_SLOT_Object::mkoExchange_slot(QVariantList& _values)
	{
		try
		{
			SRPCSignalClass::Instance().toLog(QString("%1 _values = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(_values)));
			QVariantList _data = _values.at(0).value<QVariantList>();
			app->mkoExchange_slot(_data);
			return 0;
		}
		catch(const std::exception &)
		{
			return 0;
		}
		catch(...)
		{
			return 0;
		}
	}
	QVariant client_kika_Socket_RPC_SLOT_Object::setAttenuationLimit(QVariantList& _values)
	{
		try
		{
			SRPCSignalClass::Instance().toLog(QString("%1 _values = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(_values)));
			int direction = _values.at(0).value<int>();
			double top = _values.at(1).value<double>();
			double bottom = _values.at(2).value<double>();
			int res = app->setAttenuationLimit(direction, top, bottom);
			SRPCSignalClass::Instance().toLog(QString("%1 return = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(res)));
			return res;
		}
		catch(const std::exception &)
		{
			return 1;
		}
		catch(...)
		{
			return 1;
		}
	}
	QVariant client_kika_Socket_RPC_SLOT_Object::setAttenuationSuppression(QVariantList& _values)
	{
		try
		{
			SRPCSignalClass::Instance().toLog(QString("%1 _values = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(_values)));
			int direction = _values.at(0).value<int>();
			int supression = _values.at(1).value<int>();
			int res = app->setAttenuationSuppression(direction, supression);
			SRPCSignalClass::Instance().toLog(QString("%1 return = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(res)));
			return res;
		}
		catch(const std::exception &)
		{
			return 1;
		}
		catch(...)
		{
			return 1;
		}
	}
	QVariant client_kika_Socket_RPC_SLOT_Object::switchAntenna(QVariantList& _values)
	{
		try
		{
			SRPCSignalClass::Instance().toLog(QString("%1 _values = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(_values)));
			int direction = _values.at(0).value<int>();
			QString port = _values.at(1).value<QString>();
			int res = app->switchAntenna(direction, port);
			SRPCSignalClass::Instance().toLog(QString("%1 return = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(res)));
			return res;
		}
		catch(const std::exception &)
		{
			return 1;
		}
		catch(...)
		{
			return 1;
		}
	}
	QVariant client_kika_Socket_RPC_SLOT_Object::requestAttenuationPower(QVariantList& _values)
	{
		try
		{
			SRPCSignalClass::Instance().toLog(QString("%1 _values = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(_values)));
			double bkupiPower = _values.at(0).value<double>();
			double riusPower = _values.at(1).value<double>();
			int res = app->requestAttenuationPower(bkupiPower, riusPower);
			_values[0] = bkupiPower;
			SRPCSignalClass::Instance().toLog(QString("%1 bkupiPower = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(_values[0])));
			_values[1] = riusPower;
			SRPCSignalClass::Instance().toLog(QString("%1 riusPower = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(_values[1])));
			with_return = true;
			SRPCSignalClass::Instance().toLog(QString("%1 return = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(res)));
			return res;
		}
		catch(const std::exception &)
		{
			return 1;
		}
		catch(...)
		{
			return 1;
		}
	}
	QVariant client_kika_Socket_RPC_SLOT_Object::getScript(QVariantList& _values)
	{
		try
		{
			SRPCSignalClass::Instance().toLog(QString("%1 _values = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(_values)));
			QString filename = _values.at(0).value<QString>();
			int res = app->getScript(filename);
			SRPCSignalClass::Instance().toLog(QString("%1 return = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(res)));
			return res;
		}
		catch(const std::exception &)
		{
			return 1;
		}
		catch(...)
		{
			return 1;
		}
	}
	QVariant client_kika_Socket_RPC_SLOT_Object::rcvMsg(QVariantList& _values)
	{
		try
		{
			SRPCSignalClass::Instance().toLog(QString("%1 _values = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(_values)));
			int msgID = _values.at(0).value<int>();
			int res = app->rcvMsg(msgID);
			SRPCSignalClass::Instance().toLog(QString("%1 return = %2").arg(objectName()).arg(RPCSignalClass::QVariantToString(res)));
			return res;
		}
		catch(const std::exception &)
		{
			return 1;
		}
		catch(...)
		{
			return 1;
		}
	}
		///////////////////////////////////////////////////////////////////////
		///////////////////////////////////////////////////////////////////////

