#include "time_edit_delegate.h"


TimeEditDelegate::TimeEditDelegate(QObject *parent)
    : QItemDelegate(parent)
{
	connect(this,SIGNAL(changeData(int)),parent,SLOT(commandTimeChanged(int)));
}

QWidget *TimeEditDelegate::createEditor(QWidget *parent,
    const QStyleOptionViewItem &/* option */,
    const QModelIndex &/* index */) const
{
    QTimeEdit *editor = new QTimeEdit(parent);
    editor->setTime(QTime::currentTime());
    editor->setDisplayFormat(tr("HH:mm:ss:zzz"));
    return editor;
}

void TimeEditDelegate::setEditorData(QWidget *editor,
                                    const QModelIndex &index) const
{
    QString value = index.model()->data(index, Qt::EditRole).toString();

    QTimeEdit *timeEdit = static_cast<QTimeEdit*>(editor);
    timeEdit->setTime(QTime::fromString(value,tr("HH:mm:ss:zzz")));
}

void TimeEditDelegate::setModelData(QWidget *editor, QAbstractItemModel *model,
                                   const QModelIndex &index) const
{
    QTimeEdit *timeEdit = static_cast<QTimeEdit*>(editor);
    timeEdit->interpretText();
    timeEdit->time();

    model->setData(index, timeEdit->time().toString(tr("HH:mm:ss:zzz")), Qt::EditRole);
	emit changeData(index.row());
}

void TimeEditDelegate::updateEditorGeometry(QWidget *editor,
    const QStyleOptionViewItem &option, const QModelIndex &/* index */) const
{
    editor->setGeometry(option.rect);
}
