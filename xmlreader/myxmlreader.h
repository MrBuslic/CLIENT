#ifndef MYXMLREADER_H
#define MYXMLREADER_H
#include <QXmlStreamReader>
#include <QTreeWidget>
#include "bitStrVal.h"
#include "../tmp/modcompar.h"
#include <boost/noncopyable.hpp>


class ComDataForEval
{
public:
	ComDataForEval(QString _name, QString _header, QMap<int, QString> _def_data)
		: name(_name), header(_header), def_data(_def_data)
	{}
	QString getName() const
	{
		return name;
	}
	QString getHead() const
	{
		return header;
	}
	QMap<int, QString>  getDefaultData() const
	{
		return def_data;
	}
private:
	QString name;
	QString header;
	QMap<int, QString>  def_data;
};

class MyXMLReader;

/**
 *!\class MyXMLReader
 *	\brief Синтаксический анализатор
 *
 *	Считывается XML документ со списком директив и их параметров
 */
class MyXMLReader:public boost::noncopyable
{
public:
	/**
	*	\brief Конструктор класса MyXMLReader
	*/
    MyXMLReader();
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
	const QList<ComDataForEval>& getCommands() const;
	/**
	*	\brief Проверка XML - файла на синтаксические ошибки
	*	\param fileName - имя файла
	*	\param err_str - строка ошибок
	*	\return Таблицу соотвествия имен команд и их заголовков
	*/
	bool xmlValidate(QString fileName, QString& err_str);
	static MyXMLReader& Instance()
	{
		static MyXMLReader inst;
		return inst;
	}
	MyXMLReader(MyXMLReader const&) = delete;
	MyXMLReader& operator= (MyXMLReader const&) = delete;
private:
	///Таблица соотвествия имен команд и их заголовков
	QList<ComDataForEval> com_list;
	///Список модулей
	QList<Module*> modules;
	/**
	*	\brief Функция чтения документа
	*	\param device - указатель на устройство ввода-вывода(файл)
	*	\return Реультат успешности чтения документа
	*/
	bool read(QIODevice* device);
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
	*	\param _name - имя текщего элемента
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
typedef MyXMLReader XMLReader;
/**
 *!\class DeviceMsgReader
 *	\brief Синтаксический анализатор
 *
 *	Считывается XML документ со списком сообщений от устройств
 */
class DeviceMsgReader
{
public:
	//key - индекс получаемы смещением адреса на 24 + смещение подадреса на 16 + номер слова
	typedef QMap<quint32, QVector<BitStrVal> > OkDataMap;
	static quint32 convertToIndex(const quint8& adr, const quint8& sub_adr, const quint16& word_num)
	{
		return quint32((quint32(adr) << 24) | (quint32(sub_adr) << 16) | word_num);
	}
	/**
	*	\brief Конструктор класса DeviceMsgReader
	*/
	DeviceMsgReader();
	/**
	*	\brief Выдает сообщения от устройств  
	*	\return Четырехмерный(адрес, подадрес, слово, бит) вектор с сообщениями от устройств  
	*/
	OkDataMap getDevicesMsg()
	{
		return devices_msg;
	}
	QMap<int, QString> getDevicesNames()
	{
		return devices_names_map;
	}
	/**
	*	\brief Функция чтения документа
	*	\param fileName - имя документа
	*	\return Реультат успешности чтения документа
	*/
	bool read(QString fileName);
private:
	 //адрес устройства, название
	QMap<int, QString> devices_names_map;
	///Список где index это беззнаковое число где по байту со двигом занимают(адрес, подадрес, слово, бит)
	OkDataMap devices_msg;
	///Синтаксический анализатор
	QXmlStreamReader xml;
};

#endif // MYXMLREADER_H
