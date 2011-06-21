#ifndef TABLE_FOR_DELEGATE_H
#define	TABLE_FOR_DELEGATE_H
#include <QtCore>
#include <QtGui>
#include "multi_delegate.h"
/**
*	\brief Окно ввода данных для матриц, используется в мульти редакторе параметров директивы
*/
class TableForDelegate: public QWidget
{
	Q_OBJECT
public:
	TableForDelegate(QWidget *parent=0, int tv_columns = 0);
	/**
	*	\brief Функция возвращения даты
	*/
	QString returnData();
	/**
	*	\brief Функция установки данных для окна
	*/
	void setData(com_param* param);
private:
	//Скрываемая при отсутствии ключа надпись
	QLabel* label;
	///Таблица ввода данных матрицы
	QTableView* tv;
	///Список введенных данных
	QListView* list;
	///Поле ввода ключа для матрицы
	QTableView* key;
    ///Модель элементов списка введенных данных
	QStandardItemModel* list_model;
    ///Модель элементов таблицы ввода данных матрицы
	QStandardItemModel* table_model;
	///Модель элемента поля ввода ключа
	QStandardItemModel* key_model;
	///Кнопка добавления данных в список
	QPushButton* addButton;
	///кнопка подтверждения окончания ввода данных
	QPushButton* acceptButton;
	///Возвращаемая строка с введенными данными
	QString ret_str;

	QVector<MultiDelegate*> multidelegates;
public slots:
	/**
	*	\brief Функция обработки нажатия кнопки добавить
	*/
	void addButton_clicked();
	/**
	*	\brief Функция формирования возвращаемой строки
	*/
	void setReturnData();
signals:
	void clicked();
};


#endif