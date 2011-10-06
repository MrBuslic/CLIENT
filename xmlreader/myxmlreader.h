#ifndef MYXMLREADER_H
#define MYXMLREADER_H
#include <QXmlStreamReader>
#include <QTreeWidget>
#include "../tmp/modcompar.h"
#include <loki/Singleton.h>
#include <boost/noncopyable.hpp>

/**
 *	\brief Синтаксический анализатор
 *
 *	Считывается XML документ со списком директив и их параметров
 */
class MyXMLReader;

typedef Loki::SingletonHolder<MyXMLReader, Loki::CreateUsingNew, Loki::NoDestroy> XMLReader;

class MyXMLReader:public boost::noncopyable
{
public:
	friend struct Loki::CreateUsingNew<MyXMLReader>;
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
    QString openFile(QString fileName);
	/**
	*	\brief Функция возврата модулей
	*	\return Вектор модулей
	*/
    QList<Module*> getModules();
	QMap<QString,QString> getCommands();
private:
	QMap<QString,QString> com_map;
	QList<Module*> modules;
	/**
	*	\brief Функция чтения документа
	*	\param device - указатель на устройство ввода-вывода(файл)
	*	\return Реультат успешности чтения документа
	*/
	bool read(QIODevice *device);
	/**
	*	\brief Функция чтения данных документа
	*/
    void readXML();
	/**
	*	\brief Функция чтения данных модуля
	*	\param parent - указатель на текущий модуль
	*/
    void readModule(Module* parent);
	/**
	*	\brief Функция чтения данных команды
	*	\param parent - указатель на текущую команду
	*/
    void readCommand(Command* parent);
	/**
	*	\brief Функция чтения параметра команды
	*	\param parent - указатель на текущий параметр
	*	\param typeName - тип параметра (параметр команды или элемент матрицы параметра)
	*/
    void readParam(com_param* parent,QString typeName);
	/**
	*	\brief Функция чтения данных
	*	\param parent - указатель на текущий параметр команды
	*	\param name - имя текщего элемента
	*/
	void readParamData(com_param* param, QString _name);
	void readParamMask(com_param* param, QString _name);
	///Синтаксический анализатор
    QXmlStreamReader xml;
};



#endif // MYXMLREADER_H
