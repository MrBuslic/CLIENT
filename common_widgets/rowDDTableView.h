#ifndef ROWDDTABLEVIEW_H
#define ROWDDTABLEVIEW_H

#include <QDragEnterEvent>
#include <QTableView>
#include "QtCheckHeaderView.h"

class RowDDTableView : public QTableView
{
    Q_OBJECT
public:
    RowDDTableView(QWidget *parent=0);
	void setDragHighlightColor(QColor color);
	void makeHeaderCheckable();
	void updateCheckBox();
signals:
    void shiftRows(int old_row, int new_row);
protected:
    void dragEnterEvent(QDragEnterEvent *ev);
    void dragMoveEvent(QDragMoveEvent *ev);
    void dropEvent(QDropEvent *ev);
	void mousePressEvent(QMouseEvent* ev);
	void mouseMoveEvent(QMouseEvent* ev);
private:
	QColor drag_color;
	int prev_row;
	int cur_drag_row;
	QtCheckHeaderView* check_header;
	void setRowBackgroundColor(int row, QColor color);
};



#endif // ROWDDTABLEVIEW_H
