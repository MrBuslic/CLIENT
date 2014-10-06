#include "AppServer.h"
#include "additional_thread/itc_object.h"


//ОНО живое?!
int ClientKika::operabilityTest()
	{
		//ITCObject::Instance().evalProgram("МКПА_КШ(1);");
		/*
		double NAPRYAZHENIE;
		if(tmp2.IZMERENIE_NAPRYAZHENIYA_IBP(NAPRYAZHENIE))
			return 0; //ОЖИЛООООО!
		else
			return 1; //покойся с миром
			*/
		return 0;
	}

	//ЭТО ВСЕ ДЛЯ ТЕБЯЯЯЯЯЯЯЯЯЯЯЯЯЯ!!!!!!!!!!
int ClientKika::sendKPI(const QVariantList data)
	{ //для тебяяя моря и океаны
		int res = 0;
		QVariantList tmp_data = data;
		if (data.isEmpty())
			return 2;
		if (ITCObject::Instance().execCommand(QString("КОНТРОЛЬ_КПИ2(\"КС\", %2)").arg(data.front().toUInt()), QVariantList()) != 0)
			return 2;
		tmp_data.pop_front();
		for (int i =0; i < tmp_data.count(); i++)
			if (ITCObject::Instance().execCommand(QString("КОНТРОЛЬ_КПИ2(\"ИС\", %2)").arg(tmp_data[i].toUInt()), QVariantList()) != 0)
				return 2;

		return res;
	}



int ClientKika::subscriberCreate(int addr, int mko)
{	QVariantList params;
	
	if(/*!subscriberExists(addr, mko) && */(ITCObject::Instance().execCommand(QString("ПОДКЛЮЧИТЬ_ИМИТ_АБ(%1, %2);").arg(mko).arg(addr), params).toInt() == 0))
		return 0;
	else
		return -1; //а может и нет...
}
int ClientKika::subscriberDelete(int addr, int mko) 
{	QVariantList params;
		
	if(/*!subscriberExists(addr, mko) && */(ITCObject::Instance().execCommand(QString("ОТКЛЮЧИТЬ_ИМИТ_АБ(%1, %2);").arg(mko).arg(addr), params).toInt() == 0)) //с легким хлопком его не станет.
		return 0;
	else
		return -1; //хотя нет, он еще дергается...
}

//шерше, как говорится, абонента. уверен у ребят есть способ, найти это несчастное существо
int ClientKika::subscriberExists(int addr, int mko)
{ 
	QVariant mas;
	
	QVariant aaa;
	QVariantList params;
	if(ITCObject::Instance().execCommand(QString("ИМЯ_ОК([15],\"aaa\");"), params)==0)
	{
	 /*if(tmp.PROVERIT_IMIT_AB(kmo, addr))
	  {	return 1; }
	 else
	  {return 0;}*/
	  QString tmp = params.at(1).toList().at(0).toString();
	return 0;}
	else 
		return -1;
	}


	//с этой функцией стоит подождать, ибо олег должен внести параметр ВРЕМЕНИ в данные абонента
int ClientKika::simulatedAbonentSetData(int mko, int addr, int saddr, int time, const QVariantList data)
	{ 
		//tmp1.ZADAT_DANNYE_IMIT_AB(mko, addr, saddr, data/*THE TIIIIME*/);
		return 0;
	}
	
	// Ану, жалкие крысы, по местам да в путь!
bool ClientKika::turnOnImca()
	{ 
	if(ClientKika::operabilityTest()) //есть ли попутный ветер
			{
				//включаем имца 
				//если включен, то
				//Открыть паруса!
				return 0; // 
			}
		else
			{
				return 1; //Якорь забыли поднять! 
			}

		
	}

	//отбой, животные
bool ClientKika::turnOffImca()
		{ 
		  if(ClientKika::operabilityTest()==2) //никого нет на горизонте, и штиль вокруг?
			{
				//выбрубаем имца 
				//Спустить паруса!
				return 0; // 
			}
		else
			{
				return 1; //Земляяяяяяяя! 
			}
		}


int ClientKika::currentBoardTime(QDateTime  &time)
	{ 
		//тут, значит, берем и спрашиваем, как пройти в библиотеку!
		//хлорным платочком не дышать!
		//updateTime функция вызывает при каждом сигнале полученном от монитора
		//там я формирую строку которую выводи клиент ан панельки справа
		//если надо заведи переменную и напиши функцию по которой будешь получать это время
		//в файле status_group.h есть класс BVPanel
		//
		return 404;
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
	 //если я правильно понял,то тут кашерно зайдет 
		//ZAPUSTIT_IMIT_AB_impl(int MKO, int ADR)
		return 0;
	}

int ClientKika::stopSimulatedSubscriber(int addr)
	{ 


		// пихаем, значит, туда вот такую дурынду
		//ZADAT_PAUZA_IMIT_AB_impl(int MKO, int ADR, int PAUZA)
		//ну а как еще?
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
{	QVariantList params;
	filename  = LOGSMODEL::Instance().getLogFileName();
	
	//тут, судя по всему, нужно узнать имя файла журнала
	// вот такая LOGSMODEL::Instance().getLogFileName()
	//хреновина в помощь
 	return 0;
}


int ClientKika::getArray(int time, int way, int aid, QVariantList &array)
{ 
	return 0;
}