/*
 * modcompar.h
 *
 *  Created on: 06.05.2011
 *      Author: sham
 */

#ifndef MODCOMPAR_H_
#define MODCOMPAR_H_

#include <QtCore>
#include <QtGui>

class ParamMask
{
public:
	ParamMask(QString _inputMask="",QString _validator=".*"):inputMask(_inputMask),validator(_validator){}
	QString getInputMask(){return inputMask;}
	QString getValidator(){return validator;}
private:
	QString inputMask;
	QString validator;
};

/**
*	\brief параметр директивы
*/

class com_param
{
public:
	com_param(){
		key = false;
		rightlimit = "";
		leftlimit = "";
		step = "";
		description = "";
		default_value = "";
		matrix_params = QList<com_param*>();
		dependence = -1;
	}
	/*~com_param()
	{
		if(matrix_params!= QList<com_param*>())
			for (int i=0; i<matrix_params.count(); i++)
				delete matrix_params[i];
	}*/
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
	///Нижний предел значения параметра
	QString leftlimit;
	///Верхний предел значения параметра
	QString rightlimit;
	///Шаг значения параметра
	QString step;
	///Значение по умолачанию
	QString default_value;
	///Список элементов матрицы(параметров)
	QList<com_param*> matrix_params;
	int dependence;
	QMap<QString,ParamMask*> mask;
};

/**
*	\brief Директива
*/
class Command
{
public:
	Command(){}
	~Command()
	{
		if(params != QList<com_param*>())
			for (int i=0; i<params.count(); i++)
				delete params[i];
	}
	///Имя директивы
	QString name;
	///Заголовок директивы
	QString header;
	///Список параметров
	QList<com_param*> params;;
};

/**
*	\brief Модуль
*/
class Module
{
public:
	Module(){}
	~Module()
	{
		if(children != QList<Module*>())
			for (int i=0; i<children.count(); i++)
				delete children[i];
		if(commands != QList<Command*>())
			for (int i=0; i<commands.count(); i++)
				delete commands[i];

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
*	\brief Набор директив
*   Используется в автоматическом режиме
*/
class Process
{
public:
	Process(){}
	///Имя набора
	QString name;
	///Путь к файлу с набором директив
	QString path;
	QString internalPath;
	///Описание набора директив
	QString description;
	QStringList protocols;
	///Время задержки
	int time_delay;
};

/**
*	\brief Исполнительная директива со значениями параметров и временем задержки
*   Используется в диалоговом режиме
*/
class CCommand
{
public:
	CCommand(){};
	///Указатель на директиву
	Command* com;
	///Список значений параметров
	QVariantList values;
	///Время задержки
	int time_delay;
};


/**
*	\brief Исполнительная директива со значениями параметров и временем задержки
*   Используется в диалоговом режиме
*/
class CProcess
{
public:
	CProcess(){};
	///Имя набора
	QString name;
	///Путь к файлу с набором директив
	QString path;
	///Время задержки
	int time_delay;
};

#endif /* MODCOMPAR_H_ */
