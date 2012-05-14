#ifndef TABLE_FOR_DELEGATE_H
#define	TABLE_FOR_DELEGATE_H
#include <QtCore>
#include <QtGui>
#include "multi_delegate.h"
/**
*!\class TableForDelegate
*	\brief Окно ввода данных для матриц, используется в мульти редакторе параметров директивы
*/
class TableForDelegate: public QDialog
{
	Q_OBJECT
public:
	///Конструктор класса TableForDelegate
	TableForDelegate(QWidget *_parent=0);
	/**
	*	\brief Возврат реальных значений элементов матрицы
	*	\return Реальные значения элементов матрицы
	*/
	QVariantList returnData();
	/**
	*	\brief Возврат отображаемых значения элементов для отображения матрицы в основной модели
	*	\return Отображаемые значения элементов матрицы
	*/
	QVariantList returnDataForModel(){return ret_model_values;}
	/**
	*	\brief Функция установки данных для окна
	*	\param param - параметр для которого вводится матрица
	*	\param value - список значений элементов матрицы по умолчанию
	*/
	void setData(com_param* param, const QVariant& value);
	void setMaskMode(QString c_val,com_param* param,QVariant value);
	bool isConfirmed(){return confirmed;}
	static void makeNewTable(com_param* param, QVariant value, QString control_val, QTableView* table_view, MultiDelegate* multidelegate);
private:
	void addDataToItem(QVariant var, QVariantList& newMDDataList, QList<QStandardItem*>& stditem_list, int ind = 0);
	bool confirmed;
	bool checkValuesInMaskMode();
	QStringList convertIntToHexString(QVariantList in_list);
	QList<com_param*> mask_param_list;
	bool maskMode;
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
	///Отображаемые значения элементов матрицы
	QVariantList ret_model_values;
	///Реальные значения элементов матрицы
	QVariantList ret_values;
	/**
	*	\brief Добавление строки с данными
	*	Используется при редактировании директив
	*	\param defaultData - данные
	*/
	void addRowsWithDefaultData(const QVariant& defaultData);
	void addDataToSingleColumn(const QStringList& column_data);
protected:
	void TableForDelegate::keyPressEvent(QKeyEvent * ev);
public slots:
	/**
	*	\brief Обработка нажатия кнопки добавить строку
	*/
	void addEmptyRow();
	/**
	*	\brief Формирование выходных данных для редактируемого параметра
	*/
	void setReturnData();
	/**
	*	\brief Обработка нажатия кнопки удалить строку
	*/
	void removeRow();
	void showTable(com_param* param,QVariant value,QString control_val);
};


#endif