#ifndef TABLE_FOR_DELEGATE_H
#define	TABLE_FOR_DELEGATE_H
#include <QtCore>
#include <QtGui>
#include "multi_delegate.h"
/**
*	\brief Окно ввода данных для матриц, используется в мульти редакторе параметров директивы
*/
class TableForDelegate: public QDialog
{
	Q_OBJECT
public:
	TableForDelegate(QWidget *_parent=0);
	/**
	*	\brief Функция возвращения даты
	*/
	QVariantList returnData();
	/**
	*	\brief Функция возвращения даты
	*/
	QVariantList returnDataForModel();
	/**
	*	\brief Функция установки данных для окна
	*/
	void setData(com_param* param, const QVariant& value);
private:
	//Скрываемая при отсутствии ключа надпись
	QLabel* label;
	///Таблица ввода данных матрицы
	QTableView* tv;
	///Поле ввода ключа для матрицы
	bool key;
    ///Модель элементов таблицы ввода данных матрицы
	QStandardItemModel* tv_model;
	///Кнопка добавления пустой строки в список
	QPushButton* addButton;
	///Кнопка удаления строки из списка
	QPushButton* removeButton;
	///кнопка подтверждения окончания ввода данных
	QPushButton* acceptButton;
	///Возвращаемая строка с введенными данными
	QVariantList ret_model_values;
	QVariantList ret_values;
	/**
	*	\brief Добавление строки с данными
	*	Используется при редактировании директив
	*/
	void addRowWithData(const QVariant& defaultData);
public slots:
	/**
	*	\brief Функция обработки нажатия кнопки добавить строку
	*/
	void addRow();
	/**
	*	\brief Функция формирования выходных данных для редактируемого параметра
	*/
	void setReturnData();
	/**
	*	\brief Функция обработки нажатия кнопки удалить строку
	*/
	void removeRow();
};


#endif