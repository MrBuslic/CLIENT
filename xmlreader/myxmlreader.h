#ifndef MYXMLREADER_H
#define MYXMLREADER_H
#include <QXmlStreamReader>
#include <QTreeWidget>
#include "../tmp/modcompar.h"
/**
 *	\brief Синтаксический анализатор
 *
 *	Считывается XML документ со списком директив и их параметров
 */
class MyXMLReader
{
public:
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
    QVector<Module*> getModules();
private:
	QVector<Module*> modules;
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
	*	\param parent - указатель на текущий параметр команды
	*/
    void readParam(com_param* parent);
	/**
	*	\brief Функция чтения данных
	*	\param parent - указатель на текущий параметр команды
	*	\param name - имя текщего элемента
	*/
	void readParamData(com_param* param, QString _name);
	/**
	*	\brief Функция чтения данных элемента матрицы
	*	\param param - указатель на текущий элемент матрицы
	*/
	void readMatrixParam(com_param* param);
	/**
	*	\brief Функция чтения данных ключа
	*	\param param - указатель на текущий параметр команды
	*/
	void readKey(com_param* param);

	///Синтаксический анализатор
    QXmlStreamReader xml;
};



#endif // MYXMLREADER_H
