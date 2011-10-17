#include "multi_delegate.h"
#include "MultiComboBox.h"
#include "../common_functions/instruments.h"
#include <windows.h>

QWidget* MultiDelegate::createEditor(QWidget *parent, const QStyleOptionViewItem &/*option*/,
                          const QModelIndex &index) const
{	
	for(int i=0; i<data->count();i++)
	{
		if(data->at(i) == QVariant()||data->at(i) == "")
			data->replace(i,index.model()->data(index.model()->index(i,index.column())));
	}
	int i = paramSingleMode ? paramIndex : index.row();
	
	if(params->at(i)->mask.count()>0)
	{
		QLineEdit* editor = new QLineEdit(parent);
		editor->setValidator(new QRegExpValidator(QRegExp(rowsValidator->at(index.row())),parent));
		editor->setInputMask(rowsInputMask->at(index.row()));
		return editor;
	}
	if(params->at(i)->matrix_params.count()>0)
	{
		emit needShowTable(params->at(i),data->at(i));
		return NULL;
	}
	if(params->at(i)->fix_values.count()!=0)
	{
		MultiComboBox *editor = new MultiComboBox(parent);
		editor->setToolTip("¬ыберите значение из списка");
		return editor;
	}
	if(params->at(i)->param_type == "булево")
	{
		QComboBox *editor = new QComboBox(parent);
		editor->setToolTip("¬ыберите значение из списка");
		editor->insertItem(0,"Ћожь");
		editor->insertItem(1,"»стина");
		return editor;
	}
	if(params->at(i)->param_type == "целое")
	{
		QRegExp rx("^[0][x].*");
		int base;
		instruments::setKeyBoardLanguage("eng");
		HexLineEdit* editor = new HexLineEdit(parent);
		if(params->at(i)->leftlimit!="")
		{
			rx.exactMatch(params->at(i)->leftlimit) ? base =	16 : base = 10;
			editor->setMinValue(params->at(i)->leftlimit.toInt(0,base));
		}
		if(params->at(i)->rightlimit!="")
		{
			rx.exactMatch(params->at(i)->rightlimit) ? base =	16 : base = 10;
			editor->setMaxValue(params->at(i)->rightlimit.toInt(0,base));
		}
		if(data->at(i) != "")
		{
			rx.exactMatch(data->at(i).toString()) ? base =	16 : base = 10;
			editor->setText(QString::number(index.data(i).toInt(), base).toUpper());
		}
		else if(params->at(i)->default_value != "")
			{
				rx.exactMatch(params->at(i)->default_value) ? base =	16 : base = 10;
				editor->setText(QString::number(params->at(i)->default_value.toInt(), base).toUpper());
			}
		return editor;
	}
	if(params->at(i)->param_type == "вещественное")
	{
		QDoubleSpinBox *editor = new QDoubleSpinBox(parent);
		if(params->at(i)->leftlimit!="")
			editor->setMinimum(params->at(i)->leftlimit.toDouble());
		if(params->at(i)->rightlimit!="")
			editor->setMaximum(params->at(i)->rightlimit.toDouble());
		if(params->at(i)->step!="")
			editor->setSingleStep(params->at(i)->step.toDouble());
		else
			editor->setSingleStep(0.01);
		if(params->at(i)->description == "")
			editor->setToolTip("¬ведите значение в пределах от "
						   +params->at(i)->leftlimit+" до "
						   +params->at(i)->rightlimit+" с точностью до "
						   +params->at(i)->step);
		else
			editor->setToolTip(params->at(i)->description);
		if(data->at(i) != "")
			editor->setValue(data->at(i).toInt());
		else
			if(params->at(i)->default_value != "")
				editor->setValue(params->at(i)->default_value.toDouble());
		return editor;
	}

	QLineEdit* editor = new QLineEdit(parent);
	editor->setText(params->at(i)->default_value);
	return editor;
}

bool MultiDelegate::checkValuesForComboBox(const QString& type,const QStringList& values)
{
	if(values.count()==0)
		return false;
	bool isValid = false;
	if(type == "строка")
		return true;
	if(type == "целое")
	{
		QRegExp rx("^[0][x].*");
		foreach(QString val,values)
		{
			int base; 
			rx.exactMatch(val) ? base =	16 : base = 10;
			val.toInt(&isValid,base);
			if(!isValid)
				break;
		}
	}
	if(type == "вещественное")
	{
		foreach(QString val,values)
		{
			val.toDouble(&isValid);
			if(!isValid)
				break;
		}
	}
	return isValid;
}

void MultiDelegate::setEditorData(QWidget *editor, const QModelIndex &index) const
{
	int i = paramSingleMode ? paramIndex : index.row();
	if(params->at(i)->matrix_params.count()>0)
		return;
	if(params->at(i)->mask.count()>0)
	{
		QLineEdit *lineedit = static_cast<QLineEdit*>(editor);
		lineedit->setText("0x"+QString::number(data->at(index.row()).toInt(),16));
		return ;
	}
	if(params->at(i)->fix_values.count()!=0)
	{
		MultiComboBox *comboBox = static_cast<MultiComboBox*>(editor);
		comboBox->insertItems(0,params->at(i)->fix_values);
		
		return;
	}
	if(params->at(i)->param_type == "булево")
	{
		QComboBox *combobox = static_cast<QComboBox*>(editor);
		combobox->setCurrentIndex(combobox->findText(index.data().toString()));
		return;
	}
	if(params->at(i)->param_type == "целое")
	{
		HexLineEdit *lineedit = static_cast<HexLineEdit*>(editor);
		lineedit->setText(index.data().toString());
		return;
	}
	if(params->at(i)->param_type == "вещественное")
	{
		QDoubleSpinBox *spinbox = static_cast<QDoubleSpinBox*>(editor);
		spinbox->setValue(index.data().toDouble());
		return;
	}
	QLineEdit *lineedit = static_cast<QLineEdit*>(editor);
	lineedit->setText(index.data().toString());

}

void MultiDelegate::setModelData(QWidget *editor, QAbstractItemModel *model,
                  const QModelIndex &index) const
{
	int i = paramSingleMode ? paramIndex : index.row();
	if(params->at(i)->matrix_params.count()>0)
		return; 
	if(params->at(i)->mask.count()>0)
	{
		QLineEdit *lineedit = static_cast<QLineEdit*>(editor);
		data->replace(index.row(),lineedit->text().toInt(0,16));
		model->setData(index,lineedit->text(), Qt::EditRole);
		return 	emit changeData(model,index);
	}
	if(params->at(i)->fix_values.count()!=0)
	{
		MultiComboBox *comboBox = static_cast<MultiComboBox*>(editor);
		QString tmp_str = comboBox->currentText();
		QStringList tmp_list = tmp_str.split(comboBox->getSplitter());
		if(tmp_list.count()==1)
			data->replace(index.row(),tmp_list.at(0));
		else
			data->replace(index.row(),tmp_list);
		model->setData(index, tmp_str, Qt::EditRole);
		return emit changeData(model,index);
	}
	if(params->at(i)->param_type == "булево")
	{
		QComboBox* combobox = static_cast<QComboBox*>(editor);
		data->replace(index.row(),combobox->currentIndex()==1);
		model->setData(index,combobox->currentText(),Qt::EditRole);
		return emit changeData(model,index);
	}
	if(params->at(i)->param_type == "целое")
	{
		HexLineEdit *lineedit = static_cast<HexLineEdit*>(editor);
		lineedit->checkText();
		data->replace(index.row(),lineedit->getValue());
		model->setData(index,lineedit->text(), Qt::EditRole);
		return emit changeData(model,index);
	}
	if(params->at(i)->param_type == "вещественное")
	{
		QDoubleSpinBox *spinbox = static_cast<QDoubleSpinBox*>(editor);
		data->replace(index.row(),spinbox->value());
		model->setData(index,data->at(i), Qt::EditRole);
		return emit changeData(model,index);
	}
	QLineEdit *lineedit = static_cast<QLineEdit*>(editor);
	data->replace(index.row(),lineedit->text());
	model->setData(index,lineedit->text(), Qt::EditRole);
	emit changeData(model,index);
}

void MultiDelegate::updateEditorGeometry(QWidget *editor,
    const QStyleOptionViewItem &option, const QModelIndex &index) const
{
	int i = paramSingleMode ? paramIndex : index.row();
	if(params->at(i)->matrix_params.count()>0)
		return;
	else
		editor->setGeometry(option.rect);
}

void MultiDelegate::setParam(QList<com_param*>* _params)
{
	params = _params;
	data->clear();
	rowsInputMask->clear();
	rowsValidator->clear();
	if(!paramSingleMode)
		for(int i=0;i<params->count();i++)
			data->push_back(QVariant());
}

void MultiDelegate::setDefaultData(QAbstractItemModel* model, const QVariantList& values)
{
	if(paramSingleMode)
		for(int i=data->count(); i<values.count();i++)
			adjustDataLenght(i+1);
	for(int i=0;i<values.count();i++)
	{
		data->replace(i,values.at(i));
		if(paramSingleMode)
			emit changeData(model,model->index(i,paramIndex));
	}
}

QVariantList MultiDelegate::returnData() const
{
	return *data;
}

void MultiDelegate::setData(QAbstractItemModel *model,QVariant value, const QModelIndex& index)
{
	data->replace(index.row(),value);
	return emit changeData(model,index);
}

void MultiDelegate::setRowMask(QAbstractItemModel* model,const QModelIndex& index)
{
	if(!paramSingleMode)
		return;
	int r = index.row();
	QModelIndex tmp_index = model->index(r,paramIndex);
	ParamMask* param_mask = params->at(paramIndex)->mask.value(index.data().toString());
	QString value = "0x"+QString::number(data->at(index.row()).toInt(),16);
	if(!QRegExp(param_mask->getValidator()).exactMatch(value))
		value ="";
	model->setData(tmp_index,value);
	data->replace(r,value.toInt(0,16));
	rowsInputMask->replace(r,param_mask->getInputMask());
	rowsValidator->replace(r,param_mask->getValidator());
}

void MultiDelegate::adjustDataLenght(int row)
{
	if(row>data->count())
	{
		data->push_back(QVariant());
		rowsInputMask->push_back("");
		rowsValidator->push_back(".*");

	}
	else
	{
		data->removeAt(row);
		rowsInputMask->removeAt(row);
		rowsValidator->removeAt(row);
	}
}