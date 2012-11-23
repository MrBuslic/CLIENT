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
	/**
	*	\brief Конструктор класса BitStrVal
	*	\param st_bit - номер стартового бита
	*	\param bit_name - расшифровка
	*/
	BitStrVal(int st_bit = 0, QString bit_name = "", QString description = "") : bit(st_bit), count(1), name(bit_name), desc(description) {}
	/**
	*	\brief Выдает сообщение, соответствующее номеру бита
	*	\param bit_val - номер бита
	*	\return Сообщение
	*/
	QString getStrVal(int bit_val)
	{
		return (count ? vals.value(bit_val) : "");
	}
	/**
	*	\brief Задает значение бита слова
	*	\param bit_val - номер бита
	*	\param str - сообщение
	*/
	void setVal(int bit_val, QString str)
	{
		int tmp_size = QString::number(bit_val, 2).count();
		if(count < tmp_size)
			count = tmp_size;
		vals.insert(bit_val,str);
	}
	/**
	*	\brief Возвращает количество используемых бит
	*	\return Количество используемых бит
	*/
	int getBitsCount()
	{
		return count;
	}
	/**
	*	\brief Возвращает номер стартового бита
	*	\return Номер стартового бита
	*/
	int getStartBitNum()
	{
		return bit;
	}
	/**
	*	\brief Задает номер стартового бита слова
	*	\param start_bit - Номер стартового бита
	*/
	void setStartBitNum(int start_bit)
	{
		bit = start_bit;
	}
	/**
	*	\brief Выдает обозначение битов
	*	\return Обозначение битов
	*/
	QString getName()
	{
		return name;
	}
	QString getDesc()
	{
		return desc;
	}
private:
	QString desc;
	///Обозначение битов
	QString name;
	///Номер стартового бита
	int bit;
	///Количество занимаемых бит
	int count;
	///Список сообщений
	QMap<int, QString> vals;
};
///Тип четырехмерный(адрес, подадрес, номер слова, номер байта) список объектов с информацией о расшифровке битов слова
typedef QVector<QVector<QVector<QVector<BitStrVal> > > > DecodeX4Vector;

#endif // BITSTRVAL_H