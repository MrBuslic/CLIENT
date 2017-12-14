#include "multi_delegate.h"
#include "../common_functions/instruments.h"
#include "../logs/logs_model.h"
#include <windows.h>


bool HexLineEdit::checkText()
{
	try
	{
		//Trace T("HexLineEdit::checkText");
		value = text().toLongLong(&isValid,0);
		if(!isValid || (value < minVal) || (value > maxVal))
		{
			QString val = QString("0x%1").arg(minVal, 0, 16);
			setText(val);
			QMessageBox msg(QMessageBox::Critical, "Ошибка ввода данных", QString("Ограничения: от %1 до 0x%2").arg(val).arg(maxVal, 0, 16));
			msg.setFont(instruments::mainFont());
			msg.exec();
			value = minVal;
			return false;
		}
		else
			return true;
	}
	CATCH_EXCEPTION("HexLineEdit::checkText()");
	return false;
}

QWidget* MultiDelegate::createEditor(QWidget *parent, const QStyleOptionViewItem &/*option*/,
                          const QModelIndex &index) const
{	
	try
	{
		//Trace T(QString("MultiDelegate::createEditor index %1").arg(index.row()).toStdString());
		for(int j = 0, end = data->count(); j < end; ++j)
		{
			if((data->at(j) == QVariant()) || (data->at(j) == ""))
				data->replace(j, index.model()->index(j, index.column()).data());
		}
		int i = paramSingleMode ? paramIndex : index.row();
		if(params->at(i)->mask.count() > 0)
		{
			if(maskMode)
				return createLineEditEditor(parent, static_mask.at(index.row())->getInputMask(), 
			static_mask.at(index.row())->getValidator(), static_mask.at(index.row())->getDescription());
			/*if(!paramSingleMode)
				control_val = data->at(params->at(i)->dependence).toString();*/
			if(!params->at(i)->mask.contains(rows_mask_map.value(index.row())))
			{
				QMessageBox msg(QMessageBox::Critical,"Ошибка ввода данных","Выберите значение "+params->at(params->at(i)->dependence)->name);
				msg.setFont(instruments::mainFont());
				msg.exec();
				return NULL;
			}
			QList<ParamMask*> dep_val = params->at(i)->mask[rows_mask_map.value(index.row())];
			if(dep_val.count() > 1)
			{
				emit needShowTable(params->at(i), data->at(index.row()) ,rows_mask_map.value(index.row()));
				return NULL;
			}
			return createLineEditEditor(parent, dep_val[0]->getInputMask(), dep_val[0]->getValidator(), dep_val[0]->getDescription());
		}
		if(params->at(i)->matrix_params.count() > 0)
		{
			emit needShowTable(params->at(i), data->at(i), "");
			return NULL;
		}
		if(params->at(i)->fix_values.count() || (params->at(i)->param_type == "булево"))
		{
			MyComboBox *editor = new MyComboBox(parent);
			editor->setToolTip("Выберите значение из списка");
			return editor;
		}
		if(params->at(i)->param_type == "целое")
		{
			//instruments::setKeyBoardLanguage("eng");
			HexLineEdit* editor = new HexLineEdit(parent);
			if(!params->at(i)->leftlimit.isEmpty())
			{
				long long min_val = params->at(i)->leftlimit.toLongLong(0, 0);
				editor->setMinValue((params->at(i)->left_include) ? min_val : min_val + 1);
			}
			if(!params->at(i)->rightlimit.isEmpty())
			{
				long long max_val = params->at(i)->rightlimit.toLongLong(0, 0);
				editor->setMaxValue((params->at(i)->right_include) ? max_val : max_val - 1);
			}

			if (data->at(i) != QVariant())
				editor->setText(QString::number(data->at(i).toInt()));

			else if (params->at(i)->default_value != QVariant())
				editor->setText(QString::number(params->at(i)->default_value.toInt()));

			return editor;
		}
		if(params->at(i)->param_type == "вещественное")
		{
			QDoubleSpinBox *editor = new QDoubleSpinBox(parent);
			double step = (params->at(i)->step.isEmpty()) ? 0.01 : params->at(i)->step.toDouble();
			editor->setSingleStep(step);

			if(!params->at(i)->leftlimit.isEmpty())
			{
				double min_val = params->at(i)->leftlimit.toDouble();
				editor->setMinimum((params->at(i)->left_include) ? min_val : min_val + step);
			}

			if(!params->at(i)->rightlimit.isEmpty())
			{
				double max_val = params->at(i)->rightlimit.toDouble();
				editor->setMaximum((params->at(i)->right_include) ? max_val : max_val - step);
			}
			editor->setToolTip(params->at(i)->description.isEmpty() ? QString("Введите значение в пределах от %1 до %2 с точностью до %3")
																	  .arg(params->at(i)->leftlimit)
																	  .arg(params->at(i)->rightlimit)
																	  .arg(params->at(i)->step) 
																	 : params->at(i)->description
							  );

			if(data->at(i) != QVariant())
				editor->setValue(data->at(i).toDouble());

			else if(params->at(i)->default_value != QVariant())
					editor->setValue(params->at(i)->default_value.toDouble());

			return editor;
		}
	}
	CATCH_EXCEPTION("MultiDelegate::createEditor()");
	return new QLineEdit(parent);
}

void MultiDelegate::setEditorData(QWidget *editor, const QModelIndex &index) const
{
	try
	{
		//Trace T(QString("MultiDelegate::setEditorData index %1").arg(index.row()).toStdString());
		int i = paramSingleMode ? paramIndex : index.row();

		if(params->at(i)->matrix_params.count() > 0)
			return;

		if(params->at(i)->mask.count() > 0)
		{
			if(params->at(i)->mask[rows_mask_map.value(index.row())].count() > 1)
				return;

			return static_cast<QLineEdit*>(editor)->setText(QString::number(index.data(i).toInt(), 16));
		}
		if(params->at(i)->fix_values.count())
		{
			//instruments::setKeyBoardLanguage("rus");
			MyComboBox *combobox = static_cast<MyComboBox*>(editor);
			combobox->insertItems(0, params->at(i)->fix_values);
			return combobox->setCurrentIndex(combobox->findText(index.data().toString()));
		}
		if(params->at(i)->param_type == "булево")
		{
			MyComboBox *combobox = static_cast<MyComboBox*>(editor);
			combobox->insertItem(0, "Ложь");
			combobox->insertItem(1, "Истина");
			return combobox->setCurrentIndex(combobox->findText(index.data().toString()));
		}
		if(params->at(i)->param_type == "целое")
			return static_cast<HexLineEdit*>(editor)->setText(index.data().toString());

		if(params->at(i)->param_type == "вещественное")
			return static_cast<QDoubleSpinBox*>(editor)->setValue(index.data().toDouble());

		static_cast<QLineEdit*>(editor)->setText(index.data().toString());
	}
	CATCH_EXCEPTION("MultiDelegate::setEditorData()");
}

void MultiDelegate::setModelData(QWidget *editor, QAbstractItemModel *model,
                  const QModelIndex &index) const
{
	try
	{
		//Trace T(QString("MultiDelegate::setModelData index %1").arg(index.row()).toStdString());
		int i = paramSingleMode ? paramIndex : index.row();
		if(params->at(i)->matrix_params.count() > 0)
			return; 

		if(params->at(i)->mask.count() > 0)
		{
			QList<ParamMask*> dep_list;
			int j = 0;

			if(maskMode)
			{
				dep_list = static_mask;
				j = index.row();
			}
			else
				dep_list = params->at(i)->mask[rows_mask_map.value(index.row())];

			if(!maskMode && (dep_list.count() > 1))
				return;

			QLineEdit *lineedit = static_cast<QLineEdit*>(editor);
			QString in_data=lineedit->text();

			if(!QRegExp(dep_list.at(j)->getValidator()).exactMatch(lineedit->text()))
			{
				in_data = dep_list.at(j)->getDefaultVal();
				data->replace(index.row(), QVariant(in_data));
			}
			else
				data->replace(index.row(), in_data.toInt(0,16));

			model->setData(index, in_data, Qt::EditRole);
			return 	emit changeData(model, index);
		}

		if(params->at(i)->fix_values.count())
		{
			MyComboBox *comboBox = static_cast<MyComboBox*>(editor);
			QString tmp_str = comboBox->currentText();
			
			//QStringList tmp_list = tmp_str.split(comboBox->getSplitter()); //Для мульти-комбобокса надо
			/*if(tmp_list.count()==1)
				data->replace(index.row(),tmp_list.at(0));
			else
				data->replace(index.row(),tmp_list);*/
			data->replace(index.row(), tmp_str);
			if(params->at(i)->param_type == "строка")
				tmp_str = QString("\"%1\"").arg(tmp_str);
			model->setData(index, tmp_str, Qt::EditRole);
			return emit changeData(model, index);
		}

		if(params->at(i)->param_type == "булево")
		{
			MyComboBox* combobox = static_cast<MyComboBox*>(editor);
			data->replace(index.row(), combobox->currentIndex() == 1);
			model->setData(index, combobox->currentText(), Qt::EditRole);
			return emit changeData(model, index);
		}

		if(params->at(i)->param_type == "целое")
		{
			HexLineEdit *lineedit = static_cast<HexLineEdit*>(editor);
			lineedit->checkText();
			data->replace(index.row(), lineedit->getValue());
			model->setData(index, lineedit->text(), Qt::EditRole);
			return emit changeData(model, index);
		}

		if(params->at(i)->param_type == "вещественное")
		{
			QDoubleSpinBox *spinbox = static_cast<QDoubleSpinBox*>(editor);
			data->replace(index.row(), spinbox->value());
			model->setData(index, spinbox->text().replace(QRegExp("\\D"), "."), Qt::EditRole);
			return emit changeData(model, index);
		}

		QLineEdit *lineedit = static_cast<QLineEdit*>(editor);
		data->replace(index.row(), lineedit->text());
		QString text = lineedit->text();
		bool contain_quotes = QRegExp("^\".*\"$").exactMatch(text);
		model->setData(index, (contain_quotes ? text : QString("\"%1\"").arg(text)), Qt::EditRole);
		emit changeData(model, index);
	}
	CATCH_EXCEPTION("MultiDelegate::setModelData()");
}

void MultiDelegate::updateEditorGeometry(QWidget *editor,
    const QStyleOptionViewItem &option, const QModelIndex &index) const
{	
	try
	{
		//Trace T(QString("MultiDelegate::updateEditorGeometry index %1").arg(index.row()).toStdString());
		int i = paramSingleMode ? paramIndex : index.row();
		if(params->at(i)->fix_values.count())
		{			
			MyComboBox *combobox = static_cast<MyComboBox*>(editor);
			combobox->setSizeAdjustPolicy(MyComboBox::AdjustToContents);
			combobox->setMinimumWidth(option.rect.width());
		}
		editor->setGeometry(option.rect);
	}
	CATCH_EXCEPTION("MultiDelegate::updateEditorGeometry()");
}

void MultiDelegate::setParam(QList<com_param*>* _params)
{
	try
	{
		//Trace T("MultiDelegate::setParam");
		data->clear();
		static_mask.clear();
		rows_dep.clear();
		rows_mask_map.clear();

		params = _params;

		//if(!paramSingleMode)
			for(int i = 0, end = params->count(); i < end;++i)
				data->push_back(QVariant());
	}
	CATCH_EXCEPTION("MultiDelegate::setParam()");
}

void MultiDelegate::setDefaultData(QAbstractItemModel* model, const QVariantList& values)
{
	try
	{
		//Trace T(QString("MultiDelegate::setDefaultData values %1").arg(instruments::variantListToString(values)).toStdString());
		if(paramSingleMode)
			for(int i = data->count(), end = values.count(); i < end;)
				adjustDataLenght(++i);

		for(int i = 0, end = values.count(); i < end; ++i)
		{
			data->replace(i, values[i]);
			if(paramSingleMode)
				emit changeData(model, model->index(i, paramIndex));
		}
	}
	CATCH_EXCEPTION("MultiDelegate::setDefaultData()");
}

QVariantList MultiDelegate::returnData() const
{
	return *data.get();
}

void MultiDelegate::setData(QAbstractItemModel *model, const QModelIndex& index, QVariant value, QVariantList dataToModel)
{
	try
	{
		data->replace(index.row(), value);
		model->setData(index, (dataToModel.count() ? instruments::variantListToString(dataToModel) : ""), Qt::EditRole);
		return emit changeData(model, index);
	}
	CATCH_EXCEPTION("MultiDelegate::setData()");
}

void MultiDelegate::setRowMask(QAbstractItemModel* model,const QModelIndex& index)
{
	try
	{
		//Trace T(QString("MultiDelegate::setRowMask index %1").arg(index.row()).toStdString());
		if(!paramSingleMode && !rows_dep.contains(index.row()))
			return;

		int row_ind = paramIndex;
		int dep_row_ind = index.row();
		int col_ind = paramIndex;
		QString ctrl_val = index.data().toString();

		if(!paramSingleMode)
		{
			row_ind = rows_dep.value(index.row());
			col_ind = index.column();
			dep_row_ind = row_ind;
		}

		setControlValueOutSide(dep_row_ind,ctrl_val);
		QModelIndex tmp_index = model->index(dep_row_ind,col_ind);
		QList<ParamMask*> tmp_mask = params->at(row_ind)->mask.value(ctrl_val);
		QString value = "";
		if(tmp_mask.count() == 1)
		{
			value = QString("0x%1").arg(data->at(dep_row_ind).toInt(), 0, 16);

			if(!QRegExp(tmp_mask.at(0)->getValidator()).exactMatch(value))
				value = tmp_mask.at(0)->getDefaultVal();

			model->setData(tmp_index, value);
			data->replace(dep_row_ind, value.toInt(0, 16));
		}
		else
		{
			QVariantList tmp_list = data->at(dep_row_ind).toList();
			if(tmp_list.count() != tmp_mask.count())
			{
				model->setData(tmp_index, "");
				data->replace(dep_row_ind, "");
			}
			else
			{
				bool flag = true;
				for(int i = 0, end = tmp_list.count(); i < end; ++i)
				{
					value = QString("0x%1").arg(tmp_list[i].toInt(), 0, 16);
					if(!QRegExp(tmp_mask[i]->getValidator()).exactMatch(value))
					{
						flag=false;
						break;
					}
				}
				if(flag)
				{
					model->setData(tmp_index, instruments::variantListToString(tmp_list));
					data->replace(dep_row_ind, tmp_list);
				}
			}
		}
	}
	CATCH_EXCEPTION("MultiDelegate::setRowMask()");
}

void MultiDelegate::adjustDataLenght(int row)
{
	try
	{
		//Trace T(QString("MultiDelegate::adjustDataLenght row %1").arg(row).toStdString());
		if(row>data->count())
		{
			rows_mask_map.insert(data->count(), "");
			data->push_back(QVariant());
		}
		else
		{
			data->removeAt(row);
			rows_mask_map.remove(row);
		}
	}
	CATCH_EXCEPTION("MultiDelegate::adjustDataLenght()");
}
void MultiDelegate::setStaticMask(QList<ParamMask*> mask_list)
{
	//Trace T("MultiDelegate::setStaticMask");
	static_mask = mask_list;
	maskMode = true;
}
void MultiDelegate::setControlValueOutSide(int row, QString ctrl_val)
{
	//Trace T(QString("MultiDelegate::setControlValueOutSide row %1 ctrl_val %2").arg(row).arg(ctrl_val).toStdString());
	rows_mask_map.insert(row, ctrl_val);
}
void MultiDelegate::setRowsDependent(int row, int dep_row)
{
	//Trace T(QString("MultiDelegate::setRowsDependent row %1 dep_row %2").arg(row).arg(dep_row).toStdString());
	rows_dep.insert(row, dep_row);
}
QLineEdit* MultiDelegate::createLineEditEditor(QWidget* parent, QString input_mask, QString validator, QString toolTip)
{
	try
	{
		//Trace T(QString("MultiDelegate::createLineEditEditor input_mask %1 validator %2").arg(input_mask).arg(validator).toStdString());
		QLineEdit* editor = new QLineEdit(parent);

		if(!input_mask.isEmpty())
			editor->setInputMask(input_mask);

		if(!validator.isEmpty())
			editor->setValidator(new QRegExpValidator(QRegExp(validator),parent));

		if(!toolTip.isEmpty())
			editor->setToolTip(toolTip);

		return editor;
	}
	CATCH_EXCEPTION("MultiDelegate::createLineEditEditor()");
	return NULL;
}