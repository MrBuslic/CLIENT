#ifndef ROWDDTABLEVIEW_H
#define ROWDDTABLEVIEW_H

#include <QDragEnterEvent>
#include <QTableView>
#include "QtCheckHeaderView.h"

/**
 *!\class RowDDTableView
 *	\brief Таблица с механизмом перемещения строк
 *	
 */
class RowDDTableView : public QTableView
{
    Q_OBJECT
public:
	/**
	 *	\brief Конструктор класса RowDDTableView
	 *	\param parent - родительский графический элемент
	 */
    RowDDTableView(QWidget *parent = 0);
	/**
	 *	\brief Устанавливает цвет фона ячеек строки(при отпускании)
	 *	\param color - цвет фона ячеек строки
	 */
	void setDropBackgroundColor(QColor color);
	/**
	 *	\brief Устанавливает цвет подсветки перемещаемой строки
	 *	\param color - цвет подсветки при перетаскивании
	 */
	void setDragHighlightColor(QColor color);
	/**
	 *	\brief Добавляет в таблицу флаговые кнопки
	 */
	void makeHeaderCheckable();
	/**
	 *	\brief Обновление флагов таблицы
	 */
	void updateCheckBox();
signals:
	/**
	 *	\brief Сигнал перемещения строки
	 *	\param old_row - предыдущий индекс строки
	 *	\param new_row - новый индекс строки
	 */
    void shiftRows(int old_row, int new_row);
protected:
	/**
	 *	\brief Обработчик события начала перемещения строки(строка откреплена)
	 *	\param ev - событие начала перемещения
	 */
    void dragEnterEvent(QDragEnterEvent *ev);
	/**
	 *	\brief Обработчик события перемещения строки
	 *	\param ev - событие перемещения
	 */
    void dragMoveEvent(QDragMoveEvent *ev);
	/**
	 *	\brief Обработчик события фиксации строки(строка прикреплена)
	 *	\param ev - событие фиксации
	 */
    void dropEvent(QDropEvent *ev);
	/**
	 *	\brief Обработчик нажатия клавиш мыши
	 *	\param ev - событие нажатия клавиши мыши
	 */
	void mousePressEvent(QMouseEvent* ev);
	/**
	 *	\brief Обработчик нажатия перемещения курсора
	 *	\param ev - событие перемещения курсора
	 */
	void mouseMoveEvent(QMouseEvent* ev);
private:
	///Цвет фона при отпускании
	QColor drop_color;
	///Цвет подсветки
	QColor drag_color;
	///Предыдущий индекс
	int prev_row;
	///Текущий индекс
	int cur_drag_row;
	///Заголовок с флаговыми кнопками
	QtCheckHeaderView* check_header;
	/**
	 *	\brief Задает цвет фона строки таблицы
	 *	\param row - номер строки
	 *	\param color - цвет
	 */
	void setRowBackgroundColor(int row, QColor color);
};



#endif // ROWDDTABLEVIEW_H
