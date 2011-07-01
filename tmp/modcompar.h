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
/**
*	\brief параметр директивы
*/
class com_param
{
public:
	com_param(){
		key = NULL;
		rightlimit = "";
		leftlimit = "";
		step = "";
		description = "";
		default_value = "";
		matrix_params = QList<com_param*>();
	}
	/*~com_param()
	{
		if(matrix_params!= QList<com_param*>())
			for (int i=0; i<matrix_params.count(); i++)
				delete matrix_params[i];
	}*/
	///Ключ для матрицы
	com_param* key;
	///Имя параметра
	QString name;
	///Тип параметра
	QString param_type;
	///Значение параметра
	QString value;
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
	QList<com_param*> params;
	///Время задержки
	int time_delay;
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

#endif /* MODCOMPAR_H_ */
