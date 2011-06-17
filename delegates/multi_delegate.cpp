#include "multi_delegate.h"
#include "table_for_delegate.h"

QWidget* MultiDelegate::createEditor(QWidget *parent, const QStyleOptionViewItem &/*option*/,
                          const QModelIndex &index) const
{
	int n = params[index.row()]->matrix_params.count();
	if(n>0)
	{
		TableForDelegate *editor = new TableForDelegate(parent, n);
		return editor;
	}
	if(params[index.row()]->value.count()!=0)
	{
		QComboBox *editor = new QComboBox(parent);
		editor->setToolTip("¬ыберите значение из списка");
		return editor;
	}
	if(params[index.row()]->param_type == "целое")
	{
		QSpinBox *editor = new QSpinBox(parent);
		editor->setMinimum(params[index.row()]->leftlimit.toInt());
		editor->setMaximum(params[index.row()]->rightlimit.toInt());
		editor->setSingleStep(params[index.row()]->step.toInt());
		editor->setToolTip("¬ведите значение в пределах от "
						   +params[index.row()]->leftlimit+" до "
						   +params[index.row()]->rightlimit+" с точностью до "
						   +params[index.row()]->step);
		editor->setValue(params[index.row()]->default_value.toInt());
		return editor;
	}
	if(params[index.row()]->param_type == "дробное")
	{
		QDoubleSpinBox *editor = new QDoubleSpinBox(parent);
		editor->setMinimum(params[index.row()]->leftlimit.toDouble());
		editor->setMaximum(params[index.row()]->rightlimit.toDouble());
		editor->setSingleStep(params[index.row()]->step.toDouble());
		editor->setToolTip("¬ведите значение в пределах от "
						   +params[index.row()]->leftlimit+" до "
						   +params[index.row()]->rightlimit+" с точностью до "
						   +params[index.row()]->step);
		editor->setValue(params[index.row()]->default_value.toDouble());
		return editor;
	}

	QLineEdit* editor = new QLineEdit(parent);
	editor->setText(params[index.row()]->default_value);
	return editor;
}

void MultiDelegate::setEditorData(QWidget *editor, const QModelIndex &index) const
{
	if(params[index.row()]->matrix_params.count()>0 && params[index.row()]->key)
	{
		TableForDelegate *tableFD = static_cast<TableForDelegate*>(editor);
		tableFD->setData(params[index.row()]);
	}
	else
		if(params[index.row()]->value.count()!=0)
		{
			QComboBox *comboBox = static_cast<QComboBox*>(editor);
			comboBox->insertItems(0,params[index.row()]->value);
			comboBox->setCurrentIndex(params[index.row()]->default_value.toInt());
		}
}

void MultiDelegate::setModelData(QWidget *editor, QAbstractItemModel *model,
                  const QModelIndex &index) const
{
	if(params[index.row()]->matrix_params.count()>0)
	{
		TableForDelegate *tableFD = static_cast<TableForDelegate*>(editor);
		tableFD->show();
		model->setData(index,tableFD->returnData(),Qt::EditRole);
	}
	else
	{
		if(params[index.row()]->value.count()!=0)
		{
			QComboBox *comboBox = static_cast<QComboBox*>(editor);
			model->setData(index, comboBox->currentText(), Qt::EditRole);
		}
		else
		{
			if(params[index.row()]->param_type == "целое")
			{
				QSpinBox *spinbox = static_cast<QSpinBox*>(editor);
				model->setData(index,spinbox->value(), Qt::EditRole);
			}
			else
			{
				if(params[index.row()]->param_type == "дробное")
				{
					QDoubleSpinBox *spinbox = static_cast<QDoubleSpinBox*>(editor);
					model->setData(index,spinbox->value(), Qt::EditRole);
				}
				else
				{
					QLineEdit *lineedit = static_cast<QLineEdit*>(editor);
					model->setData(index,lineedit->text(), Qt::EditRole);
				}
			}
		}
	}
}

void MultiDelegate::updateEditorGeometry(QWidget *editor,
    const QStyleOptionViewItem &option, const QModelIndex &/*index*/) const
{
	 editor->setGeometry(option.rect);
}

void MultiDelegate::setParam(com_param *param)
{
	params.push_back(param);
}

void MultiDelegate::clearParams()
{
	params.clear();
}