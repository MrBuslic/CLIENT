#include "AppServer.h"
#include "additional_thread/itc_object.h"
#include "additional_thread\itc_object.h"

ClientKika::ClientKika(QObject *parent): QObject(parent)
{
   	QObject::connect(&ITCObject::Instance(), SIGNAL(updateBVandUTC(int, QDateTime)), this, SIGNAL(onBoardTimeStep(int, QDateTime)));
}


//ОНО живое?!
int ClientKika::operabilityTest()
{
	return (ITCObject::Instance().get_bkupi_on() ? 0 : 1);
}

	//ЭТО ВСЕ ДЛЯ ТЕБЯЯЯЯЯЯЯЯЯЯЯЯЯЯ!!!!!!!!!!
int ClientKika::sendKPI(const QVariantList data)
{ //для тебяяя моря и океаны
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
	
	int tmp = subscriberExists(addr, mko);
	if (tmp != 0)
		return tmp;
	if(ITCObject::Instance().execCommand(QString("ПОДКЛЮЧИТЬ_ИМИТ_АБ(%1, %2);").arg(mko).arg(addr), params).toInt() == 0)
		return 0;
	else
		return 3; //а может и нет...
}
int ClientKika::subscriberDelete(int addr, int mko) 
{	QVariantList params;
		
	int tmp = subscriberExists(addr, mko);
	if (tmp == 0)
		return 1;
	if (tmp == 2)
		return 2;
	if(ITCObject::Instance().execCommand(QString("ОТКЛЮЧИТЬ_ИМИТ_АБ(%1, %2);").arg(mko).arg(addr), params).toInt() == 0) //с легким хлопком его не станет.
		return 0;
	else
		return 3; //хотя нет, он еще дергается...
}

//шерше, как говорится, абонента. уверен у ребят есть способ, найти это несчастное существо
int ClientKika::subscriberExists(int addr, int mko)
{ 
	QVariant aaa;
	QVariantList params;
	ITCObject::Instance().execCommand(QString("ОБНАРУЖИТЬ_АБ(%1,%2,\"aaa\");").arg(mko).arg(addr), params);
	return params.at(2).toInt();
}


	//с этой функцией стоит подождать, ибо олег должен внести параметр ВРЕМЕНИ в данные абонента
int ClientKika::simulatedAbonentSetData(int mko, int addr, int saddr, int time, const QVariantList data)
{ 
	QVariantList params;
	int tmp = subscriberExists(addr, mko);
	if (tmp == 2)
		return 1;
	if (tmp == 0)
		return 2;
	if ( data.isEmpty() || (data.count() > 32))
		return 3;
	QString tmp_data_str = "[";
	for (int i = 0; i<data.count(); i++)
		tmp_data_str += QString("%1,").arg(data.at(i).toInt());
	if (ITCObject::Instance().execCommand(QString("ЗАДАТЬ_ДАННЫЕ_ИМИТ_АБ(%1,%2,%3,%4,%5);").arg(mko).arg(addr).arg(saddr).arg(tmp_data_str).arg(time), params).toInt() == 0)
		return 0;
	else
		return 3;
}
	
	// Ану, жалкие крысы, по местам да в путь!
bool ClientKika::turnOnImca()
{ 
	QVariantList params;
	if(ITCObject::Instance().execCommand(QString("ВКЛЮЧИТЬ_ИБП();"), params).toInt() != 0)
		return 1;
	if(ITCObject::Instance().execCommand(QString("ПОДАТЬ_БС_БКУПИ([ВСЕ]);"), params).toInt() != 0)
		return 1;
	return 0;		
}

	//отбой, животные
bool ClientKika::turnOffImca()
{ 
	QVariantList params;
	if(ITCObject::Instance().execCommand(QString("СНЯТЬ_БС_БКУПИ([ВСЕ]);"), params).toInt() != 0)
		return 1;
	if(ITCObject::Instance().execCommand(QString("ВЫКЛЮЧИТЬ_ИБП();"), params).toInt() != 0)
		return 1;
	return 0;	
}


int ClientKika::currentBoardTime(QDateTime  &time)
	{ 
		mutex.lock();
		time = cur_utc;
		mutex.unlock();
		return 0;
	}
int  ClientKika::boardTimeState()
	{ return 1; }
	
int ClientKika::readSubscriberData(int mko, int addr, int saddr, int wordnum, int &rw, QVariantList &data)
{ 
	//читать от сих и до сих и возвращать 0!
	return 0;

}
	
	
int ClientKika::requestSimulatedSubscribersState(QVariantList &data)
	{ 
		//есть такая маза, как AB_FULL_MAP ab_imitators.
		//перевести её в вариантлист и выдать строем.
		return 0;
	}
	
	
	
QString ClientKika::isScriptRunning()
{
	
	return 0;

}

int ClientKika::runScript(QString filename)
	{ 
	//запуск циклограммы происходит в 
	//Оператор запуска проверки циклограммы СПО БУ
	//выбрать его CIKLOGRAMMA_KONTROL_impl(QString IMYA, QString SHAGI)

		return 0;
	}

int ClientKika::stopScript()
	{ 
		//ну туту все просто, вроде как
		//Оператор остановки проверки циклограммы СПО БУ
		//CIKLOGRAMMA_SBROS_BV_impl
		return 0;
	}

int ClientKika::startSimulatedSubscriber(int addr) 
	{
		QVariantList params;
		if(ITCObject::Instance().execCommand(QString("ЗАПУСТИТЬ_ИМИТ_АБ(%1, %2);").arg(/*mko*/1).arg(addr), params).toInt() != 0)
			return 1;
		else
			return 0;
	}

int ClientKika::stopSimulatedSubscriber(int addr)
	{ 
		QVariantList params;
		if(ITCObject::Instance().execCommand(QString("ОЧИСТИТЬ_ИМИТ_АБ(%1, %2);").arg(/*mko*/1).arg(addr), params).toInt() != 0)
			return 1;
		else
			return 0;
	}

int ClientKika::setCallPars(const QVariantList pars)
	{ 
		//Вот тебе список, мол, ты бери да исполняй!
		return 0;

	}

int ClientKika::getCallPars(QVariantList &pars)
	{ 
		//Какой такой список? Вот этот!
		return 0;
	}

int ClientKika::copyReport(QString &filename)
{	
	try
	{
	filename  = LOGSMODEL::Instance().getLogFileName();
	return 0;
	}
	catch(std::exception exp) 
	{
		return 1;
	}
}


int ClientKika::getArray(int time, int way, int aid, QVariantList &array)
{ 
	return 0;
}

void ClientKika::UpdCurrentTime(int a, QDateTime &time)
{
	ClientKika::mutex.lock();
	ClientKika::cur_utc = time;
	ClientKika::mutex.unlock();
}