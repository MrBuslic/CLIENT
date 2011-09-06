#include "multi_delegate.h"
#include "table_for_delegate.h"
#include "MultiComboBox.h"
#include "../common_functions/instruments.h"

QWidget* MultiDelegate::createEditor(QWidget *parent, const QStyleOptionViewItem &/*option*/,
                          const QModelIndex &index) const
{	
	for(int i=0; i<params->count();i++)
	{
		if(data->at(i) == QVariant()||data->at(i) == "")
			data->replace(i,index.model()->data(index.model()->index(i,index.column())));
	}
	int i = paramSingleMode ? paramIndex : index.row();
	if(params->at(i)->matrix_params.count()>0)
	{
		emit blocked(true);
		TableForDelegate *editor = new TableForDelegate;
		return editor;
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
		QSpinBox *editor = new QSpinBox(parent);
		if(params->at(i)->leftlimit!="")
			editor->setMinimum(params->at(i)->leftlimit.toInt());
		if(params->at(i)->rightlimit!="")
			editor->setMaximum(params->at(i)->rightlimit.toInt());
		else
			editor->setMaximum(10000);
		if(params->at(i)->step!="")
			editor->setSingleStep(params->at(i)->step.toInt());
		if(params->at(i)->description == "")
			editor->setToolTip("¬ведите значение в пределах от "
							   +params->at(i)->leftlimit+" до "
							   +params->at(i)->rightlimit+" с точностью до "
							   +params->at(i)->step);
		if(data->at(i) != "")
			editor->setValue(data->at(i).toInt());
		else
			if(params->at(i)->default_value != "")
				editor->setValue(params->at(i)->default_value.toInt());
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

void MultiDelegate::setEditorData(QWidget *editor, const QModelIndex &index) const
{
	int i = paramSingleMode ? paramIndex : index.row();
	if(params->at(i)->matrix_params.count()>0)
	{
		TableForDelegate *tableFD = static_cast<TableForDelegate*>(editor);
		tableFD->setData(params->at(i),data->at(i));
		return;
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
		QSpinBox *spinbox = static_cast<QSpinBox*>(editor);
		spinbox->setValue(index.data().toInt());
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
	{
		TableForDelegate *tableFD = static_cast<TableForDelegate*>(editor);
		tableFD->show();
		QVariant tmp = tableFD->returnData();
		data->replace(i,tmp);
		model->setData(index,instruments::variantListToString(data->at(i).toList()),Qt::EditRole);
		emit blocked(false);
		return emit changeData();
	}
	if(params->at(i)->fix_values.count()!=0)
	{
		MultiComboBox *comboBox = static_cast<MultiComboBox*>(editor);
		QString tmp_str = comboBox->currentText();
		QStringList tmp_list = tmp_str.split(comboBox->getSplitter());
		if(tmp_list.count()==1)
			data->replace(i,tmp_list.at(0));
		else
			data->replace(i,tmp_list);
		model->setData(index, tmp_str, Qt::EditRole);
		return emit changeData();
	}
	if(params->at(i)->param_type == "булево")
	{
		QComboBox* combobox = static_cast<QComboBox*>(editor);
		data->replace(i,combobox->currentIndex()==1);
		model->setData(index,combobox->currentText(),Qt::EditRole);
		return emit changeData();
	}
	if(params->at(i)->param_type == "целое")
	{
		QSpinBox *spinbox = static_cast<QSpinBox*>(editor);
		data->replace(i,spinbox->value());
		model->setData(index,data->at(i), Qt::EditRole);
		return emit changeData();
	}
	if(params->at(i)->param_type == "вещественное")
	{
		QDoubleSpinBox *spinbox = static_cast<QDoubleSpinBox*>(editor);
		data->replace(i,spinbox->value());
		model->setData(index,data->at(i), Qt::EditRole);
		return emit changeData();
	}
	QLineEdit *lineedit = static_cast<QLineEdit*>(editor);
	data->replace(i,lineedit->text());
	model->setData(index,data->at(i), Qt::EditRole);
	emit changeData();
}

void MultiDelegate::updateEditorGeometry(QWidget *editor,
    const QStyleOptionViewItem &option, const QModelIndex &index) const
{
	int i = paramSingleMode ? paramIndex : index.row();
	///ќпредел€ем место по€влени€ окна с таблицей через размер окна приложени€ и половину размера окна с таблицей
	if(params->at(i)->matrix_params.count()>0)
	{
		int x = QApplication::desktop()->width()/2-editor->width()/2;
		int y = QApplication::desktop()->height()/2-editor->height()/2;

		QRect rect(x,y,editor->width(),editor->height());

		editor->setGeometry(rect);
	}
	else
		editor->setGeometry(option.rect);
}

void MultiDelegate::setParam(QList<com_param*>* _params)
{
	params = _params;
	data->clear();
	for(int i=0;i<params->count();i++)
		data->push_back(QVariant());
}
void MultiDelegate::setDefaultData(const QVariantList& values) const
{
	for(int i=0;i<values.count();i++)
		data->replace(i,values.at(i));
}


QVariantList MultiDelegate::returnData() const
{
	return *data;
}