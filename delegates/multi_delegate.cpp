#include "multi_delegate.h"
#include "table_for_delegate.h"
#include "MultiComboBox.h"
QWidget* MultiDelegate::createEditor(QWidget *parent, const QStyleOptionViewItem &/*option*/,
                          const QModelIndex &index) const
{
	int n = params[index.row()]->matrix_params.count();
	if(n>0)
	{
 		TableForDelegate *editor = new TableForDelegate(parent, n);
		return editor;
	}
	if(params[index.row()]->fix_values.count()!=0)
	{
		MultiComboBox *editor = new MultiComboBox(parent);
		editor->setToolTip("Выберите значение из списка");
		return editor;
	}
	if(params[index.row()]->param_type == "целое")
	{
		QSpinBox *editor = new QSpinBox(parent);
		if(params[index.row()]->leftlimit!="")
			editor->setMinimum(params[index.row()]->leftlimit.toInt());
		if(params[index.row()]->rightlimit!="")
			editor->setMaximum(params[index.row()]->rightlimit.toInt());
		if(params[index.row()]->step!="")
			editor->setSingleStep(params[index.row()]->step.toInt());
		if(params[index.row()]->description == "")
			editor->setToolTip("Введите значение в пределах от "
							   +params[index.row()]->leftlimit+" до "
							   +params[index.row()]->rightlimit+" с точностью до "
							   +params[index.row()]->step);
		if(params[index.row()]->default_value != "")
			editor->setValue(params[index.row()]->default_value.toInt());
		return editor;
	}
	if(params[index.row()]->param_type == "вещественное")
	{
		QDoubleSpinBox *editor = new QDoubleSpinBox(parent);
		if(params[index.row()]->leftlimit!="")
			editor->setMinimum(params[index.row()]->leftlimit.toDouble());
		if(params[index.row()]->rightlimit!="")
			editor->setMaximum(params[index.row()]->rightlimit.toDouble());
		if(params[index.row()]->step!="")
			editor->setSingleStep(params[index.row()]->step.toDouble());
		else
			editor->setSingleStep(0.01);
		if(params[index.row()]->description == "")
			editor->setToolTip("Введите значение в пределах от "
						   +params[index.row()]->leftlimit+" до "
						   +params[index.row()]->rightlimit+" с точностью до "
						   +params[index.row()]->step);
		else
			editor->setToolTip(params[index.row()]->description);
		if(params[index.row()]->default_value != "")
			editor->setValue(params[index.row()]->default_value.toDouble());
		return editor;
	}

	QLineEdit* editor = new QLineEdit(parent);
	editor->setText(params[index.row()]->default_value);
	return editor;
}

void MultiDelegate::setEditorData(QWidget *editor, const QModelIndex &index) const
{
	if(params[index.row()]->matrix_params.count()>0)
	{
		TableForDelegate *tableFD = static_cast<TableForDelegate*>(editor);
		tableFD->setData(params[index.row()]);
	}
	else
	{
		if(params[index.row()]->fix_values.count()!=0)
		{
			MultiComboBox *comboBox = static_cast<MultiComboBox*>(editor);
			comboBox->insertItems(0,params[index.row()]->fix_values);
		}
		else
		{
			if(params[index.row()]->param_type == "целое")
			{
				QSpinBox *spinbox = static_cast<QSpinBox*>(editor);
				spinbox->setValue(index.model()->data(index,Qt::DisplayRole).toInt());
			}
			else
			{
				if(params[index.row()]->param_type == "вещественное")
				{
					QDoubleSpinBox *spinbox = static_cast<QDoubleSpinBox*>(editor);
					spinbox->setValue(index.model()->data(index,Qt::DisplayRole).toDouble());
				}
				else
				{
					QLineEdit *lineedit = static_cast<QLineEdit*>(editor);
					lineedit->setText(index.model()->data(index,Qt::DisplayRole).toString());
				}
			}
		}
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
		if(params[index.row()]->fix_values.count()!=0)
		{
			MultiComboBox *comboBox = static_cast<MultiComboBox*>(editor);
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
				if(params[index.row()]->param_type == "вещественное")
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
