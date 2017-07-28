#include "AppServer.h"
#include "additional_thread/itc_object.h"
#include "logs/logs_model.h"
#include "client_kika_socket_rpc.h"

QDateTime ClientKika::cur_utc = QDateTime();
int ClientKika::bv_ind = 0;
int ClientKika::script_running = -1;
QString ClientKika::script_filename = "";
bool ClientKika::bv_counter_on = false;
bool ClientKika::bv_signal = true;
bool ClientKika::mko_signal = true;

ClientKika::ClientKika(QObject *parent): QObject(parent), mko_lines()
{
	QSettings sett("Cometa", "СПО МКПА МЦА");
	QString ip_str = sett.value("client_kika_ip", "").toString();
	int slot_port = sett.value("client_kika_slot_port", 20030).toInt();
	int signal_port = sett.value("client_kika_signal_port", 20031).toInt();
	Socket_RPC_SLOT_Thread* rpc_slot_srv = new Socket_RPC_SLOT_Thread;
	rpc_slot_srv->set_app(this);
	rpc_slot_srv->set_params(ip_str, slot_port);
	rpc_slot_srv->start();
	Socket_RPC_SIGNAL_Thread* rpc_signal_srv = new Socket_RPC_SIGNAL_Thread;
	rpc_signal_srv->set_app(this);
	rpc_signal_srv->set_params(ip_str, signal_port);
	rpc_signal_srv->start();

   	QObject::connect(&ITCObject::Instance(), SIGNAL(updateBVandUTC(int, QDateTime)), this, SLOT(onBoardTimeStep_slot(int, QDateTime)));
	QObject::connect(&ITCObject::Instance(), SIGNAL(updateBVState(int)), this, SLOT(onBoardTimeState_slot(int)));
	QObject::connect(&ITCObject::Instance(), SIGNAL(logsFromMonitor(QVariantList)), this, SLOT(mkoExchange_slot(QVariantList)));
	QObject::connect(&ITCObject::Instance(), SIGNAL(showInputDialog(QString, QVariant *)), this, SLOT(showInputDialogSlot(QString, QVariant *)), Qt::BlockingQueuedConnection);
	QObject::connect(&ITCObject::Instance(), SIGNAL(showDialog(QString, QVariantList, int, int, int */*, QVariantList**/)), 
					this, SLOT(showDialogSlot(QString, QVariantList, int, int, int */*, QVariantList**/)), Qt::BlockingQueuedConnection);
	QObject::connect(&ITCObject::Instance(), SIGNAL(AbImitatorsListUpdate(QVariantList)), this, SLOT(AbImitatorsListUpdate(QVariantList)));
	QObject::connect(&ITCObject::Instance(), SIGNAL(newPUPS(int)), this, SIGNAL(code732(int)));
	


	QObject::connect(&CallerInstance::Instance(), SIGNAL( onBoardTimeState(bool)), this, SIGNAL( onBoardTimeState(bool)), Qt::DirectConnection);
	QObject::connect(&CallerInstance::Instance(), SIGNAL( currentScript(QString)), this, SIGNAL( currentScript(QString)), Qt::DirectConnection);
	QObject::connect(&CallerInstance::Instance(), SIGNAL(scripts(QVariantList, QVariantList)), this, SIGNAL(scripts(QVariantList, QVariantList)), Qt::DirectConnection);

	QObject::connect(&ITCObject::Instance(), SIGNAL(sendIUKP_SIGNAL(QString, int)), this, SIGNAL(sendCtrl(QString, int)));
}

ClientKika::~ClientKika()
{
	QObject::disconnect(&CallerInstance::Instance(), SIGNAL( onBoardTimeState(bool)), this, SIGNAL( onBoardTimeState(bool)));
	QObject::disconnect(&CallerInstance::Instance(), SIGNAL( currentScript(QString)), this, SIGNAL( currentScript(QString)));

}


int ClientKika::operabilityTest(int& state)
{
	if (!ITCObject::Instance().get_client_started())
	{
		state = 2;
		return 0;
	}
	LOGSMODEL::Instance().addProtocol("Выполняется функция \"Контроль работоспособности\" по запросу СПО КИ142");
	state = ITCObject::Instance().get_bkupi_on() ? 0 : 1;
	return 0;
}

int ClientKika::sendKPI(const QVariantList data, int way)
{
	LOGSMODEL::Instance().addProtocol("Выполняется функция \"Принять КПИ\" по запросу СПО КИ142");
	QVariantList params;
	QVariantList tmp_data = data;
	if (data.isEmpty())
		return 2;
	QString data_str = "[";
	for (int i = 0; i < data.count(); ++i)
		data_str += QString("%1, ").arg(data.at(i).toUInt());
	data_str.chop(2);
	data_str += "]";
	if (ITCObject::Instance().execCommand(QString("ВЫДАТЬ_СК(%1, %2)").arg(data_str).arg((way ? "\"ВЧ\"" : "\"МКО\"")), params) != 0)
		return 2;

	return 0;
}



int ClientKika::subscriberCreate(int addr, int mko)
{	QVariantList params;
	LOGSMODEL::Instance().addProtocol("Выполняется функция \"Создать абонента\" по запросу СПО КИ142");
	int tmp = subscriberExists(addr, mko);
	if (tmp != 0)
		return tmp;
	if(ITCObject::Instance().execCommand(QString("ПОДКЛЮЧИТЬ_ИМИТ_АБ(%1, %2);").arg(mko).arg(addr), params).toInt() == 0)
		return 0;
	else
		return 3; 
}
int ClientKika::subscriberDelete(int addr, int mko) 
{	QVariantList params;
	LOGSMODEL::Instance().addProtocol("Выполняется функция \"Удалить абонента\" по запросу СПО КИ142");
	int tmp = subscriberExists(addr, mko);
	if (tmp == 0)
		return 1;
	if (tmp == 2)
		return 2;
	if(ITCObject::Instance().execCommand(QString("ОТКЛЮЧИТЬ_ИМИТ_АБ(%1, %2);").arg(mko).arg(addr), params).toInt() == 0) 
		return 0;
	else
		return 3;
}

int ClientKika::subscriberExists(int addr, int mko)
{ 
	LOGSMODEL::Instance().addProtocol("Выполняется функция \"Проверить наличие абонента\" по запросу СПО КИ142");
	QVariantList params;
	ITCObject::Instance().execCommand(QString("ОБНАРУЖИТЬ_АБ(%1,%2,\"РЕЗ\");").arg(mko).arg(addr), params);
	return params.at(2).toInt();
}


int ClientKika::simulatedAbonentSetData(int mko, int addr, int saddr, int time, const QVariantList data)
{ 
	LOGSMODEL::Instance().addProtocol("Выполняется функция \"Передать данные для абонента\" по запросу СПО КИ142");
	QVariantList params;
	int tmp = subscriberExists(addr, mko); 
	if (tmp == 2)
		return 1;
	if (tmp == 0)
		return 2;
	if ( data.isEmpty() || (data.count() > 32))
		return 3;
	mko_lines[addr] = mko;
	QString tmp_data_str = "[";
	int i;
	for (i = 0; i<data.count()-1; i++)
		tmp_data_str += QString("%1,").arg(data.at(i).toInt());
	tmp_data_str += QString("%1]").arg(data.at(i).toInt());
	if (ITCObject::Instance().execCommand(QString("ЗАДАТЬ_ДАННЫЕ_ИМИТ_АБ_БВ(%1,%2,%3,%4,%5);").arg(mko).arg(addr).arg(saddr).arg(tmp_data_str).arg(time), params).toInt() == 0)
		return 0;
	else
		return 3;
}
	
bool ClientKika::turnOnImca()
{ 
	LOGSMODEL::Instance().addProtocol("Выполняется функция \"Запуск ИМЦА\" по запросу СПО КИ142");
	ITCObject::Instance().set_bkupi_on(true);
	//return 0;
	QVariantList params;
	if(ITCObject::Instance().execCommand(QString("ВКЛЮЧИТЬ_ИБП();"), params).toInt() != 0)
		return 1;
	//if(ITCObject::Instance().execCommand(QString("ПОДАТЬ_БС_БКУПИ([\"ВСЕ\"]);"), params).toInt() != 0)
	//	return 1;
	//if (ITCObject::Instance().execCommand(QString("ЧТЕНИЕ_СОСТОЯНИЯ_ПИТАНИЯ(\"aaa\")"), params) != 0)
	//	return 1;
	//if (params.at(0).toList().at(8).toDouble() < 2.0)
	//	return 1;
	//if(ITCObject::Instance().execCommand(QString("МКПА_ОУ();"), params).toInt() != 0)
	//	return 1;
	return 0;		
}

bool ClientKika::turnOffImca()
{ 
	LOGSMODEL::Instance().addProtocol("Выполняется функция \"Выключить ИМЦА\" по запросу СПО КИ142");
	ITCObject::Instance().set_bkupi_on(false);
	//return 0;
	QVariantList params;
	if(ITCObject::Instance().execCommand(QString("СНЯТЬ_БС_БКУПИ([\"ВСЕ\"]);"), params).toInt() != 0)
		return 1;
	if(ITCObject::Instance().execCommand(QString("ОТКЛ_ИБП();"), params).toInt() != 0)
		return 1;
	//if(ITCObject::Instance().execCommand(QString("МКПА_КШ();"), params).toInt() != 0)
	//	return 1;
	bv_counter_on = false;
	return 0;	
}


int ClientKika::currentBoardTime(int &step_Id, QDateTime  &time)
{ 
	LOGSMODEL::Instance().addProtocol("Выполняется функция \"Запрос бортового времени\" по запросу СПО КИ142");
	mutex.lock();
	time = cur_utc;
	step_Id = bv_ind;
	mutex.unlock();
	return 0;
}
int  ClientKika::boardTimeState()
{ 
	LOGSMODEL::Instance().addProtocol("Выполняется функция \"Запрос состояния счетчика бортового времени\" по запросу СПО КИ142");
	return bv_counter_on ? 1 : 0; 
}
	
int ClientKika::readSubscriberData(int mko, int addr, int saddr, int wordnum, int &rw, QVariantList &data)
{ 
	LOGSMODEL::Instance().addProtocol("Выполняется функция \"Запрос данных от абонента\" по запросу СПО КИ142");
	QVariantList params;
	if(ITCObject::Instance().execCommand(QString("УСТАНОВИТЬ_ОБМЕН_МКО(%1);").arg(mko), params).toInt() != 0)
		return 1;

	if (ITCObject::Instance().get_bkupi_on())
	{
		if(ITCObject::Instance().execCommand(QString("ЧТ_АБ(%1, %2, %3);").arg(addr).arg(saddr).arg(wordnum), params).toInt() != 0)
			return 1;
	}
	else
	{
		if(ITCObject::Instance().execCommand(QString("ЧТЕНИЕ_АБ_НЕП(%1, %2, %3);").arg(addr).arg(saddr).arg(wordnum), params).toInt() != 0)
			return 1;
	}
	mko_os = ITCObject::Instance().getProperty("ОС").toInt();
	rw = mko_os;
	mko_data = ITCObject::Instance().getProperty("МКО_БУФЕР").toList();
	data = mko_data;
	return 0;

}
	
	
int ClientKika::requestSimulatedSubscribersState(QVariantList &data_a, QVariantList &data_m, QVariantList &data_s)
{ 
	LOGSMODEL::Instance().addProtocol("Выполняется функция \"Запрос данных об имитации\" по запросу СПО КИ142");
	return 0;
	ab_data = ITCObject::Instance().getProperty("ИМИТАТОРЫ_АБ").toList();
	formSubscribersList(ab_data, data_a, data_m, data_s);
	return 0;
}

void ClientKika::formSubscribersList(QVariantList ab_list, QVariantList& data_a, QVariantList& data_m, QVariantList& data_s)
{
	data_a.clear();
	data_s.clear();
	for(QVariantList::iterator itr = ab_list.begin(); itr != ab_list.end(); ++itr)

	{
		data_a << itr->toList().at(0);
		data_m << itr->toList().at(1);
		data_s << itr->toList().at(2);

	}

}

void ClientKika::AbImitatorsListUpdate(QVariantList	ab_list)
{
	QVariantList a_list;
	QVariantList m_list;
	QVariantList s_list;
	formSubscribersList(ab_list, a_list, m_list, s_list);
	emit simulatedSubscribersState(a_list, m_list, s_list);
}
	

void ClientKika::scripts_emit()
{
	QVariantList n;
	QVariantList s;
	if (scriptsInfo(n, s) == 0)
		CallerInstance::Instance().scripts_slot(n, s);
}

int ClientKika::scriptsInfo(QVariantList &n, QVariantList &s)
{
	LOGSMODEL::Instance().addProtocol("Выполняется функция \"Запрос данных о циклограммах\" по запросу СПО КИ142");
	auto qsProcList =ITCObject::Instance().getProcessList();
		QVariantList dest;
		std::transform(qsProcList.begin(), qsProcList.end(), std::back_inserter(dest),
		[=](const QString& src)
	{
		return QVariant(src);
	}
	);
	if (dest.isEmpty())
		return 1;

	n.swap(dest);
	int ind = 0;

	for(int i=0; i<=n.count()-1; i++)
		{
			s.push_back(false);
			if (n[i] == script_filename)
				ind = i;
		}

	if (script_running == 1)
		s[ind] = true;

	return 0;

}

int ClientKika::runScript(QString fileName)
{ 
	LOGSMODEL::Instance().addProtocol("Выполняется функция \"Запуск циклограммы\" по запросу СПО КИ142");
	if (script_running == 1)
		return 1;
	if (fileName == "")
		return 3;
	ITCObject::Instance().setCurrentThreadMode(ExecParams::AM);
	ITCObject::Instance().set_ki142_process(true);
	script_filename = fileName;
	QString f_name = (fileName.contains(":")) ? fileName : QString("%1/%2").arg(QCoreApplication::applicationDirPath()).arg(fileName); 
	QMap<QString, QStringList> errors_map;
	instruments::fullFileCheck(f_name, QFileInfo(f_name).absolutePath(), QStringList(), errors_map);
	QMetaObject::invokeMethod(&ITCObject::Instance(), "hideWaitingImage");
		//Qt::ConnectionType::DirectConnection);
	if(errors_map.count()!= 0)
	{
		LOGSMODEL::Instance().addProtocol(QString("Невозможно выполнение файла %1\nСинтаксические ошибки:").arg(f_name));
		for(auto itr(errors_map.begin()), end(errors_map.end()); itr != end; ++itr)
		{
			foreach(const QString& err, itr.value())
			{
				LOGSMODEL::Instance().addProtocol(QString("%1 %2").arg(itr.key()).arg(err));
				if (err.contains("невозможно открыть файл"))
					return 3;
			}
		}
		
		return 2;
	}
	else
	{
		if (script_running == -1)
		{
			QObject::connect(ITCObject::Instance().getAutoExecThread().getEvaluator(),	SIGNAL(execFinishAM(bool)), this, SLOT(script_finished()));
		}
		LOGSMODEL::Instance().addProtocol(QString("Начато выполнение файла %1").arg(f_name));
		ITCObject::Instance().setEvalParam(Evaluator::DEBUG, false);
		ITCObject::Instance().evalFile(f_name);
		script_running = 1;
		CallerInstance::Instance().currentScript_slot(script_filename);
		scripts_emit();
	}
	return 0;
}

int ClientKika::stopScript()
{ 
	LOGSMODEL::Instance().addProtocol("Выполняется функция \"Останов циклограммы\" по запросу СПО КИ142");
	if (script_running != 1)
		return 0;
	ITCObject::Instance().getAutoExecThread().getEvaluator()->stopEvaluate();
	return 0;
}

int ClientKika::startSimulatedSubscriber(int addr) 
{
	LOGSMODEL::Instance().addProtocol("Выполняется функция \"Запуск имитации\" по запросу СПО КИ142");
	QVariantList params;
	if(ITCObject::Instance().execCommand(QString("ЗАПУСТИТЬ_ИМИТ_АБ(%1, %2);").arg(mko_lines[addr]).arg(addr), params).toInt() != 0)
		return 1;
	else
		return 0;
}

int ClientKika::stopSimulatedSubscriber(int addr)
{ 
	LOGSMODEL::Instance().addProtocol("Выполняется функция \"Останов имитации\" по запросу СПО КИ142");
	QVariantList params;
	if(ITCObject::Instance().execCommand(QString("ОЧИСТИТЬ_ИМИТ_АБ(%1, %2);").arg(mko_lines[addr]).arg(addr), params).toInt() != 0)
		return 1;
	else
		return 0;
}

int ClientKika::copyReport(const QString filename, QDateTime time_start, QDateTime time_stop, QVariantList include_filt, QVariantList exclude_filt, int isJournal)
{	
		ClientOptions op;
		LOGSMODEL::Instance().addProtocol("Выполняется функция \"Запрос отчета\" по запросу СПО КИ142");
		LOGSMODEL::Instance().addProtocol(QString("Передано имя файла %1").arg(filename));

		if(QFile::exists ( filename ))
		{
			QFile::remove ( filename );
		}
		QString tmpname;
		tmpname = op.getPath(ClientOptions::LOGS);
	if(isJournal==1)
	 {
		tmpname +="/"+LOGSMODEL::Instance().getLogFileName();
	 }
	else if(isJournal==0)
	 {
		tmpname +="/"+ LOGSMODEL::Instance().getProtFileName(); 	
	 }
	else
	 {
		 return 1;
	 }
	
	if(QFile::copy(tmpname,filename))
		return 0;
	else
		return 2;
	
}


int ClientKika::getArray(int time, int way, int aid, QVariantList &_array)
{ 
	QVariantList params;
	LOGSMODEL::Instance().addProtocol("Выполняется функция \"Запрос массива\" по запросу СПО КИ142");
	QString bv_string = QTime::fromString("00:00:00", "hh:mm:ss").addSecs(4*time).toString("hh:mm:ss");
	if (way == 0)
	{
		if(ITCObject::Instance().execCommand(QString("ЧТЕНИЕ_МАССИВА_МКО_СД (\"%1\", \"M%2\", \"ЗНАЧ\");").arg(bv_string).arg(aid), params).toInt() != 0)
			return 1;
		_array = params.at(2).toList();
	}
	if (way == 1)
	{
		if(ITCObject::Instance().execCommand(QString("ЧТЕНИЕ_МАССИВА_УФК_СД (\"%1\", \"M%2\", \"ЗНАЧ\");").arg(bv_string).arg(aid), params).toInt() != 0)
			return 1;
		_array = params.at(2).toList();
	}
	if (way == 2)
	{
		if(ITCObject::Instance().execCommand(QString("ЧТЕНИЕ_МАССИВА_ВЧ_СД (\"%1\", \"M%2\", \"ЗНАЧ\");").arg(bv_string).arg(aid), params).toInt() != 0)
			return 1;
		_array = params.at(2).toList();
	}
	return 0;
}

void ClientKika::script_finished()
{
	if (script_running == 1)
	{
		script_running = 0;
		ITCObject::Instance().set_ki142_process(false);
		CallerInstance::Instance().currentScript_slot("");
		scripts_emit();
	}
}

void ClientKika::onBoardTimeStep_slot(int stepId, QDateTime _time)
{
	cur_utc = _time;
	bv_ind = stepId;
	qDebug() << _time.time();
	if (!bv_counter_on)
		onBoardTimeState_slot(1);
	if (bv_signal)
		emit onBoardTimeStep(stepId, _time);

}

void ClientKika::onBoardTimeState_slot(int _state)
{
	bv_counter_on = (_state==1);
	if (bv_signal)
		CallerInstance::Instance().onBoardTimeState_slot(bv_counter_on);
}


void ClientKika::showInputDialogSlot(QString context, QVariant* res)
{
	QString tmp;
	tmp = "";
	emit showInputDialog(context, tmp);
	*res = QVariant(tmp);
	if (tmp != "")
		ITCObject::Instance().writeRes(tmp);
}

void ClientKika::showDialogSlot(QString context, QVariantList buttonList, int defaultValue, int timeout, int * res, QVariantList * cb_states)
{
	int tmp;
	tmp = -1;
	QVariantList local_cb_states(*cb_states);
	emit showDialog(context, buttonList, defaultValue, timeout, tmp, local_cb_states);
	*res = tmp;
	if (tmp != -1) { // TODO: а если всё-таки -1? Не упадёт ли evaluator::chooseVal на вытаскивании cb_states?
		//ITCObject::Instance().writeRes(tmp/*QVariantList() << tmp << QVariant(cb_states)*/);
		ITCObject::Instance().writeRes(QVariantList() << tmp << QVariant(local_cb_states));
		*cb_states = local_cb_states;
	}
}


void ClientKika::mkoExchange_slot(QVariantList _data)
{
	if (mko_signal)
	{
		QVariantList tmp_data;
		for (QVariantList::iterator itr = _data.begin(); itr != _data.end(); ++itr)
		{
			QVariantList tmp_exchange;
			QVariantList& tmp = itr->toList();
			if (tmp.at(0) != ClientMessage::msgMkoMessage)
				continue;
			tmp_exchange << tmp.at(6);//timestamp
			tmp_exchange << tmp.at(7);//mko
			tmp_exchange << tmp.at(8);//line
			tmp_exchange << tmp.at(1);//direction
			tmp_exchange << tmp.at(9);//cwd
			tmp_exchange << (tmp.at(10).toInt()!=0xFF) << tmp.at(10);//swd
			tmp_exchange << tmp.at(5);//data
			tmp_exchange << tmp.at(11);//errors
			tmp_data << QVariant(tmp_exchange);
		}
		if (!tmp_data.isEmpty())
			emit mkoExchange(tmp_data);
	}
}


int ClientKika::setAttenuationLimit(int direction, double top, double bottom)
{
	QVariantList params;
	QString dir;
	if ( direction == 1)
		dir = "БКУПИ_РИУС";
	else
	if (direction == 0)
		dir = "РИУС_БКУПИ";
	else
		return 1;
	
	LOGSMODEL::Instance().addProtocol("Выполняется функция \"Задать диапазон аттенюации\" по запросу СПО КИ142");
	
		//if(ITCObject::Instance().execCommand(QString("УСТ_ПРЕД_МОЩ (\"%1\", \"%2\", \"%3\");").arg(dir).arg(top).arg(bottom), params).toInt() == 0)
		//	return 0;
	
	ITCObject::Instance().urgentEval(QString("УСТ_ПРЕД_МОЩ (\"%1\", \"%2\", \"%3\");").arg(dir).arg(top).arg(bottom));
	return 0;
	return 1;
}

int ClientKika::setAttenuationSuppression(int direction, int supression)
{
	QVariantList params;
	QString dir;
	if ( direction == 1)
		dir = "БКУПИ_РИУС";
	else
	if (direction == 0)
		dir = "РИУС_БКУПИ";
	else
		return 1;
	
	LOGSMODEL::Instance().addProtocol("Выполняется функция \"Задать ослабление аттенюатора\" по запросу СПО КИ142");
	
	//if(ITCObject::Instance().execCommand(QString("УСТ_АТТЕН_ОСЛ  (\"%1\", \"%2\");").arg(dir).arg(supression), params).toInt() == 0)
	//	return 0;
	ITCObject::Instance().urgentEval(QString("УСТ_АТТЕН_ОСЛ(\"%1\", \"%2\");").arg(dir).arg(supression));
	return 0;
	return 1;
}

int ClientKika::switchAntenna(int direction, QString port)
{
	QVariantList params;
	QString dir;
	if ( direction == 1)
		dir = "БКУПИ_РИУС";
	else
	if (direction == 0)
		dir = "РИУС_БКУПИ";
	else
		return 1;
	
	LOGSMODEL::Instance().addProtocol("Выполняется функция \"Задать коммутацию\" по запросу СПО КИ142");
	

		//if(ITCObject::Instance().execCommand(QString("ПОДКЛ_АТТЕН_ВХОД(\"%1\", \"%2\");").arg(dir).arg(port), params).toInt() == 0)
		//	return 0;
		
	ITCObject::Instance().urgentEval(QString("ПОДКЛ_АТТЕН_ВХОД(\"%1\", \"%2\");").arg(dir).arg(port));
	return 0;
	return 2;
}

int ClientKika::requestAttenuationPower(double &bkupiPower, double &riusPower)
{
	
	QVariantList params;
	QVariantList params2;

	LOGSMODEL::Instance().addProtocol("Выполняется функция \"Измерить мощность аттенюатора\" по запросу СПО КИ142");
	
	if((ITCObject::Instance().execCommand(QString("ИЗМЕР_МОЩ_МВИ (\"%1\", \"ЗНАЧ\");").arg("БКУПИ_РИУС"), params).toInt() ==0)
	&& (ITCObject::Instance().execCommand(QString("ИЗМЕР_МОЩ_МВИ (\"%1\",\"ЗНАЧ\");").arg("РИУС_БКУПИ"), params2).toInt() ==0) )
	{
		bkupiPower = params.at(1).toDouble();
		riusPower = params2.at(1).toDouble();
		return 0;
	 }
	else
		return 1;
}

int ClientKika::getScript(QString filename)
{
	scripts_emit();
	return 0;
}

int ClientKika::rcvMsg(int msgID)
{
	LOGSMODEL::Instance().addProtocol(QString("Получено сообщение от ИУКП: %1.").arg(msgID));
	ITCObject::Instance().set_IUKP_msg(msgID);
	return 0;
}