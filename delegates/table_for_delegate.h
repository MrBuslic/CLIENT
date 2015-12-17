#ifndef TABLE_FOR_DELEGATE_H
#define	TABLE_FOR_DELEGATE_H
#include <QtCore>
#include <QtGui>
#include "multi_delegate.h"
#include <QPushButton>
#include <qdialog.h>
#include <QHBoxLayout>
#include <QTableView>
#include <QMessageBox>
/**
*!\class TableForDelegate
*	\brief Окно ввода данных для матриц, используется в мульти редакторе параметров директивы
*/
class TableForDelegate: public QDialog
{
	Q_OBJECT
public:
	/**
	 *	\brief Конструктор класса TableForDelegate
	 *	\param _parent - родительский графический элемент
	 */
	TableForDelegate(QWidget* _parent = 0);
	/**
	*	\brief Возврат реальных значений элементов матрицы
	*	\return Реальные значения элементов матрицы
	*/
	QVariantList returnData();
	/**
	*	\brief Возврат отображаемых значения элементов для отображения матрицы в основной модели
	*	\return Отображаемые значения элементов матрицы
	*/
	QVariantList returnDataForModel()
	{
		return ret_model_values;
	}
	/**
	*	\brief Функция установки данных для окна
	*	\param param - параметр для которого вводится матрица
	*	\param value - список значений элементов матрицы по умолчанию
	*/
	void setData(com_param* param, const QVariant& value);
	/**
	*	\brief Функция установки маски ввода
	*	\param c_val - управляющее значение
	*	\param param - параметр для которого вводится матрица
	*	\param value - список значений элементов матрицы по умолчанию
	*/
	void setMaskMode(QString c_val, com_param* param, QVariant value);
	/**
	*	\brief Выдает флаг подтверждения завершения ввода
	*	\return Флаг подтверждения завершения ввода
	*/
	bool isConfirmed(){return confirmed;}
	/**
	*	\brief Создание новой таблицы ввода данных матрицы
	*	\param param - параметр для которого создается новая таблица
	*	\param value - список значений элементов матрицы по умолчанию для новой таблицы
	*	\param control_val - управляющее значение
	*	\param table_view - указатель на таблицу родителя
	*	\param multidelegate - указатель на мультитиповой редактор параметров команд
	*/
	static void makeNewTable(com_param* param, QVariant value, QString control_val, QTableView* table_view, MultiDelegate* multidelegate);
private:
	/**
	*	\brief Добавление элемента с данными в массив
	*	\param var - параметр для которого создается новая таблица
	*	\param newMDDataList - список значений элементов матрицы по умолчанию для новой таблицы
	*	\param stditem_list - управляющее значение
	*	\param ind - номер колонки
	*/
	void addDataToItem(QVariant var, QVariantList& newMDDataList, QList<QStandardItem*>& stditem_list, int ind = 0);
	///Флаг подтверждения завершения ввода
	bool confirmed;
	/**
	*	\brief Проверка на заполнение всех полей
	*	\return Флаг заполнения всех полей
	*/
	bool checkValuesInMaskMode();
	/**
	*	\brief Перевод массива целых чисел в массив строк с числами в шестнадцатиричном виде
	*	\param in_list - массив целых чисел
	*	\return Массив строк с числами в шестнадцатиричном виде
	*/
	QStringList convertIntToHexString(QVariantList in_list);
	///Список параметров матрицы
	QList<com_param*> mask_param_list;
	///Флаг режима ввода данных с маской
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
	/**
	*	\brief Добавление данных в одиночную колонку таблицы
	*	\param column_data - данные(список строк)
	*/
	void addDataToSingleColumn(const QStringList& column_data);
protected:
	/**
	*	\brief Обработчик событий нажатия клавиш
	*	\param ev - событие нажатия клавиши
	*/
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
	/**
	*	\brief Создание таблицы ввода данных
	*	\param param - параметр для которого создается новая таблица
	*	\param value - список значений элементов матрицы по умолчанию для новой таблицы
	*	\param control_val - управляющее значение
	*/
	void showTable(com_param* param, QVariant value, QString control_val);
};


#endif