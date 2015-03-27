#include "time_edit_delegate.h"
#include "../logs/logs_model.h"

TimeEditDelegate::TimeEditDelegate(QObject *parent)
    : QItemDelegate(parent)
{
	connect(this,SIGNAL(changeData(int)),parent,SLOT(exeTimeChanged(int)));
}

QWidget *TimeEditDelegate::createEditor(QWidget *parent,
    const QStyleOptionViewItem &/* option */,
    const QModelIndex &/* index */) const
{
	try
	{
		QTimeEdit *editor = new QTimeEdit(parent);
		editor->setTime(QTime::currentTime());
		editor->setDisplayFormat(tr("HH:mm:ss:zzz"));
		return editor;
	}
	CATCH_EXCEPTION("TimeEditDelegate::createEditor()");
	return NULL;
}

void TimeEditDelegate::setEditorData(QWidget *editor,
                                    const QModelIndex &index) const
{
	try
	{
		//Trace T(QString("TimeEditDelegate::setEditorData index %1").arg(index.row()).toStdString());
		QString value = index.model()->data(index, Qt::EditRole).toString();

		QTimeEdit *timeEdit = static_cast<QTimeEdit*>(editor);
		timeEdit->setTime(QTime::fromString(value,tr("HH:mm:ss:zzz")));
	}
	CATCH_EXCEPTION("TimeEditDelegate::createEditor()");
}

void TimeEditDelegate::setModelData(QWidget *editor, QAbstractItemModel *model,
                                   const QModelIndex &index) const
{
	try
	{
		//Trace T(QString("TimeEditDelegate::setModelData index %1").arg(index.row()).toStdString());
		QTimeEdit *timeEdit = static_cast<QTimeEdit*>(editor);
		timeEdit->interpretText();
		timeEdit->time();

		model->setData(index, timeEdit->time().toString(tr("HH:mm:ss:zzz")), Qt::EditRole);
		emit changeData(index.row());
	}
	CATCH_EXCEPTION("TimeEditDelegate::setModelData()");
}

void TimeEditDelegate::updateEditorGeometry(QWidget *editor,
    const QStyleOptionViewItem &option, const QModelIndex &/* index */) const
{
	try
	{
		editor->setGeometry(option.rect);
	}
	CATCH_EXCEPTION("TimeEditDelegate::updateEditorGeometry()");
}
