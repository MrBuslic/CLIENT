#include "AppServer.h"
#include "additional_thread/itc_object.h"
#include "additional_thread\itc_object.h"
#include "logs\logs_model.h"

QDateTime ClientKika::cur_utc = QDateTime();
int ClientKika::bv_ind = 0;
int ClientKika::script_running = -1;
QString ClientKika::script_filename = "";
bool ClientKika::bv_counter_on = false;
bool ClientKika::bv_signal = true;
bool ClientKika::mko_signal = true;

ClientKika::ClientKika(QObject *parent): QObject(parent), mko_lines()
{
   	QObject::connect(&ITCObject::Instance(), SIGNAL(updateBVandUTC(int, QDateTime)), this, SLOT(onBoardTimeStep_slot(int, QDateTime)));
	QObject::connect(&ITCObject::Instance(), SIGNAL(updateBVState(int)), this, SLOT(onBoardTimeState_slot(int)));
	QObject::connect(&ITCObject::Instance(), SIGNAL(logsFromMonitor(QVariantList)), this, SLOT(mkoExchange_slot(QVariantList)));
}


int ClientKika::operabilityTest()
{
	return 0;
	LOGSMODEL::Instance().addProtocol("Выполняется функция \"Контроль работоспособности\" по запросу СПО КИ142");
	QVariantList params;
	
	if (ITCObject::Instance().execCommand(QString("ЧТЕНИЕ_СОСТОЯНИЯ_ПИТАНИЯ(\"СОСТ\")"), params) != 0)
		return 2;
	return ((params.at(0).toList().at(8).toDouble() > 2.0) ? 0 : 1);
}

int ClientKika::sendKPI(const QVariantList data)
{
	LOGSMODEL::Instance().addProtocol("Выполняется функция \"Принять КПИ\" по запросу СПО КИ142");
	QVariantList params;
	int res = 0;
	QVariantList tmp_data = data;
	if (data.isEmpty())
		return 2;
	if (ITCObject::Instance().execCommand(QString("КОНТРОЛЬ_КПИ2(\"КС\", %2)").arg(data.front().toUInt()), params) != 0)
		return 2;
	tmp_data.pop_front();
	for (int i =0; i < tmp_data.count(); i++)
		if (ITCObject::Instance().execCommand(QString("КОНТРОЛЬ_КПИ2(\"ИС\", %2)").arg(tmp_data[i].toUInt()), params) != 0)
			return 2;

	return res;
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
	//int tmp = subscriberExists(addr, mko);
	//if (tmp == 0)
		//return 1;
	//if (tmp == 2)
		//return 2;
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
	int i=params.at(2).toInt();
	return i;
}


int ClientKika::simulatedAbonentSetData(int mko, int addr, int saddr, int time, const QVariantList data)
{ 
	LOGSMODEL::Instance().addProtocol("Выполняется функция \"Передать данные для абонента\" по запросу СПО КИ142");
	QVariantList params;
	//int tmp = subscriberExists(addr, mko); 
	//if (tmp == 2)
	//	return 1;
	//if (tmp == 0)
	//	return 2;
	if ( data.isEmpty() || (data.count() > 32))
		return 3;
	mko_lines[addr] = mko;
	QString tmp_data_str = "[";
	int i;
	for (i = 0; i<data.count()-1; i++)
		tmp_data_str += QString("%1,").arg(data.at(i).toInt());
	tmp_data_str += QString("%1]").arg(data.at(i).toInt());
	if (ITCObject::Instance().execCommand(QString("ЗАДАТЬ_ДАННЫЕ_ИМИТ_АБ(%1,%2,%3,%4,%5);").arg(mko).arg(addr).arg(saddr).arg(tmp_data_str).arg(time), params).toInt() == 0)
		return 0;
	else
		return 3;
}
	
bool ClientKika::turnOnImca()
{ 
	LOGSMODEL::Instance().addProtocol("Выполняется функция \"Запуск ИМЦА\" по запросу СПО КИ142");
	QVariantList params;
	if(ITCObject::Instance().execCommand(QString("ВКЛЮЧИТЬ_ИБП();"), params).toInt() != 0)
		return 1;
	if(ITCObject::Instance().execCommand(QString("ПОДАТЬ_БС_БКУПИ([\"ВСЕ\"]);"), params).toInt() != 0)
		return 1;
	if (ITCObject::Instance().execCommand(QString("ЧТЕНИЕ_СОСТОЯНИЯ_ПИТАНИЯ(\"aaa\")"), params) != 0)
		return 1;
	if (params.at(0).toList().at(8).toDouble() < 2.0)
		return 1;
	if(ITCObject::Instance().execCommand(QString("МКПА_ОУ();"), params).toInt() != 0)
		return 1;
	bv_counter_on = true;
	return 0;		
}

bool ClientKika::turnOffImca()
{ 
	LOGSMODEL::Instance().addProtocol("Выполняется функция \"Выключить ИМЦА\" по запросу СПО КИ142");

	QVariantList params;
	if(ITCObject::Instance().execCommand(QString("СНЯТЬ_БС_БКУПИ([\"ВСЕ\"]);"), params).toInt() != 0)
		return 1;
	if(ITCObject::Instance().execCommand(QString("ВЫКЛЮЧИТЬ_ИБП();"), params).toInt() != 0)
		return 1;
	if(ITCObject::Instance().execCommand(QString("МКПА_КШ();"), params).toInt() != 0)
		return 1;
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
	return 1; 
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
	
	
int ClientKika::requestSimulatedSubscribersState(QVariantList &data_a, QVariantList &data_s)
{ 
	data_a.clear();
	data_s.clear();
	LOGSMODEL::Instance().addProtocol("Выполняется функция \"Запрос данных об имитации\" по запросу СПО КИ142");
	ab_data = ITCObject::Instance().getProperty("ИМИТАТОРЫ_АБ").toList();
	for(QVariantList::iterator itr = ab_data.begin(); itr != ab_data.end(); ++itr)
	{
		data_a << itr->toList().at(0);
		data_s << itr->toList().at(1);
	}
	
	return 0;
}
	
	
	
QString ClientKika::isScriptRunning()
{
	LOGSMODEL::Instance().addProtocol("Выполняется функция \"Запрос данных о циклограммах\" по запросу СПО КИ142");
	if (script_running != 1)
		return "";
	else
		return script_filename;

}

int ClientKika::runScript(QString fileName)
{ 
	if (script_running == -1)
	{
		QObject::connect(ITCObject::Instance().getAutoExecThread().getEvaluator(),	SIGNAL(execFinishAM(bool)), this, SLOT(script_finished()));
	}

	LOGSMODEL::Instance().addProtocol("Выполняется функция \"Запуск циклограммы\" по запросу СПО КИ142");
	if (script_running == 1)
		return 1;
	ITCObject::Instance().setCurrentThreadMode(ExecParams::AM);
	ITCObject::Instance().set_ki142_process(true);
	script_filename = fileName;
	QString f_name = (fileName.contains(":")) ? fileName : QString("%1/%2").arg(QCoreApplication::applicationDirPath()).arg(fileName); 
	QStringList err_list = instruments::checkFile(f_name);
	if(err_list.count()!= 0)
	{
		LOGSMODEL::Instance().addProtocol(QString("Невозможно выполнение файла %1\nСинтаксические ошибки:").arg(f_name));
		for(int j = 0; j < err_list.count(); j++)
			LOGSMODEL::Instance().addProtocol(QString("%1 %2").arg(f_name).arg(err_list[j]));
		if (err_list.at(0).contains("невозможно открыть файл"))
			return 3;
		return 2;
	}
	else
	{
		LOGSMODEL::Instance().addProtocol(QString("Начато выполнение файла %1").arg(f_name));
		ITCObject::Instance().setEvalParam(Evaluator::DEBUG, false);
		ITCObject::Instance().evalFile(f_name);
		script_running = 1;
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

int ClientKika::setCallPars(const QVariantList pars)
{ 
	LOGSMODEL::Instance().addProtocol("Выполняется функция \"Передать перечень вызовов\" по запросу СПО КИ142");
	if (pars.count() != 2)
		return 1;
	bv_signal = (pars.at(0).toInt()!=0);
	mko_signal = (pars.at(1).toInt()!=0);
	return 0;

}

int ClientKika::getCallPars(QVariantList &pars)
{ 
	LOGSMODEL::Instance().addProtocol("Выполняется функция \"Запрос перечня вызовов\" по запросу СПО КИ142");
	pars.clear();
	pars << (bv_signal ? 1 : 0);
	pars << (mko_signal ? 1 : 0);
	return 0;
}

int ClientKika::copyReport(const QString filename, QDateTime time_start, QDateTime time_stop, QVariantList include_filt, QVariantList exclude_filt, int isJournal)
{	
		ClientOptions* op;
		//Товарищ! Не жалей прошлого! Руби сплеча, дабы на пустом построить новое!
		if(QFile::exists ( filename ))
		{
			QFile::remove ( filename );
		}
		//Действуй же!
		LOGSMODEL::Instance().addProtocol("Выполняется функция \"Запрос отчета\" по запросу СПО КИ142");
		QString tmpname;
		//Узнай главное:
		//Куда идти!
		tmpname = op->getPath(ClientOptions::LOGS);
	if(isJournal==1)
	{
		// - Кого найти!
		tmpname +="/"+LOGSMODEL::Instance().getLogFileName();
	}
	else if(isJournal==0)
	{
		// - Кого найти!
		tmpname +="/"+ LOGSMODEL::Instance().getProtFileName(); 	
	}
	else
	{
		//Не найдешь - возвращайся!
		return 1;
	}
		// - Что там с ним делать!
		try
		{
		
			if(QFile::copy(tmpname,filename))
				return 0;
			else
			return 2;
		}
		
		//Коли слаб будешь духом, так и бросай всё!
		catch(std::exception &exp) 
		{
			return 2;
		}
	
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
	}
}

void ClientKika::onBoardTimeStep_slot(int stepId, QDateTime _time)
{
	cur_utc = _time;
	bv_ind = stepId;
	qDebug() << _time.time();
	if (bv_signal)
		emit onBoardTimeStep(stepId, _time);
}

void ClientKika::onBoardTimeState_slot(int _state)
{
	bv_counter_on = (_state==1);
	if (bv_signal)
		emit onBoardTimeState(bv_counter_on);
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
			tmp_exchange << tmp.at(6);//timestamp
			tmp_exchange << tmp.at(7);//mko
			tmp_exchange << tmp.at(8);//line
			tmp_exchange << tmp.at(1);//direction
			tmp_exchange << tmp.at(6);//mko
			tmp_exchange << tmp.at(9);//cwd
			tmp_exchange << (tmp.at(10).toInt()!=0xFF) << tmp.at(10);//swd
			tmp_exchange << tmp.at(5);//data
			tmp_exchange << tmp.at(11);//errors
			tmp_data << QVariant(tmp_exchange);
		}
		emit mkoExchange(tmp_data);
	}
}