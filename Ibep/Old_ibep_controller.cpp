#include "Old_ibep_controller.h"
#include <bitset>
#include <QStringList>
#include <qfuturewatcher.h>
#include <QtCore>

bool OldIBEPController::setSilence()
{
	QByteArray ba, answer;
	ba.push_back(0x7F);
	ba.push_back(0x28);
	ba.push_back(char(0x00));
	
	if(!execCommand(ba, IbepCommand::ONLY_COMMAND))
		return false;

	wait(100);

	return true;
}

bool OldIBEPController::readTM()
{
	try
	{
		QByteArray ba, answer, header;
		ba.push_back(0x23);
		ba.push_back(0x60);
		ba.push_back(0x03);

		//header
		header.push_back(char(0x3E));

		if(!sendCommand(ba))
			return false;

		if(!readAnswer(answer, header, 8, 1000))
			return false;
		
		if(answer.count() < 8)
			return false;
			/*throw QString("Чтение ТМ: Количество в принятом пакете данных %1 меньше требуемого 8. Принятый массив (%2)")
					.arg(answer.count()).arg(baToStr(answer));*/
		
		QString err_str = "";
		if(answer[0] != char(0x3E))
			err_str += QString("Чтение ТМ: Команда в ответном сообщении 0x%1 не соотвествует требуемому 0x3E\n").arg(unsigned char(answer[0]), 2, 16, QChar('0'));

		if(answer[2] != char(0x60))
			err_str += QString("Чтение ТМ: Адрес в ответном сообщении 0x%1 не соотвествует требуемому 0x60\n").arg(unsigned char(answer[2]), 2, 16, QChar('0'));

		if((answer[3] != char(0x04)) || (answer[4] != char(0x0D)) || (answer[5] != char(0x00)) || (answer[6] != char(0x00)) || (answer[7] != char(0x00)))
			err_str += QString("Чтение ТМ: Контрольные значения ответного сообщения 0x%1 0x%2 0x%3 0x%4 0x05 не соотвествует требуемому 0x04 0x0D 0x00 0x00 0x00\n")
				.arg(unsigned char(answer[3]), 2, 16, QChar('0'))
				.arg(unsigned char(answer[4]), 2, 16, QChar('0'))
				.arg(unsigned char(answer[5]), 2, 16, QChar('0'))
				.arg(unsigned char(answer[6]), 2, 16, QChar('0'))
				.arg(unsigned char(answer[7]), 2, 16, QChar('0'));

		if(!err_str.isEmpty())
			throw err_str;

		unsigned char state_byte = answer[1];
		if(!(state_byte & 0x80) && (state_byte & 0x7F))
		{
			QStringList err_str_list = QStringList() << "авария ПНС"
												   << "отключение АБ"
												   << "заряд АБ"
												   << "авария потребителей"
												   << "разряд АБ"
												   << "пожарная сигнализация"
												   << "охранная сигнализация";

			unsigned char mask = 0x01;
			QString err_str = "";
			for(int i  = 0; i < 7; ++i, mask <<= 1)
			{
				if(state_byte & mask)
					err_str += (err_str.isEmpty() ? "": "\n") + err_str_list[i];
			}
			if(!err_str.isEmpty())
				emit toJournal(err_str);
		}
		return true;
	}
	catch(const QString err)
	{
		toJournal(err);
	}
	return false;
}

bool OldIBEPController::contactorON(const unsigned char num, bool /*with_protection*/)//num 1 - коммутир, 2 - некоммутир, 7 - обе
{
	try
	{
		if((num != 1) && (num != 2) && (num != 7))
			throw QString("Неправильный номер контактора %1 вместо: 1 - ком. БС, 2 - неком. БС, 7 - Обе БС").arg(num);
		
		QByteArray ba, answer;
		ba.push_back(0x60);
		ba.push_back(0x46);
		ba.push_back(0x01);
		ba.push_back(num);

		answer.push_back(0x60);
		answer.push_back(char(0xC6));
		answer.push_back(char(0x00));

		return execCommand(ba, IbepCommand::COMMAND_WITH_FIX_ANSWER, answer);
	}
	catch(const QString err)
	{
		toJournal(err);
	}

	return false;
}

bool OldIBEPController::contactorOFF(const unsigned char num, bool /*with_protection*/)//num 1 - коммутир, 2 - некоммутир, 7 - обе, в старом не используется
{
	try
	{
		if((num != 1) && (num != 2) && (num != 7))
			throw QString("Неправильный номер контактора %1 вместо: 1 - ком. БС, 2 - неком. БС, 7 - Обе БС").arg(num);
		
		QByteArray ba, answer;
		ba.push_back(0x60);
		ba.push_back(0x48);
		ba.push_back(0x01);
		ba.push_back(num);

		answer.push_back(0x60);
		answer.push_back(char(0xC8));
		answer.push_back(char(0x00));

		return execCommand(ba, IbepCommand::COMMAND_WITH_FIX_ANSWER, answer);
	}
	catch(const QString err)
	{
		toJournal(err);
	}
	return false;
}

bool OldIBEPController::allContactorStates(unsigned char& states_byte)
{
	try
	{
		QByteArray ba, answer;
		ba.push_back(0x60);
		ba.push_back(0x41);
		ba.push_back(char(0x00));

		answer.push_back(0x60);
		answer.push_back(char(0xC1));
		answer.push_back(0x04);

		execCommand(ba, IbepCommand::COMMAND_WITH_ANSWER, answer, 7);
		
		if(answer.count() < 7)
			throw QString("Количество в принятом пакете данных %1 меньше требуемого 5. Принятые данные (%2)")
							.arg(answer.count()).arg(baToStr(answer));

		QString err_str = "";
		if(answer[0] != char(0x60))
			err_str += QString("Адрес в ответном сообщении 0x%1 не соотвествует требуемому 0x60\n").arg(unsigned char(answer[0]), 2, 16, QChar('0'));

		if(answer[1] != char(0xC1))
			err_str += QString("Команда в ответном сообщении 0x%1 не соотвествует требуемому 0xC1\n").arg(unsigned char(answer[1]), 2, 16, QChar('0'));

		if(answer[2] != char(0x04))
			err_str += QString("Количество слов в ответном сообщении %1 не соотвествует требуемому 4\n").arg(unsigned char(answer[2]), 0, 10);
		
		if(!err_str.isEmpty())
			throw err_str;

		states_byte = answer[3];
		unsigned char mask = 0x01;
		/*QString tmp_str = "";
		for(int i  = 0; i < 8; ++i, mask <<= 1)
		{
			if(states_byte & mask)
			{
				tmp_str += QString("№%1 ").arg(i + 1);
				if(i == 0)
					tmp_str += "(Коммутируемая БС) ";

				if(i == 1)
					tmp_str += "(Некоммутируемая БС) ";
			}
		}
		if(states_byte)
					toJournal(QString("Опрос состояний контакторов.\nВключены контакторы: %1").arg(tmp_str));*/

		unsigned char on_err = answer[4],  off_err = answer[5];
		mask = 0x01;
		if(on_err || off_err)
		{
			for(int i  = 0; i < 8; ++i, mask <<= 1)
			{
				if(on_err & mask)
					toJournal(QString("Зафиксирована ошибка при включении контактора №%1").arg(i + 1));

				if(off_err & mask)
					toJournal(QString("Зафиксирована ошибка при отключении контактора №%1").arg(i + 1));
			}
		}
		//answer[6];//резерв
		return true;
	}
	catch(const QString err)
	{
		toJournal(err);
	}
	return false;
}

bool OldIBEPController::setU(float new_U)
{
	quint16 u_word = new_U / 0.01;
	QByteArray ba, answer;
	ba.push_back(0x7F);
	ba.push_back(char(0xEB));
	ba.push_back(0x02);
	ba.push_back(char(u_word));
	ba.push_back(char(u_word >> 8));
	
	return execCommand(ba, IbepCommand::ONLY_COMMAND);
}

bool OldIBEPController::setUWithWrite(float /*new_U*/)
{
	return false;
}