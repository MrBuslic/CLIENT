#include "Old_UIController.h"
#include <qsettings.h>
#include <qcoreapplication.h>


bool OldUIController::addCRC(QByteArray& ba)
{
	quint16 sum = 0;
	for(auto itr(ba.begin()), end(ba.end()); itr != end; ++itr)
		  sum += *itr;
	
	ba.append(QString("%1").arg((quint8)(sum % 0x100), 2, 16, QChar('0')));
	ba.push_back(0x0D);//символ окончания команды

	return true;
}

quint8 OldUIController::getCRC(const QByteArray& ba)
{
	quint16 sum = 0;
	for(auto itr(ba.begin()), end(ba.end()); itr != end; ++itr)
		  sum += *itr;
	
	return (quint8)(sum % 0x100);
}

QByteArray OldUIController::request(quint8 adr, bool& ok)
{
	QByteArray command, answer;
	try
	{
		command.append(QString("#%1").arg(adr, 2, 10, QChar('0')));
		addCRC(command);
		if(!sendCommand(command))
			throw QString("Ошибка отправки команды запроса тока/напряжения");

		if(!readAnswer(answer, ">", 11))
			throw QString("Ошибка получения данных тока/напряжения от Амперметра/Вольтметра");

		/*if(answer.count() !=  6)
			throw QString("Количество слов в ответном сообщении(Запрос %1) %2 не соотвествует требуемому 6")
							.arg(adr ? "Тока" : "Напряжения").arg(answer.count());*/

		//answer.chop(1);
		quint8 val = quint8(QString(answer.right(2)).toUInt(0, 16));
		answer.chop(2);
		quint8 et = getCRC(answer);

		if(val != et)
			throw QString("Ошибка не соответствие контрольной суммы с полученной сообщении");
		
		ok = true;
	}
	catch(const QString& err)
	{
		emit toJournal(err);
		ok = false;
	}
	return answer;
}

void OldUIController::controlI(const QByteArray& ba)
{
	float f_val = getValFromString(ba);
	float et_delta = (getIDelta() * cur_I);
	float real_delta = abs(cur_I - f_val);
	if(abs(real_delta) > et_delta)// если изменение силы тока более чем на 2%
	{
		mtx.lock();
		cur_I = f_val;
		mtx.unlock();

		//toJournal(QString("U = %1В, I = %2А, P = %3Вт").arg(cur_U).arg(cur_I).arg(cur_U * cur_I));
	}
}

void OldUIController::controlU(const QByteArray& ba, bool need_show_err)
{
	float f_val = getValFromString(ba);

	float fkorr = getUKorr();

	float U_Val = (f_val > fkorr) ? f_val - fkorr : f_val;

	mtx.lock();
	cur_U = U_Val;
	mtx.unlock();
	if(need_show_err)
	{
		if (U_Val > getUmax())
			emit avar(QString("Значение напряжения %1В выше допустимого предела %2В(Ток. %3А)").arg(U_Val).arg(getUmax()).arg(cur_I));

		if(U_Val < getUmin())
			emit avar(QString("Значение напряжения %1В ниже допустимого предела %2В(Ток. %3А)").arg(U_Val).arg(getUmin()).arg(cur_I));
	}
}

void OldUIController::getCurrentData(float& U, float& I, float& P)
{
	mtx.lock();
	U = cur_U;
	I = cur_I;
	P = I * U;
	mtx.unlock();
}

float OldUIController::getValFromString(QByteArray ba)
{
	QRegExp rx(">([+,-]?\\d{2,10}\\.\\d{1,5})");
	if(rx.indexIn(ba) == -1)
		return 0;

	QString str_val = rx.cap(1);
	bool low_zero = (str_val.at(0) == '-');
	if((str_val.at(0) == '+') || low_zero)
		str_val.remove(0, 1);

	float f_val = str_val.toFloat() * (low_zero ? -1 : 1);
	return 	low_zero ? f_val : f_val + 0.001;
}