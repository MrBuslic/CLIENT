#ifndef BITSTRVAL_H
#define BITSTRVAL_H

#include <QtCore>

/**
 *!\class BitStrVal
 *	\brief Объект хранящий информацию о расшифровке битов слова
 */
class BitStrVal
{
public:
	///Конструктор класса BitStrVal
	BitStrVal(int st_bit = 0, QString bit_name = "") : bit(st_bit), count(1), name(bit_name) {}
	/**
	*	\brief Выдает сообщение, соответствующее номеру бита
	*	\param bit_val - номер бита
	*	\return Сообщение
	*/
	QString getStrVal(int bit_val)
	{
		if(count)
		{
			QString str = vals.value(bit_val);
			if(str.isEmpty())
				str = "Нет описания";

			return QString("%1 = %2(%3)").arg(name.isEmpty() ? "отсутствует название ОК" : name).arg(bit_val).arg(str);
		}
		return "";
	}
	/**
	*	\brief Задает значение бита слова
	*	\param bit_val - номер бита
	*	\param str - сообщение
	*/
	void setVal(int bit_val, QString str)
	{
		int tmp_size = QString::number(bit_val,2).count();
		if(count < tmp_size)
			count = tmp_size;
		vals.insert(bit_val,str);
	}
	/**
	*	\brief Возвращает количество используемых бит
	*	\return Количество используемых бит
	*/
	int getBitsCount(){return count;}
	/**
	*	\brief Возвращает номер стартового бита
	*	\return Номер стартового бита
	*/
	int getStartBitNum(){return bit;}
	/**
	*	\brief Задает номер стартового бита слова
	*	\param start_bit - Номер стартового бита
	*/
	void setStartBitNum(int start_bit){bit = start_bit;}
	/**
	*	\brief Выдает обозначение битов
	*	\return Обозначение битов
	*/
	QString getName(){return name;}
private:
	///Обозначение битов
	QString name;
	///Номер стартового бита
	int bit;
	///Количество занимаемых бит
	int count;
	///Список сообщений
	QMap<int, QString> vals;
};
typedef QVector<QVector<QVector<QVector<BitStrVal> > > > DecodeX4Vector;

#endif // BITSTRVAL_H