/*
 * modcompar.h
 *
 *  Created on: 06.05.2011
 *      Author: 911
 */

#ifndef MODCOMPAR_H_
#define MODCOMPAR_H_

#include <QtCore>
#include <QtGui>
#include "../logs/logs_model.h"
/**
*!\class ParamMask
*	\brief Маска допустимых значений параметра
*/
class ParamMask
{
public:
	/**
	*	\brief Конструктор класса ParamMask
	*	\param _inputMask - маска ввода
	*	\param _validator - валидатор введенных данных
	*	\param _desc - описание параметра
	*	\param _defaultValue - значение по умолчанию
	*/
	ParamMask(QString _inputMask = "", QString _validator = ".*", QString _desc = "", QString _defaultValue = "")
		:inputMask(_inputMask), validator(_validator), desc(_desc), defaultValue(_defaultValue){}
	/**
	*	\brief Возврат маски ввода
	*	\return Маска ввода
	*/
	QString getInputMask()
	{
		return inputMask;
	}
	/**
	*	\brief Возврат валидатора
	*	\return Валидатор
	*/
	QString getValidator()
	{
		return validator;
	}
	/**
	*	\brief Возврат описания
	*	\return Описание
	*/
	QString getDescription()
	{
		return desc;
	}
	/**
	*	\brief Возврат значения по умолчанию
	*	\return Значение по умолчанию
	*/
	QString getDefaultVal()
	{
		return defaultValue;
	}
private:
	///Маска ввода
	QString inputMask;
	///Валидатор введенных данных
	QString validator;
	///Значение по умолчанию
	const QString defaultValue;
	///Описание параметра
	const QString desc;
};

/**
*!\class com_param
*	\brief Параметр директивы
*/

struct com_param
{
public:
	/**
	*	\brief Конструктор класса com_param
	*/
	com_param()
	{
		key = false;
		left_include = true;
		right_include = true;
		rightlimit = "";
		leftlimit = "";
		step = "";
		description = "";
		default_value = "";
		matrix_params = QList<com_param*>();
		dependence = -1;
	}
	~com_param()
	{
		try
		{
			if(matrix_params!= QList<com_param*>())
				for (int i = 0, end = matrix_params.count(); i < end; ++i)
					delete matrix_params[i];
		}
		CATCH_EXCEPTION("~com_param()");
	}
	///Индентификатор ключа
	bool key;
	///Имя параметра
	QString name;
	///Тип параметра
	QString param_type;
	///Допустимые значения(для выпадающего списка)
	QStringList fix_values;
	///Описание параметра
	QString description;
	///Флаг включения нижнего предела
	bool left_include;
	///Нижний предел значения параметра
	QString leftlimit;
	///Флаг включения верхнего предела
	bool right_include;
	///Верхний предел значения параметра
	QString rightlimit;
	///Шаг значения параметра
	QString step;
	///Значение по умолачанию
	QString default_value;
	///Список элементов матрицы(параметров)
	QList<com_param*> matrix_params;
	///Номер параметра(в директиве), определяющего зависимость значений данного параметра
	int dependence;
	///Маска допустимых значений параметра
	QMap<QString,QList<ParamMask*>> mask;
};

/**
*!\class Command
*	\brief Директива
*/
struct Command
{
public:
	/**
	*	\brief Конструктор класса Command
	*/
	Command() : name(""), header("")
	{}
	~Command()
	{
		try
		{
			if(params != QList<com_param*>())
				for (int i = 0, end = params.count(); i < end; ++i)
					delete params[i];
		}
		CATCH_EXCEPTION("~Command()");
	}
	///Имя директивы
	QString name;
	///Заголовок директивы
	QString header;
	///Список параметров
	QList<com_param*> params;
};

/**
*!\class Module
*	\brief Модуль
*   Используется в диалоговом режиме
*/
struct Module
{
public:
	/**
	*	\brief Конструктор класса Module
	*/
	Module() : parent(0), status(""), name(""), path(""), type("")
	{}
	~Module()
	{
		try
		{
			if(children != QList<Module*>())
				for (int i = 0, end = children.count(); i < end; ++i)
					delete children[i];

			if(commands != QList<Command*>())
				for (int i = 0, end = commands.count(); i < end; ++i)
					delete commands[i];
		}
		CATCH_EXCEPTION("~Module()");
	}
	///Список внутренних модулей
	QList<Module*> children;
	///Список директив
	QList<Command*> commands;
	///Указатель на вышестоящий модуль
	Module* parent;
	///Состояние модуля
	QString status;
	///Имя модуля
	QString name;
	///Путь к модулю
	QString path;
	///Тип модуля
	QString type;
};

/**
*!\class CCommand
*	\brief Директива со значениями параметров и временем задержки
*   Используется в диалоговом режиме
*/
struct CCommand
{
public:
	/**
	*	\brief Конструктор класса CCommand
	*/
	CCommand() : time_delay(0), com(NULL)
	{};
	///Указатель на директиву
	Command* com;
	///Список значений параметров
	QVariantList values;
	///Список отображаемых значений параметров
	QStringList show_values;
	///Время задержки
	int time_delay;
};

/**
*!\class Process
*	\brief Набор директив
*   Используется в автоматическом режиме
*/
struct Process
{
public:
	/**
	*	\brief Конструктор класса Process
	*/
	Process() : name(""), path(""), internalPath(""), description(""), time_delay(0)
	{}
	///Имя набора
	QString name;
	///Путь к файлу с набором директив
	QString path;
	///Внутренний путь
	QString internalPath;
	///Описание набора директив
	QString description;
	///Время задержки
	int time_delay;
};

/**
*!\class CProcess
*	\brief Исполнительный набор директив со значениями параметров и временем задержки
*   Используется в автоматическом режиме
*/
struct CProcess
{
public:
	/**
	*	\brief Конструктор класса CProcess
	*/
	CProcess() : name(""), path(""), time_delay(0)
	{};
	///Имя набора
	QString name;
	///Путь к файлу с набором директив
	QString path;
	///Время задержки
	int time_delay;
};

#endif /* MODCOMPAR_H_ */
