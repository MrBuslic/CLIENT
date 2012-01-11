#include "table_for_delegate.h"
#include "../tmp/modcompar.h"
#include "../common_functions/instruments.h"



TableForDelegate::TableForDelegate(QWidget *_parent): QDialog(_parent),key(false),maskMode(false),confirmed(false)
{
	setFont(instruments::firstFont());
	setWindowTitle("Ввод матрицы");
	addButton = new QPushButton("Добавить строку");
	addButton->setFixedWidth(130);
	
	acceptButton = new QPushButton("Подтвердить");
	acceptButton->setFixedWidth(130);

	removeButton = new QPushButton("Удалить строку");
	removeButton->setFixedWidth(130);

	QHBoxLayout* h_layout = new QHBoxLayout;
	QVBoxLayout* v_layout = new QVBoxLayout(this);
	
	tv_model = new QStandardItemModel;

	tv = new QTableView(this);
	tv->setFont(instruments::firstFont());
	tv->setModel(tv_model);
	tv->setMinimumHeight(250);

	h_layout->addWidget(addButton);
	h_layout->addWidget(removeButton);
	v_layout->addWidget(tv);
	v_layout->addLayout(h_layout);
	v_layout->addWidget(acceptButton,0,Qt::AlignHCenter);
	
	setMinimumSize(300,400);

	connect(addButton,SIGNAL(clicked()),this,SLOT(addEmptyRow()));
	connect(removeButton,SIGNAL(clicked()),this,SLOT(removeRow()));
	connect(acceptButton,SIGNAL(clicked()),this,SLOT(setReturnData()));

	new QShortcut(QKeySequence("Ctrl+A"),addButton,SIGNAL(clicked()));
	new QShortcut(QKeySequence("Ctrl+D"),removeButton,SIGNAL(clicked()));
}

void TableForDelegate::setReturnData()
{	
	if(maskMode)
	{
		if(!checkValuesInMaskMode())
		{
			QMessageBox msg(QMessageBox::Critical,"Ошибка ввода данных","Недопустимое значение целого числа");
			msg.setFont(instruments::firstFont());
			msg.exec();
			return;
		}
	}
	int rowCount = tv_model->invisibleRootItem()->rowCount();
	int columnCount = tv_model->columnCount();
	tv->verticalHeader()->show();
	ret_values.clear();
	ret_model_values.clear();
	if(columnCount==1)
	{
		for(int i=0;i<rowCount;i++)
			ret_model_values.push_back(tv_model->data(tv_model->index(i,0)));
		ret_values.append(static_cast<MultiDelegate*>(tv->itemDelegateForColumn(0))->returnData());
	}
	else
	{
		if(key)
		{
			QVariantMap values_with_key;
			if(columnCount==2)
			{
				QVariantMap tmp_map;	
				QVariantMap tmp_model_map;
				QVariantList val_list = static_cast<MultiDelegate*>(tv->itemDelegateForColumn(1))->returnData();
				for(int i=0;i<rowCount;i++)
				{
					tmp_model_map.insert(tv_model->data(tv_model->index(i,0)).toString(),tv_model->data(tv_model->index(i,1)));
					tmp_map.insert(tv_model->data(tv_model->index(i,0)).toString(),val_list.at(i));
				}
				ret_model_values = instruments::MapToList(tmp_model_map);
				ret_values = instruments::MapToList(tmp_map);
			}
			else
			{
				QVariantMap tmp_map;
				QVariantMap tmp_model_map;
				for(int i=0;i<rowCount;i++)
				{	
					QVariantList row_values;
					QVariantList row_model_values;
					for(int j=1;j<columnCount;j++)
					{
						row_model_values.append(tv_model->data(tv_model->index(i,j)));
						row_values.append(static_cast<MultiDelegate*>(tv->itemDelegateForColumn(j))->returnData().at(i));
					}
					tmp_model_map.insert(tv_model->data(tv_model->index(i,0)).toString(),row_model_values);
					tmp_map.insert(tv_model->data(tv_model->index(i,0)).toString(),row_values);
				}
				ret_values = instruments::MapToList(tmp_map);
				ret_model_values = instruments::MapToList(tmp_model_map);
			}
		}
		else
		{
			for(int i=0;i<rowCount;i++)
			{	
				QVariantList row_values;
				QVariantList row_model_values;
				for(int j=0;j<columnCount;j++)
				{
					row_model_values.append(tv_model->data(tv_model->index(i,j)));
					row_values.append(static_cast<MultiDelegate*>(tv->itemDelegateForColumn(j))->returnData().at(i));
				}
				ret_values.push_back(row_values);
				ret_model_values.push_back(row_model_values);
			}
		}
	}
	setEnabled(false);
	if(instruments::makeParamInputCriticalMsg(ret_values))
	{
		tv_model->clear();
		confirmed = true;
		accept();
	}
	setEnabled(true);
}
void TableForDelegate::setData(com_param* param,const QVariant& value)
{
	QStringList header;
	int n = param->matrix_params.count();
	tv_model->setColumnCount(param->matrix_params.count());
	key = param->matrix_params.at(0)->key;
	for(int i =0; i<n;i++)
	{
		tv->setColumnWidth(i,100);
		header.push_back(param->matrix_params.at(i)->name);
		MultiDelegate* multidelegate = new MultiDelegate();
		multidelegate->setParamSingleMode(true,i);
		multidelegate->setParam(&param->matrix_params);
		tv->setItemDelegateForColumn(i,multidelegate);
		int dep = param->matrix_params.at(i)->dependence;
		if(dep>=0) 
		{
			connect(multidelegate,SIGNAL(needShowTable(com_param*,QVariant,QString)),this,SLOT(showTable(com_param*,QVariant,QString)));
			connect(tv->itemDelegateForColumn(dep),SIGNAL(changeData(QAbstractItemModel*,QModelIndex)),multidelegate,SLOT(setRowMask(QAbstractItemModel*,QModelIndex)));
		}
	}
	tv_model->setHorizontalHeaderLabels(header);
	tv->setMinimumWidth(n*100+2);
	tv->horizontalHeader()->setStretchLastSection(true);
	if(value==QVariant()||value.toList().count()==0)
		addEmptyRow();
	else
		addRowsWithDefaultData(value.toList());
}
void TableForDelegate::setMaskMode(QString c_val,com_param* param,QVariant value)
{
		addButton->hide();
		removeButton->hide();
		removeButton->setDisabled(true);
		addButton->setDisabled(true);
		QStringList header;
		maskMode=true;
		mask_param_list.push_back(param);
		
		tv->setColumnWidth(0,100);
		header.push_back(param->name);
		MultiDelegate* multidelegate = new MultiDelegate();
		multidelegate->setParamSingleMode(true,0);
		multidelegate->setParam(&mask_param_list);
		multidelegate->setStaticMask(&param->mask[c_val]);
		tv->setItemDelegateForColumn(0,multidelegate);
		tv_model->setHorizontalHeaderLabels(header);
		tv->setMinimumWidth(100+2);
		tv->horizontalHeader()->setStretchLastSection(true);
		QVariantList tmp_list;
		QList<ParamMask*> tmp_param_list = param->mask.value(c_val);
		if(value==QVariant()||value.toList().count()==0)
		{
			for(int i=0;i<tmp_param_list.count();i++)
				tmp_list.push_back(tmp_param_list.at(i)->defaultValue);
			addRowsWithDefaultData(tmp_list);
		}
		else
		{
			addDataToSingleColumn(convertIntToHexString(value.toList()));
			multidelegate->setDefaultData(tv->model(),value.toList());
		}
}
void TableForDelegate::addEmptyRow()
{
    QList<QStandardItem*> stditem_list;
	int n = tv_model->columnCount();
    for(int i=0;i<n;i++)
	{
		static_cast<MultiDelegate*>(tv->itemDelegateForColumn(i))->adjustDataLenght(tv_model->rowCount()+1);
        stditem_list.append(new QStandardItem(""));
	}
	tv_model->appendRow(stditem_list);
}
void TableForDelegate::addDataToSingleColumn(const QStringList& column_data)
{
	static_cast<MultiDelegate*>(tv->itemDelegateForColumn(0))->adjustDataLenght(column_data.count());
	for(int i=0;i<column_data.count();i++)
		tv_model->appendRow(new QStandardItem(column_data.at(i)));
}
void TableForDelegate::addRowsWithDefaultData(const QVariant& defaultData)
{
	QVariantList deflist = defaultData.toList();
	QVariantList newMDDataList;
	for(int i=0;i<tv->model()->columnCount();i++)
		newMDDataList.push_back(QVariantList());
	for(int i=0;i<deflist.count();i++)
	{	
		QVariant var = deflist.at(i);
		QList<QStandardItem*> stditem_list;
		if(var.canConvert<QVariantList>())
		{
			if(key)
			{
				QVariantList tmplist = newMDDataList.at(0).toList();
				stditem_list.append(new QStandardItem(var.toList().at(0).toString()));
				tmplist.append(var.toList().at(0));
				newMDDataList.replace(0,tmplist);
				if(var.toList().at(1).canConvert<QVariantList>())
				{
					QVariantList tmpdeflist = var.toList().at(1).toList();
					for(int j=1;j<tmpdeflist.count();j++)
					{
						QVariant var_list_val = tmpdeflist.at(j);
						QVariantList tmprowlist = newMDDataList.at(j).toList();
						stditem_list.append(new QStandardItem(var_list_val.toString()));
						tmprowlist.append(var_list_val);
						newMDDataList.replace(j,tmprowlist);
					}
				}
				else
				{
					QVariantList tmplist = newMDDataList.at(1).toList();
					tmplist.append(var.toList().at(1));
					newMDDataList.replace(1,tmplist);
					stditem_list.append(new QStandardItem(var.toList().at(1).toString()));
				}
			}
			else
			{
				QVariantList tmpdeflist = var.toList();
				for(int j=0;j<tmpdeflist.count();j++)
				{
					QVariant var_list_val = tmpdeflist.at(j);  
					QVariantList tmprowlist = newMDDataList.at(j).toList();
					QString tmp_str;
					if(var_list_val.canConvert<QVariantList>())
						tmp_str = instruments::variantListToString(var_list_val.toList());
					else
					{
						QString add_str;
						if(var_list_val.type()==QVariant::Int)
							add_str="0x";
						tmp_str = add_str+var_list_val.toString();
					}
					stditem_list.append(new QStandardItem(tmp_str));
					tmprowlist.append(var_list_val);
					newMDDataList.replace(j,tmprowlist);
				}
			}
		}
		else
		{
			QVariantList tmplist = newMDDataList.at(0).toList();
			tmplist.append(var);
			newMDDataList.replace(0,tmplist);
			stditem_list.append(new QStandardItem(var.toString()));
		}
		tv_model->appendRow(stditem_list);
	}
	for(int i=newMDDataList.count()-1;i>=0;i--)
		static_cast<MultiDelegate*>(tv->itemDelegateForColumn(i))->setDefaultData(tv->model(),newMDDataList.at(i).toList());
}	
QVariantList TableForDelegate::returnData()
{
	return ret_values;
}
void TableForDelegate::removeRow()
{
	int n =tv->currentIndex().row();
	tv_model->removeRow(n);
	for(int i=0;i<tv_model->columnCount();i++)
		static_cast<MultiDelegate*>(tv->itemDelegateForColumn(i))->adjustDataLenght(n);
}	
QStringList TableForDelegate::convertIntToHexString(QVariantList in_list)
{
	QStringList out_list;
	for(int i=0;i<in_list.count();i++)
	{
		QString tmp_str = in_list.at(i).toString();
		if(!tmp_str.contains("X"))
			out_list.push_back("0x"+QString::number(in_list.at(i).toInt(),16));
		else
			out_list.push_back(tmp_str);
	}
	return out_list;
}

bool TableForDelegate::checkValuesInMaskMode()
{
	for(int i=0;i<tv_model->rowCount();i++)
		if(tv_model->index(i,0).data().toString().contains("X"))
			return false;
	return true;
}
void TableForDelegate::showTable(com_param* param,QVariant value,QString control_val)
{
	TableForDelegate* tbl = new TableForDelegate(this);
	tbl->setFont(instruments::firstFont());
	if(control_val!="")
		tbl->setMaskMode(control_val,param,value);
	else
		tbl->setData(param,value);
	tbl->exec();
	
	QVariant ret_val = tbl->returnData();
	QModelIndex index = tv->currentIndex();
	int i = index.column();
	if(tbl->isConfirmed())
	{

		if(ret_val.toList().count()==0)
		{
			static_cast<MultiDelegate*>(tv->itemDelegateForColumn(i))->setData(tv_model,"",index);
			tv_model->setData(index,"",Qt::EditRole);
		}
		else
		{
			static_cast<MultiDelegate*>(tv->itemDelegateForColumn(i))->setData(tv_model,ret_val,index);
			tv_model->setData(index,instruments::variantListToString(tbl->returnDataForModel()),Qt::EditRole);
		}
	}
}