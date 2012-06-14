#include "rowDDTableView.h"
#include "../common_functions/instruments.h"

RowDDTableView::RowDDTableView(QWidget *parent):QTableView(parent)
{
	check_header = new QtCheckHeaderView(Qt::Horizontal,parent);
	check_header->setFont(instruments::firstFont());
    setDragDropMode(QAbstractItemView::DragDrop);
	setDragHighlightColor(QColor(Qt::gray));
    viewport()->installEventFilter(this);
}

void RowDDTableView::makeHeaderCheckable()
{
	setHorizontalHeader(check_header);
	check_header->addCheckable(0);
	check_header->setStretchLastSection(true);
}

void RowDDTableView::updateCheckBox()
{
	check_header->updateCheckbox(0);
}

void RowDDTableView::dragEnterEvent(QDragEnterEvent *ev)
{
	if (ev->mimeData()->hasText())
	{
	    ev->setDropAction(Qt::MoveAction);
	    ev->accept();
	}
	else
	    ev->ignore();
}

void RowDDTableView::dragMoveEvent(QDragMoveEvent *ev)
{
	if (ev->mimeData()->hasText())
	{
		int cur_row = rowAt(ev->pos().y());
		int row = cur_row;
		int start_row = prev_row;
		if((cur_row >= 0) && (cur_row != prev_row))
		{
			(prev_row > row) ? ++prev_row : ++row;

			model()->insertRow(row);
			for(int col = 0, end = model()->columnCount(); col < end; ++col)
				model()->setItemData(model()->index(row, col), model()->itemData(model()->index(prev_row, col)));

			ev->setDropAction(Qt::MoveAction);
			check_header->updateIndexCheckBox(model()->index(row, 0), Qt::CheckState(model()->index(prev_row, 0).data(Qt::CheckStateRole).toInt()));
			model()->removeRow(prev_row);
			setRowBackgroundColor(cur_row, drag_color);
			emit shiftRows(start_row, row);
			prev_row = cur_row;
		}
		ev->setDropAction(Qt::MoveAction);
		ev->accept();
	}
	else
	    ev->ignore();
}

void RowDDTableView::dropEvent(QDropEvent *ev)
{
	if (ev->mimeData()->hasText())
	{
		ev->setDropAction(Qt::MoveAction);
		setRowBackgroundColor(rowAt(ev->pos().y()), QColor(Qt::white));
		prev_row = -1;
		ev->accept();
	}
	else
		ev->ignore();
}

void RowDDTableView::mousePressEvent(QMouseEvent* ev)
{
	if(ev->button() == Qt::LeftButton)
		prev_row = rowAt(ev->pos().y());

	QTableView::mousePressEvent(ev);
}

void RowDDTableView::mouseMoveEvent(QMouseEvent* ev)
{
	if(prev_row != -1)
	{
		setRowBackgroundColor(prev_row, drag_color);
		QMimeData *mimeData = new QMimeData;
		mimeData->setText(QString::number(cur_drag_row));

		QDrag *drag = new QDrag(this);

		drag->setMimeData(mimeData);
		drag->exec(Qt::CopyAction | Qt::MoveAction, Qt::CopyAction);
	}
	QTableView::mouseMoveEvent(ev);
}

void RowDDTableView::setRowBackgroundColor(int row, QColor color)
{
	if(row < model()->rowCount())
	{
		for(int i = 0, end = model()->columnCount(); i < end; ++i)
			model()->setData(model()->index(row, i), QBrush(color), Qt::BackgroundRole);
	}
}

void RowDDTableView::setDragHighlightColor(QColor color)
{
	drag_color = color;
}

