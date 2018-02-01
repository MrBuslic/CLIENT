#include "NewIBEPController.h"
#include <bitset>
#include <QStringList>

// Функция подсчета КС в запросах к ИБЭП
bool NewIBEPController::addCRC(QByteArray& ba)
{
	ba.push_back(getCRC(ba.begin() + 3, ba.end()));
	
	return true;
}

quint8 NewIBEPController::getCRC(QByteArray::iterator begin, QByteArray::iterator end)
{
	quint16 res = 0;
	for(auto itr(begin); itr != end; ++itr)
	{
		res += quint8(*itr);
		if(res & 0xFF00)
			res = (res & 0x00FF) + (res >> 8) &0x00FF;
	}
	return quint8(res);
}

bool NewIBEPController::passVerify()
{
	QByteArray ba, answer;
	ba.push_back(0x31);
	ba.push_back(0x2A);
	ba.push_back(char(0x00));

	answer.push_back(0x31);
	answer.push_back(char(0xAA));
	answer.push_back(0x01);
	answer.push_back(char(0x00));

	return execCommand(ba, IbepCommand::COMMAND_WITH_FIX_ANSWER, answer);
}

bool NewIBEPController::readPOVer(quint16& ver)
{
	try
	{
		ver = 0;

		QByteArray ba, answer;
		ba.push_back(0x31);
		ba.push_back(char(0xEE));
		ba.push_back(char(0x00));

		answer.push_back(0x31);
		answer.push_back(0x02);

		execCommand(ba, IbepCommand::COMMAND_WITH_ANSWER, answer, 5);
		
		if(answer.count() != 5)
			throw QString("Количество слов в ответном сообщении %1 не соотвествует требуемому 6").arg(answer.count());

		if(answer[0] != char(0x31))
			throw QString("Адрес в ответном сообщении 0x%1 не соотвествует требуемому 0x31").arg(unsigned char(answer[0]), 2, 16, QChar('0'));

		if(answer[1] != char(0x02))
			throw QString("Команда в ответном сообщении 0x%1 не соотвествует требуемому 0x02").arg(unsigned char(answer[1]), 2, 16, QChar('0'));

		quint8 crc = getCRC(answer.begin() + 3, answer.end() - 1);
		if(answer[4] != char(0x02))
			throw QString("КС в ответном сообщении 0x%1 не соотвествует требуемому 0x%2").arg(unsigned char(answer[4]), 2, 16, QChar('0')).arg(crc, 2, 16, QChar('0'));

		ver = quint16(answer[3]);
	
		return true;
	}
	catch(const QString err)
	{
		toJournal(err);
		return false;
	}
}

bool NewIBEPController::readTM()
{
	try
	{
		QByteArray ba, answer, header;
		ba.push_back(0x31);
		ba.push_back(0x22);
		ba.push_back(char(0x00));

		header.push_back(0x31);
		header.push_back(char(0xA2));
		header.push_back(0x03);

		if(!sendCommand(ba))
			return false;
		
		if(!readAnswer(answer, header))
			return false;
		
		if(answer.count() < 6)
			throw QString("Чтение ТМ: Количество в принятом пакете данных %1 меньше требуемого 6").arg(answer.count());

		if(answer[0] != char(0x31))
			throw QString("Чтение ТМ: Адрес в ответном сообщении 0x%1 не соотвествует требуемому 0x31").arg(answer[0], 2, 16, QChar('0'));

		if(answer[1] != char(0xA2))
			throw QString("Чтение ТМ: Команда в ответном сообщении 0x%1 не соотвествует требуемому 0xA2").arg(answer[1], 2, 16, QChar('0'));

		if(answer[2] != char(0x03))
			throw QString("Чтение ТМ: Количество слов в ответном сообщении %1 не соотвествует требуемому 3").arg(answer[2]);

		char crc = getCRC(answer.begin() + 3, answer.end() - 1);
		if(answer[5] != crc)
			throw QString("Чтение ТМ: КС в ответном сообщении 0x%1 не соотвествует требуемому 0x%2").arg(answer[5], 2, 16, QChar('0')).arg(crc, 2, 16, QChar('0'));

		quint16 err = answer[3] | answer[4];
		if(ALL_ERR & err)
		{
			QString err_str;
			if(err | ONE_DC)
				err_str += "Авария DC/DC";

			if(err | MORE_DC)
				err_str += "Авария 2 и более DC/DC";

			if(err | U_VX_MIN)
				err_str += "Авария Uвх по min";

			if(err | U_VX_MAX)
				err_str += "Авария Uвх по max";

			if(err | CONTACTOR1)
				err_str += "Авария контактора 1";

			if(err | CONTACTOR2)
				err_str += "Авария контактора 2";

			if(err | EM_SHUTDOW)
				err_str += "Аварийное отключение";

			emit toJournal(err_str);
			return false;
			
		}
		return true;
	}
	catch(const QString err)
	{
		toJournal(err);
	}
	return false;
}

bool NewIBEPController::contactorON(const unsigned char num, bool with_protection)//num 1 - не коммутир, 2 - коммутир, 3 - обе
{
	try
	{
		if((num != 1) && (num != 2) && (num != 3))
			throw QString("Неправильный номер контактора %1 вместо: 1 - неком. БС, 2 - ком. БС, 3 - Обе БС").arg(num);
		
		QByteArray ba, answer;
		ba.push_back(0x31);
		ba.push_back(0x17);
		ba.push_back(0x02);
		ba.push_back(with_protection ? num << 4 : num);
		if(!addCRC(ba))
			return false;

		answer.push_back(0x31);
		answer.push_back(char(0x97));
		answer.push_back(0x01);
		answer.push_back(char(0x00));

		return execCommand(ba, IbepCommand::COMMAND_WITH_FIX_ANSWER, answer);
	}
	catch(const QString err)
	{
		toJournal(err);
	}

	return false;
}

bool NewIBEPController::contactorOFF(const unsigned char num, bool with_protection)//num 1 - коммутир, 2 - некоммутир, 3 - обе
{
	try
	{
		if((num != 1) && (num != 2) && (num != 3))
			throw QString("Неправильный номер контактора %1 вместо: 1 - ком. БС, 2 - неком. БС, 3 - Обе БС").arg(num);
		
		QByteArray ba, answer;
		ba.push_back(0x31);
		ba.push_back(0x18);
		ba.push_back(0x02);
		ba.push_back(with_protection ? num << 4 : num);
		if(!addCRC(ba))
			return false;

		answer.push_back(0x31);
		answer.push_back(char(0x98));
		answer.push_back(0x01);
		answer.push_back(char(0x00));

		return execCommand(ba, IbepCommand::COMMAND_WITH_FIX_ANSWER, answer);
	}
	catch(const QString err)
	{
		toJournal(err);
	}
	return false;
}

bool NewIBEPController::allContactorStates(unsigned char& states_byte)
{
	try
	{
		QByteArray ba, answer;
		ba.push_back(0x31);
		ba.push_back(0x12);
		ba.push_back(char(0x00));
		
		answer.push_back(0x31);
		answer.push_back(char(0x92));
		answer.push_back(0x02);

		execCommand(ba, IbepCommand::COMMAND_WITH_ANSWER, answer, 5);
		
		if(answer.count() < 5)
			throw QString("Количество в принятом пакете данных %1 меньше требуемого 5").arg(answer.count());

		if(answer[0] != char(0x31))
			throw QString("Адрес в ответном сообщении 0x%1 не соотвествует требуемому 0x31").arg(unsigned char(answer[0]), 2, 16, QChar('0'));

		if(answer[1] != char(0x92))
			throw QString("Команда в ответном сообщении 0x%1 не соотвествует требуемому 0x92").arg(unsigned char(answer[1]), 2, 16, QChar('0'));

		if(answer[2] != char(0x02))
			throw QString("Количество слов в ответном сообщении %1 не соотвествует требуемому 2").arg(unsigned char(answer[2]));

		char crc = getCRC(answer.begin() + 3, answer.end() - 1);
		if(answer[4] != crc)
			throw QString("КС в ответном сообщении 0x%1 не соотвествует требуемому 0x%2").arg(unsigned char(answer[4]), 2, 16, QChar('0')).arg(crc, 2, 16, QChar('0'));

		states_byte = answer[3];

		return true;
	}
	catch(const QString err)
	{
		toJournal(err);
	}
	return false;
}

bool NewIBEPController::ALL_DC_ON()
{
	QByteArray ba, answer;
	ba.push_back(0x31);
	ba.push_back(0x38);
	ba.push_back(0x02);
	ba.push_back(0x01);
	addCRC(ba);

	answer.push_back(0x31);
	answer.push_back(char(0xB8));
	answer.push_back(0x01);
	answer.push_back(char(0x00));

	return execCommand(ba, IbepCommand::COMMAND_WITH_FIX_ANSWER, answer);
}

bool NewIBEPController::ALL_DC_OFF()
{
	QByteArray ba, answer;
	ba.push_back(0x31);
	ba.push_back(0x39);
	ba.push_back(0x02);
	ba.push_back(0x01);
	addCRC(ba);

	answer.push_back(0x31);
	answer.push_back(char(0xB9));
	answer.push_back(0x01);
	answer.push_back(char(0x00));

	return execCommand(ba, IbepCommand::COMMAND_WITH_FIX_ANSWER, answer);
}

bool NewIBEPController::DC_ADD_LIST()
{
	try
	{
		QByteArray ba, answer;
		ba.push_back(0x31);
		ba.push_back(0x3C);
		ba.push_back(0x02);
		ba.push_back(0x01);
		addCRC(ba);

		answer.push_back(0x31);
		answer.push_back(char(0xBC));
		answer.push_back(0x09);

		converters_list.clear();

		execCommand(ba, IbepCommand::COMMAND_WITH_ANSWER, answer, 12);
		
		if(answer.count() < 12)
			throw QString("Количество в принятом пакете данных %1 меньше требуемого 12").arg(answer.count());

		if(answer[0] != char(0x31))
			throw QString("Адрес в ответном сообщении 0x%1 не соотвествует требуемому 0x31").arg(unsigned char(answer[0]), 2, 16, QChar('0'));

		if(answer[1] != char(0xBC))
			throw QString("Команда в ответном сообщении 0x%1 не соотвествует требуемому 0xBC").arg(unsigned char(answer[1]), 2, 16, QChar('0'));

		if(answer[2] != char(0x09))
			throw QString("Количество слов в ответном сообщении %1 не соотвествует требуемому 9").arg(answer[2]);

		auto begin(answer.begin() + 3);
		char crc = getCRC(begin, answer.end() - 1);
		if(answer[11] != crc)
			throw QString("КС в ответном сообщении 0x%1 не соотвествует требуемому 0x%2").arg(unsigned char(answer[11]), 2, 16, QChar('0')).arg(crc, 2, 16, QChar('0'));
		
		QString str = "Работающие конверторы: ";
		for(auto itr(begin), end(answer.end() - 1); itr != end; ++itr)
		{
			unsigned char byte_num = std::distance(begin, itr);
			std::bitset<8>cur_byte  = *itr;
			for(int i = 0; i < 8; ++i)
			{
				if(cur_byte.at(i))
				{
					unsigned char addr = 0x80 + byte_num * i;
					converters_list.push_back(addr);
					str += QString("%1(%2)").arg(converters_list.count()).arg(addr);
				}
			}
		}
		emit toJournal(str);

		return true;
	}
	catch(const QString err)
	{
		toJournal(err);
	}
	return false;
}

bool NewIBEPController::readSN(unsigned short num, quint32& sn)
{
	try
	{
		if(converters_list.count() <= num)
			throw QString("Отсутствует конвертор с номером %1, максимально допустимый %2").arg(num).arg(converters_list.count());
		
		char conv_addr = converters_list[num];

		QByteArray ba, answer;
		ba.push_back(0x31);
		ba.push_back(0x31);
		ba.push_back(0x03);
		ba.push_back(conv_addr);
		ba.push_back(0x01);
		
		answer.push_back(0x31);
		answer.push_back(char(0xB1));
		answer.push_back(0x07);

		if(!addCRC(ba))
			return false;

		execCommand(ba, IbepCommand::COMMAND_WITH_ANSWER, answer, 10);
		
		if(answer.count() < 10)
			throw QString("Количество в принятом пакете данных %1 меньше требуемого 10").arg(answer.count());

		if(answer[0] != char(0x31))
			throw QString("Адрес в ответном сообщении 0x%1 не соотвествует требуемому 0x31").arg(unsigned char(answer[0]), 2, 16, QChar('0'));

		if(answer[1] != char(0xB1))
			throw QString("Команда в ответном сообщении 0x%1 не соотвествует требуемому 0xB1").arg(unsigned char(answer[1]), 2, 16, QChar('0'));

		if(answer[2] != char(0x07))
			throw QString("Количество слов в ответном сообщении %1 не соотвествует требуемому 7").arg(answer[2]);

		if(answer[3] != conv_addr)
			throw QString("Адрес конвертора 0x%1 не соотвествует запрашиваемому 0x%2").arg(unsigned char(answer[3]), 2, 16, QChar('0')).arg(conv_addr, 2, 16, QChar('0'));

		char crc = getCRC(answer.begin() + 3, answer.end() - 1);
		if(answer[9] != crc)
			throw QString("КС в ответном сообщении 0x%1 не соотвествует требуемому 0x%2").arg(unsigned char(answer[9]), 2, 16, QChar('0')).arg(crc, 2, 16, QChar('0'));

		sn = quint32(answer[4]) | (quint32(answer[5]) << 8) | quint32(answer[6] << 16);

		return true;
	}
	catch(const QString err)
	{
		toJournal(err);
	}
	return false;
}

bool NewIBEPController::checkDCState(unsigned short num)
{
	try
	{
		if(converters_list.count() <= num)
			throw QString("Отсутствует конвертор с номером %1, максимально допустимый %2").arg(num).arg(converters_list.count());
		
		char conv_addr = converters_list[num];

		QByteArray ba, answer;
		ba.push_back(0x31);
		ba.push_back(0x32);
		ba.push_back(0x03);
		ba.push_back(conv_addr);
		ba.push_back(0x01);
		if(!addCRC(ba))
			return false;

		answer.push_back(0x31);
		answer.push_back(char(0xB2));
		answer.push_back(0x15);

		execCommand(ba, IbepCommand::COMMAND_WITH_ANSWER, answer, 18);
		
		if(answer.count() < 18)
			throw QString("Количество в принятом пакете данных %1 меньше требуемого 18").arg(answer.count());

		if(answer[0] != char(0x31))
			throw QString("Адрес в ответном сообщении 0x%1 не соотвествует требуемому 0x31")
						.arg(unsigned char(answer[0]), 2, 16, QChar('0'));

		if(answer[1] != char(0xB2))
			throw QString("Команда в ответном сообщении 0x%1 не соотвествует требуемому 0xB1")
							.arg(unsigned char(answer[1]), 2, 16, QChar('0'));

		if(answer[2] != char(0x15))
			throw QString("Количество слов в ответном сообщении %1 не соотвествует требуемому 7").arg(answer[2]);

		if(answer[3] != conv_addr)
			throw QString("Адрес конвертора 0x%1 не соотвествует запрашиваемому 0x%2")
							.arg(unsigned char(answer[3]), 2, 16, QChar('0'))
							.arg(unsigned char(conv_addr), 2, 16, QChar('0'));

		char crc = getCRC(answer.begin() + 3, answer.end() - 1);
		if(answer[17] != crc)
			throw QString("КС в ответном сообщении 0x%1 не соотвествует требуемому 0x%2")
						.arg(unsigned char(answer[17]), 2, 16, QChar('0'))
						.arg(unsigned char(crc), 2, 16, QChar('0'));

		float Uin =		(quint16(answer[4])		| (quint16(answer[5]) << 8))	* 0.1;
		float Uout =	(quint16(answer[6])		| (quint16(answer[7]) << 8))	* 0.01;
		float Iout =	(quint16(answer[8])		| (quint16(answer[9]) << 8))	* 0.01;
		float Pout =	(quint16(answer[10])	| quint16(answer[11]) << 8);
		float T1 =		(quint16(answer[12])	| (quint16(answer[13]) << 8))	* 0.01;
		float T2 =		(quint16(answer[14])	| (quint16(answer[15]) << 8))	* 0.01;

		QString str_tm = QString("Uвх = %1В; Uвых = %2В; Iвых = %3А; Pвых = %4Вт; Т1 = %5К; Т1 = %6К;")
								.arg(Uin).arg(Uout).arg(Iout).arg(Pout).arg(T1).arg(T2);

		toJournal(str_tm);

		QStringList state_str_list = QStringList() << "дистанционное включение"
												   << "дистанционно выключен"
												   << "авария по min Uin"
												   << "авария по max Uin"
												   << "авария по min Uout"
												   << "авария по max Uout"
												   << "авария по max Iout"
												   << "авария по температуре";
		unsigned char state_byte = answer[16];
		if(state_byte)
		{
			unsigned char mask = 0x01;
			QString str = "";
			for(int i = 0; i < 8; ++i, mask <<= 1)
				if(state_byte & mask)
					str += state_str_list[i] + (str.isEmpty() ? "" : "\n");
		
			if(!str.isEmpty())
				toJournal(str);
		}
		return true;
	}
	catch(const QString err)
	{
		toJournal(err);
	}
	return false;
}

bool NewIBEPController::DC_ON(unsigned char num)
{
	try
	{
		if(converters_list.count() <= num)
			throw QString("Отсутствует конвертор с номером %1, максимально допустимый %2").arg(num).arg(converters_list.count());
		
		char conv_addr = converters_list[num];

		QByteArray ba, answer;
		ba.push_back(0x31);
		ba.push_back(0x3A);
		ba.push_back(0x03);
		ba.push_back(conv_addr);
		ba.push_back(0x01);
		if(!addCRC(ba))
			return false;

		answer.push_back(0x31);
		answer.push_back(char(0xBA));
		answer.push_back(0x01);
		answer.push_back(char(0x00));
		
		return execCommand(ba, IbepCommand::COMMAND_WITH_FIX_ANSWER, answer);
	}
	catch(const QString err)
	{
		toJournal(err);
	}
	return false;
}

bool NewIBEPController::DC_OFF(unsigned char num)
{
	try
	{
		if(converters_list.count() <= num)
			throw QString("Отсутствует конвертор с номером %1, максимально допустимый %2").arg(num).arg(converters_list.count());
		
		char conv_addr = converters_list[num];

		QByteArray ba, answer;
		ba.push_back(0x31);
		ba.push_back(0x3B);
		ba.push_back(0x03);
		ba.push_back(conv_addr);
		ba.push_back(0x01);

		if(!addCRC(ba))
			return false;

		answer.push_back(0x31);
		answer.push_back(char(0xBB));
		answer.push_back(0x01);
		answer.push_back(char(0x00));

		return execCommand(ba, IbepCommand::COMMAND_WITH_FIX_ANSWER, answer);
	}
	catch(const QString err)
	{
		toJournal(err);
	}
	return false;
}


bool NewIBEPController::setU(float new_U)
{
	quint16 u_word = new_U / 0.01;
	QByteArray ba, answer;
	ba.push_back(0x31);
	ba.push_back(0x34);
	ba.push_back(0x04);
	ba.push_back(0x01);
	ba.push_back(char(u_word));
	ba.push_back(char(u_word >> 8));

	if(!addCRC(ba))
		return false;

	answer.push_back(0x31);
	answer.push_back(char(0xB4));
	answer.push_back(0x01);
	answer.push_back(char(0x00));

	return execCommand(ba, IbepCommand::COMMAND_WITH_FIX_ANSWER, answer);
}

bool NewIBEPController::setUWithWrite(float new_U)
{
	quint16 u_word = new_U / 0.01;
	QByteArray ba, answer;
	ba.push_back(0x31);
	ba.push_back(0x35);
	ba.push_back(0x04);
	ba.push_back(0x01);
	ba.push_back(char(u_word));
	ba.push_back(char(u_word >> 8));
	if(!addCRC(ba))
		return false;

	answer.push_back(0x31);
	answer.push_back(char(0xB5));
	answer.push_back(0x01);
	answer.push_back(char(0x00));

	return execCommand(ba, IbepCommand::COMMAND_WITH_FIX_ANSWER, answer);
}