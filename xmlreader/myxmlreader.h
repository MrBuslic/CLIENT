#ifndef MYXMLREADER_H
#define MYXMLREADER_H
#include <QXmlStreamReader>
#include <QTreeWidget>
#include "../tmp/modcompar.h"
#include <loki/Singleton.h>
#include <boost/noncopyable.hpp>

/**
 *!\class BitStrVal
 *	\brief Объект хранящий информацию о расшифровке битов слова
 */
class BitStrVal
{
public:
	///Конструктор класса BitStrVal
	BitStrVal(int st_bit = 0, QString bit_name = "") : bit(st_bit), count(0), name(bit_name) {}
	/**
	*	\brief Выдает сообщение, соответствующее номеру бита
	*	\param bit_val - номер бита
	*	\return Сообщение
	*/
	QString getStrVal(int bit_val);
	/**
	*	\brief Задает значение бита слова
	*	\param bit_val - номер бита
	*	\param str - сообщение
	*/
	void setVal(int bit_val, QString str);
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


class MyXMLReader;

typedef Loki::SingletonHolder<MyXMLReader, Loki::CreateUsingNew> XMLReader;
typedef QVector<QVector<QVector<QVector<BitStrVal> > > > DecodeX4Vector;

/**
 *!\class MyXMLReader
 *	\brief Синтаксический анализатор
 *
 *	Считывается XML документ со списком директив и их параметров
 */
class MyXMLReader:public boost::noncopyable
{
public:
	friend struct Loki::CreateUsingNew<MyXMLReader>;
	///Конструктор класса MyXMLReader
    MyXMLReader();
	~MyXMLReader(){};
	/**
	*	\brief Функция формирования сообщения об ошибках
	*	\return Строку с информацией об ошибках
	*/
    QString errorString() const;
	/**
	*	\brief Функция открытия XML документа
	*	\param fileName - имя файла
	*	\param err_str - строка ошибок
	*	\return Результат успешности открытия документа.
	*/
	bool openFile(QString fileName, QString& err_str);
	/**
	*	\brief Возврат списка модулей
	*	\return Список модулей
	*/
    QList<Module*> getModules();
	/**
	*	\brief Возвращает таблицу соотвествия имен команд и их заголовков
	*	\return Таблицу соотвествия имен команд и их заголовков
	*/
	QMap<QString, QString> getCommands();
	/**
	*	\brief Проверка XML - файла на синтаксические ошибки
	*	\param fileName - имя файла
	*	\param err_str - строка ошибок
	*	\return Таблицу соотвествия имен команд и их заголовков
	*/
	bool xmlValidate(QString fileName, QString& err_str);
private:
	///Таблица соотвествия имен команд и их заголовков
	QMap<QString,QString> com_map;
	///Список модулей
	QList<Module*> modules;
	/**
	*	\brief Функция чтения документа
	*	\param device - указатель на устройство ввода-вывода(файл)
	*	\return Реультат успешности чтения документа
	*/
	bool read(QIODevice *device);
	/**
	*	\brief Чтение данных документа
	*/
    void readXML();
	/**
	*	\brief Чтение данных модуля
	*	\param parent - указатель на текущий модуль
	*/
    void readModule(Module* parent);
	/**
	*	\brief Чтение данных команды
	*	\param parent - указатель на текущую команду
	*/
    void readCommand(Command* parent);
	/**
	*	\brief Чтение параметра команды
	*	\param parent - указатель на текущий параметр
	*	\param typeName - тип параметра (параметр команды или элемент матрицы параметра)
	*/
    void readParam(com_param* parent, QString typeName);
	/**
	*	\brief Чтение данных параметра команды
	*	\param parent - указатель на текущий параметр команды
	*	\param name - имя текщего элемента
	*/
	void readParamData(com_param* param, QString _name);
	/**
	*	\brief Чтение маски параметра команды
	*	\param parent - указатель на текущий параметр команды
	*	\param name - имя текщего элемента
	*/
	void readParamMask(com_param* param, QString _name);
	///Синтаксический анализатор
    QXmlStreamReader xml;
};

/**
 *!\class IndicatorsReader
 *	\brief Синтаксический анализатор
 *
 *	Считывается XML документ со списком индикаторов(счетчиков наработки и т.д.)
 */
class IndicatorsReader
{
public:
	///Конструктор класса IndicatorsReader
	IndicatorsReader(){}
	/**
	*	\brief Выдает список индикаторов(счетчиков наработки и т.д.)
	*	\param device - указатель на устройство ввода-вывода(файл)
	*	\return Реультат успешности чтения документа
	*/
	QMap<QString,QStringList> getIndicators(){return indicators;}
	/**
	*	\brief Функция чтения документа
	*	\param device - указатель на устройство ввода-вывода(файл)
	*	\return Реультат успешности чтения документа
	*/
	bool read(QString fileName);
private:
	///Список индикаторов(счетчиков наработки и т.д.)
	QMap<QString,QStringList> indicators;
	///Синтаксический анализатор
    QXmlStreamReader xml;
};

/**
 *!\class DeviceMsgReader
 *	\brief Синтаксический анализатор
 *
 *	Считывается XML документ со списком сообщений от устройств
 */
class DeviceMsgReader
{
public:
	///Конструктор класса DeviceMsgReader
	DeviceMsgReader();
	/**
	*	\brief Выдает сообщения от устройств  
	*	\return Четырехмерный(адрес, подадрес, слово, бит) вектор с сообщениями от устройств  
	*/
	DecodeX4Vector getDevicesMsg(){return devices_msg;}
	/**
	*	\brief Функция чтения документа
	*	\param device - указатель на устройство ввода-вывода(файл)
	*	\return Реультат успешности чтения документа
	*/
	bool read(QString fileName);
	
private:
	///Вспомогательная перменная - количество индексов равное 3(адрес, подадрес, слово)
	const int indexes_count;
	///Список имен тегов XML
	QStringList tag_names;
	///Список индексов
	QVector<int> indexes;
	///Четырехмерный(адрес, подадрес, слово, бит) вектор с информацией для декодирования 
	DecodeX4Vector devices_msg;
	/**
	*	\brief Функция чтения тэга
	*	\param parent_ind - индекс родителя
	*/
	void readTag(int parent_ind);
	///Синтаксический анализатор
	QXmlStreamReader xml;
};


#endif // MYXMLREADER_H
