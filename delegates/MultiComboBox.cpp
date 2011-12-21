//////////////////////////////////////////////////////////////////////////////////////////
// Code to create a QComboBox where multiple items can be selected
// This code comes with no warranty of any kind, use at your own risk

#include "MultiComboBox.h"
#include <QtCore/QModelIndex>
#include <QtCore/QEvent>
#include <QtGui/QMouseEvent>
#include <QAbstractItemModel>
#include <QtGui/QAbstractItemView>

MultiComboBox::MultiComboBox(QWidget* parent): QComboBox(parent),defaultItemsCount(0)
{
    splitter = "|";
//    view()->viewport()->installEventFilter(this);
    selectModel = new QItemSelectionModel(model());
    view()->setSelectionModel(selectModel);
    view()->setSelectionMode(QAbstractItemView::SingleSelection);
};

void MultiComboBox::hidePopup()
{
    if (skipNextHide)
      skipNextHide = false;
    else
        QComboBox::hidePopup();
}

void MultiComboBox::showPopup()
{
    if(defaultItemsCount==0)
        defaultItemsCount = model()->rowCount();
    if(model()->rowCount()>defaultItemsCount)
        removeItem(model()->rowCount()-1);
    mi_list.clear();
    QComboBox::showPopup();
}

bool MultiComboBox::eventFilter(QObject *obj, QEvent *ev)
{
    QMouseEvent* m = static_cast<QMouseEvent*>(ev);
    QModelIndex index = view()->indexAt(m->pos());
    QRect vrect = view()->visualRect(index);

    if(ev->type() == QEvent::MouseButtonPress && vrect.contains(m->pos()))
    {
        if(m->modifiers() == Qt::ControlModifier)
        {
                skipNextHide = true;
                if(!mi_list.removeOne(index))
                    mi_list.append(index);
                if(!(model()->rowCount()>defaultItemsCount)&&mi_list.count()>1)
                    addItem("");
                updateSelection();
        }
        else
        {
             mi_list.clear();
             mi_list.append(index);
             setCurrentText();
        }

        return false;
    }
    else
    {
      updateSelection();
      bool ret =  QComboBox::eventFilter(obj, ev);
      if(model()->rowCount()==defaultItemsCount+1)
      {
          setCurrentText();
          setCurrentIndex(defaultItemsCount);
      }
      return ret;
    }
};

void MultiComboBox::updateSelection()
{
     foreach(QModelIndex index, mi_list)
         selectModel->select(index,QItemSelectionModel::Select);
}

void MultiComboBox::setCurrentText()
{
    QStringList tmp_list;
    foreach(QModelIndex index, mi_list)
        tmp_list.append(itemText(index.row()));
    tmp_list.sort();
    setItemText(defaultItemsCount,tmp_list.join(splitter));
}

void MultiComboBox::setSplitter(QString _splitter)
{
    splitter = _splitter;
}
QString MultiComboBox::getSplitter()
{
	return splitter;
}
void MultiComboBox::setSelectionMode(SelectionMode mode)
{
	if(mode == SelectionMode::Multi)
		view()->viewport()->installEventFilter(this);
	else
		view()->viewport()->installEventFilter(this->parent());
}
