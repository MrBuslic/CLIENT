#ifndef MYXMLREADER_H
#define MYXMLREADER_H
#include <QXmlStreamReader>
#include <QTreeWidget>
#include "../tmp/modcompar.h"
#include <loki/Singleton.h>
#include <boost/noncopyable.hpp>


class BitStrVal
{
public:
	BitStrVal(int st_bit = 0, QString bit_name = "") : bit(st_bit), count(0), name(bit_name) {}
	QString getStrVal(int bit_val);
	void setVal(int bit_val, QString str);
	int getBitsCount(){return count;}
	int getStartBitNum(){return bit;}
	void setStartBitNum(int start_bit){bit=start_bit;}
	QString getName(){return name;}
private:
	QString name;
	int bit;
	int count;
	QMap<int,QString> vals;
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
	*	\return Результат успешности открытия документа.Возвращает "SUCCESS" если открытие файла прошло успешно, иначе строку с информацией об ошибках. 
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
	QMap<QString,QString> getCommands();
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
    void readParam(com_param* parent,QString typeName);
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

class IndicatorsReader
{
public:
	IndicatorsReader(){}
	QMap<QString,QStringList> getIndicators(){return indicators;}
	/**
	*	\brief Функция чтения документа
	*	\param device - указатель на устройство ввода-вывода(файл)
	*	\return Реультат успешности чтения документа
	*/
	bool read(QString fileName);
private:
	QMap<QString,QStringList> indicators;
	///Синтаксический анализатор
    QXmlStreamReader xml;
};

class DeviceMsgReader
{
public:
	DeviceMsgReader();
	DecodeX4Vector getDevicesMsg(){return devices_msg;}
	/**
	*	\brief Функция чтения документа
	*	\param device - указатель на устройство ввода-вывода(файл)
	*	\return Реультат успешности чтения документа
	*/
	bool read(QString fileName);
	
private:
	const int indexes_count;
	QStringList tag_names;
	QVector<int> indexes;
	DecodeX4Vector devices_msg;
	QXmlStreamReader xml;
	void readTag(int parent_ind);
};


#endif // MYXMLREADER_H
