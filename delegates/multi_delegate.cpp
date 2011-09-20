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
	if(params->at(i)->matrix_params.count()>0)
	{
		emit needShowTable(params->at(i),data->at(i));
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
		///ActivateKeyboardLayout(LoadKeyboardLayoutA("00000409", KLF_ACTIVATE),0);
		instruments::setKeyBoardLanguage("eng");
		HexLineEdit* editor = new HexLineEdit(parent);
		if(params->at(i)->leftlimit!="")
			editor->setMinValue(params->at(i)->leftlimit.toInt(0,16));
		else
			editor->setMinValue(0);
		if(params->at(i)->rightlimit!="")
			editor->setMaxValue(params->at(i)->rightlimit.toInt(0,16));
		else
			editor->setMaxValue(0xFFFF);
		if(data->at(i) != "")
			editor->setText(QString::number(index.data(i).toInt(), 16).toUpper());
		else
			if(params->at(i)->default_value != "")
				editor->setText(QString::number(params->at(i)->default_value.toInt(), 16).toUpper());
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

	QLineEdit* editor = new QLineEdit(parent);
	editor->setText(params->at(i)->default_value);
	return editor;
}

void MultiDelegate::setEditorData(QWidget *editor, const QModelIndex &index) const
{
	int i = paramSingleMode ? paramIndex : index.row();
	if(params->at(i)->matrix_params.count()>0)
		return;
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
		//instruments::setKeyBoardLanguage("eng");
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
		return emit changeData();
	}
	if(params->at(i)->param_type == "булево")
	{
		QComboBox* combobox = static_cast<QComboBox*>(editor);
		data->replace(index.row(),combobox->currentIndex()==1);
		model->setData(index,combobox->currentText(),Qt::EditRole);
		return emit changeData();
	}
	if(params->at(i)->param_type == "целое")
	{
		HexLineEdit *lineedit = static_cast<HexLineEdit*>(editor);
		data->replace(index.row(),lineedit->getValue());
		model->setData(index,lineedit->text(), Qt::EditRole);
		return emit changeData();
	}
	if(params->at(i)->param_type == "вещественное")
	{
		QDoubleSpinBox *spinbox = static_cast<QDoubleSpinBox*>(editor);
		data->replace(index.row(),spinbox->value());
		model->setData(index,data->at(i), Qt::EditRole);
		return emit changeData();
	}
	QLineEdit *lineedit = static_cast<QLineEdit*>(editor);
	data->replace(index.row(),lineedit->text());
	model->setData(index,lineedit->text(), Qt::EditRole);
	emit changeData();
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
	if(!paramSingleMode)
		for(int i=0;i<params->count();i++)
			data->push_back(QVariant());
}
void MultiDelegate::setDefaultData(const QVariantList& values) const
{
	if(paramSingleMode)
	{
		int n = values.count()-data->count();
		for(int i=0; i<n;i++)
			data->push_back(QVariant());
	}
	for(int i=0;i<values.count();i++)
		data->replace(i,values.at(i));
}


QVariantList MultiDelegate::returnData() const
{
	return *data;
}
void MultiDelegate::setData(QVariant value, const QModelIndex& index)
{
	data->replace(index.row(),value);
	return emit changeData();
}
