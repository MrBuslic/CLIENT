#ifndef ROWDDTABLEVIEW_H
#define ROWDDTABLEVIEW_H

#include <QDragEnterEvent>
#include <QTableView>


class RowDDTableView : public QTableView
{
    Q_OBJECT
public:
    RowDDTableView(QWidget *parent=0):QTableView(parent)
    {
        setDragDropMode(QAbstractItemView::DragDrop);
        viewport()->installEventFilter(this);
    }
signals:
    void shiftRows(int old_row, int new_row);
protected:
    void dragEnterEvent(QDragEnterEvent *ev)
    {
        if (ev->mimeData()->hasText())
        {
            ev->setDropAction(Qt::MoveAction);
            ev->accept();
        }
        else
            ev->ignore();
    }
    void dragMoveEvent(QDragMoveEvent *ev)
    {
        if (ev->mimeData()->hasText())
        {
            ev->setDropAction(Qt::MoveAction);
            ev->accept();
        }
        else
            ev->ignore();
    }
    void dropEvent(QDropEvent *ev)
    {
		if (ev->mimeData()->hasText())
		{
			int row = rowAt(ev->pos().y());
			int old_row = ev->mimeData()->text().toInt();
			int prev_row = old_row;
			if(row == -1)
				row = model()->rowCount() - 2;
			if(prev_row > row)
				++prev_row;
			else
			{
				if(row != 0)
					++row;
			}
			model()->insertRow(row);
			for(int col=0; col < model()->columnCount();++col)
			{
				QVariant new_data = model()->data(model()->index(prev_row, col));
				model()->setData(model()->index(row, col),new_data);
			}
			ev->setDropAction(Qt::MoveAction);
			ev->accept();
			model()->removeRow(prev_row);
			emit shiftRows(old_row,row);
		}
		else
			ev->ignore();
    }
    bool eventFilter(QObject *obj, QEvent *ev)
    {
        QMouseEvent* m_ev = static_cast<QMouseEvent*>(ev);
        if((ev->type() == QEvent::MouseButtonPress) && (m_ev->button() == Qt::RightButton))
        {
            int row = rowAt(m_ev->pos().y());
			if(row != -1)
			{
				QMimeData *mimeData = new QMimeData;
				mimeData->setText(QString::number(row));

				QDrag *drag = new QDrag(this);

				drag->setMimeData(mimeData);
				drag->exec(Qt::CopyAction | Qt::MoveAction, Qt::CopyAction);
			}
            return false;
        }
        return QTableView::eventFilter(obj, ev);
    }

};



#endif // ROWDDTABLEVIEW_H
