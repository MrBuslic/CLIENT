#ifndef MYXMLREADER_H
#define MYXMLREADER_H
#include <QXmlStreamReader>
#include <QTreeWidget>
#include "bitStrVal.h"
#include "../tmp/modcompar.h"
#include <loki/Singleton.h>
#include <boost/noncopyable.hpp>
#include <Windows.h>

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

typedef Loki::SingletonHolder<MyXMLReader, Loki::CreateUsingNew> XMLReader;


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
	QList<ComDataForEval>& getCommands();
	/**
	*	\brief Проверка XML - файла на синтаксические ошибки
	*	\param fileName - имя файла
	*	\param err_str - строка ошибок
	*	\return Таблицу соотвествия имен команд и их заголовков
	*/
	bool xmlValidate(QString fileName, QString& err_str);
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

/**
 *!\class DeviceMsgReader
 *	\brief Синтаксический анализатор
 *
 *	Считывается XML документ со списком сообщений от устройств
 */
class DeviceMsgReader
{
public:
	/**
	*	\brief Конструктор класса DeviceMsgReader
	*/
	DeviceMsgReader();
	/**
	*	\brief Выдает сообщения от устройств  
	*	\return Четырехмерный(адрес, подадрес, слово, бит) вектор с сообщениями от устройств  
	*/
	DecodeX4Vector getDevicesMsg()
	{
		return devices_msg;
	}
	/**
	*	\brief Функция чтения документа
	*	\param fileName - имя документа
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

class COMInitializer 
{
public:
	COMInitializer(LPVOID flags = NULL)
	{
		::CoInitialize(flags);
	}

	~COMInitializer()
	{
		::CoUninitialize();
	}
};


#endif // MYXMLREADER_H
