#include "multi_delegate.h"
#include "MultiComboBox.h"
#include "../common_functions/instruments.h"
#include <windows.h>


bool HexLineEdit::checkText()
{
	QRegExp rx("^[0][x].*");
	int base; 
	rx.exactMatch(text()) ? base =	16 : base = 10;
	value = text().toInt(&isValid,base);
	if(!isValid || value<minVal || value>maxVal)
	{
		setText("0x"+QString::number(minVal,16));
		QMessageBox msg(QMessageBox::Critical,"Ошибка ввода данных","Ограничения: от 0x"+QString::number(minVal,16)+" до 0x"+QString::number(maxVal,16));
		msg.setFont(instruments::firstFont());
		msg.exec();
		value = minVal;
		return false;
	}
	else
		return true;
}

QWidget* MultiDelegate::createEditor(QWidget *parent, const QStyleOptionViewItem &/*option*/,
                          const QModelIndex &index) const
{	
	for(int j=0; j<data->count();j++)
	{
		if(data->at(j) == QVariant()||data->at(j) == "")
			data->replace(j,index.model()->data(index.model()->index(j,index.column())));
	}
	int i = paramSingleMode ? paramIndex : index.row();
	if(params->at(i)->mask.count()>0)
	{
		if(maskMode)
			return createLineEditEditor(parent,static_mask->at(index.row())->getInputMask(),static_mask->at(index.row())->getValidator(),static_mask->at(index.row())->desc);
		QString control_val = data->at(params->at(i)->dependence).toString();
		if(!params->at(i)->mask.contains(control_val))
		{
			QMessageBox msg(QMessageBox::Critical,"Ошибка ввода данных","Выберите значение "+params->at(params->at(i)->dependence)->name);
			msg.setFont(instruments::firstFont());
			msg.exec();
			return NULL;
		}
		QList<ParamMask*> dep_val = params->at(i)->mask[control_val];
		if(dep_val.count()>1)
		{
			emit needShowTable(params->at(i),data->at(i),control_val);
			return NULL;
		}
		return createLineEditEditor(parent,dep_val.at(0)->getInputMask(),dep_val.at(0)->getValidator(),dep_val.at(0)->desc);
	}
	if(params->at(i)->matrix_params.count()>0)
	{
		emit needShowTable(params->at(i),data->at(i),"");
		return NULL;
	}
	if(params->at(i)->fix_values.count()!=0)
	{
		MultiComboBox *editor = new MultiComboBox(parent);
		editor->setToolTip("Выберите значение из списка");
		return editor;
	}
	if(params->at(i)->param_type == "булево")
	{
		QComboBox *editor = new QComboBox(parent);
		editor->setToolTip("Выберите значение из списка");
		editor->insertItem(0,"Ложь");
		editor->insertItem(1,"Истина");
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
		/*if(data->at(i) != "")
		{
		rx.exactMatch(data->at(i).toString()) ? base =	16 : base = 10;
		editor->setText(QString::number(index.data(i).toInt(), base).toUpper());*/
		/*}
		else if(params->at(i)->default_value != "")
			{
				rx.exactMatch(params->at(i)->default_value) ? base =	16 : base = 10;
				editor->setText(QString::number(params->at(i)->default_value.toInt(), base).toUpper());
			}*/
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
			editor->setToolTip("Введите значение в пределах от "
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
	return new QLineEdit(parent);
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
		QString control_val = data->at(params->at(i)->dependence).toString();
		if(params->at(i)->mask[control_val].count()>1)
			return;
		QLineEdit *lineedit = static_cast<QLineEdit*>(editor);
		lineedit->setText(QString::number(index.data(i).toInt(),16));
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
		QList<ParamMask*>* dep_list;
		QString control_val = data->at(params->at(i)->dependence).toString();
		int j=0;
		if(maskMode)
		{
			dep_list = static_mask;
			j=index.row();
		}
		else
			dep_list = &params->at(i)->mask[control_val];
		if(!maskMode&&(dep_list->count()>1))
			return;

		QLineEdit *lineedit = static_cast<QLineEdit*>(editor);
		QString in_data=lineedit->text();
		if(!QRegExp(dep_list->at(j)->getValidator()).exactMatch(lineedit->text()))
		{
			in_data = dep_list->at(j)->defaultValue;
			data->replace(index.row(),in_data);
		}
		else
			data->replace(index.row(),in_data.toInt(0,16));
		model->setData(index,in_data, Qt::EditRole);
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
	static_mask->clear();
	//rowsInputMask->clear();
	//rowsValidator->clear();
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
	int r = index.row();
	if(!dep_map.contains(r))
		return;
	int dep_ind = dep_map.value(r);
	QModelIndex tmp_index = model->index(dep_ind,index.column());
	QList<ParamMask*> tmp_mask = params->at(dep_ind)->mask.value(index.data().toString());
	QString value="";
	if(tmp_mask.count()==1)
		value = tmp_mask.at(0)->defaultValue;
	model->setData(tmp_index,value);
	data->replace(dep_ind,value.toInt(0,16));
	/*if(!paramSingleMode)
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
	rowsValidator->replace(r,param_mask->getValidator());*/
}

void MultiDelegate::adjustDataLenght(int row)
{
	if(row>data->count())
	{
		data->push_back(QVariant());
		//rowsInputMask->push_back("");
		//rowsValidator->push_back(".*");

	}
	else
	{
		data->removeAt(row);
		//rowsInputMask->removeAt(row);
		//rowsValidator->removeAt(row);
	}
}
void MultiDelegate::setStaticMask(QList<ParamMask*>* mask_list)
{
	static_mask = mask_list;
	maskMode = true;
}
void MultiDelegate::addDepend(int ctrl_index, int dep_index)
{
	dep_map.insert(ctrl_index,dep_index);
}
QLineEdit* MultiDelegate::createLineEditEditor(QWidget* parent,QString input_mask, QString validator, QString toolTip)
{
	QLineEdit* editor = new QLineEdit(parent);
	if(input_mask!="")
		editor->setInputMask(input_mask);
	if(validator!="")
		editor->setValidator(new QRegExpValidator(QRegExp(validator),parent));
	if(toolTip!="")
		editor->setToolTip(toolTip);
	return editor;
}