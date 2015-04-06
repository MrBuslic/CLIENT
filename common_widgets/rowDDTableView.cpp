#include "rowDDTableView.h"
#include "../common_functions/instruments.h"
#include "../logs/logs_model.h"

RowDDTableView::RowDDTableView(QWidget *parent):QTableView(parent)
{
	check_header = new QtCheckHeaderView(Qt::Horizontal,parent);
	check_header->setFont(instruments::mainFont());
    setDragDropMode(QAbstractItemView::DragDrop);
	setDragHighlightColor(QColor(Qt::gray));
    viewport()->installEventFilter(this);
	drop_color = QColor(Qt::white);
}

void RowDDTableView::makeHeaderCheckable()
{
	try
	{
		//Trace T("RowDDTableView::makeHeaderCheckable");
		setHorizontalHeader(check_header);
		check_header->addCheckable(0);
		check_header->setStretchLastSection(true);
	}
	CATCH_EXCEPTION("RowDDTableView::makeHeaderCheckable()");
}

void RowDDTableView::updateCheckBox()
{
	try
	{
		//Trace T("RowDDTableView::updateCheckBox");
		check_header->updateCheckbox(0);
	}
	CATCH_EXCEPTION("RowDDTableView::updateCheckBox()");
}

void RowDDTableView::dragEnterEvent(QDragEnterEvent *ev)
{
	try
	{
		//Trace T("RowDDTableView::dragEnterEvent");
		if (ev->mimeData()->hasText())
		{
			ev->setDropAction(Qt::MoveAction);
			ev->accept();
		}
		else
			ev->ignore();
	}
	CATCH_EXCEPTION("RowDDTableView::dragEnterEvent()");
}

void RowDDTableView::dragMoveEvent(QDragMoveEvent *ev)
{
	try
	{
		//Trace T("RowDDTableView::dragMoveEvent");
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
	CATCH_EXCEPTION("RowDDTableView::dragMoveEvent()");
}

void RowDDTableView::dropEvent(QDropEvent *ev)
{
	try
	{
		//Trace T("RowDDTableView::dropEvent");
		if (ev->mimeData()->hasText())
		{
			ev->setDropAction(Qt::MoveAction);
			setRowBackgroundColor(rowAt(ev->pos().y()), drop_color);
			prev_row = -1;
			ev->accept();
		}
		else
			ev->ignore();
	}
	CATCH_EXCEPTION("RowDDTableView::dropEvent()");
}

void RowDDTableView::mousePressEvent(QMouseEvent* ev)
{
	try
	{
		//Trace T("RowDDTableView::mousePressEvent");
		if(ev->button() == Qt::LeftButton)
			prev_row = rowAt(ev->pos().y());

		QTableView::mousePressEvent(ev);
	}
	CATCH_EXCEPTION("RowDDTableView::mousePressEvent()");
}

void RowDDTableView::mouseMoveEvent(QMouseEvent* ev)
{
	try
	{
		//Trace T("RowDDTableView::mouseMoveEvent");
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
	CATCH_EXCEPTION("RowDDTableView::mouseMoveEvent()");
}

void RowDDTableView::setRowBackgroundColor(int row, QColor color)
{
	try
	{
		//Trace T(QString("RowDDTableView::setRowBackgroundColor row %1").arg(row).toStdString());
		if((row >= 0) && (row < model()->rowCount()))
		{
			for(int i = 0, end = model()->columnCount(); i < end; ++i)
				model()->setData(model()->index(row, i), QBrush(color), Qt::BackgroundRole);
		}
	}
	CATCH_EXCEPTION("RowDDTableView::setRowBackgroundColor()");
}

void RowDDTableView::setDragHighlightColor(QColor color)
{
	//Trace T("RowDDTableView::setDragHighlightColor");
	drag_color = color;
}
void RowDDTableView::setDropBackgroundColor(QColor color)
{
	//Trace T("RowDDTableView::setDropBackgroundColor");
	drop_color = color;
}