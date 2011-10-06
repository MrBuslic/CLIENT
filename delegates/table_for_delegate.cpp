#include "table_for_delegate.h"
#include "../tmp/modcompar.h"
#include "../common_functions/instruments.h"



TableForDelegate::TableForDelegate(QWidget *_parent): QDialog(_parent)
{
	key = false;
	setFont(instruments::firstFont());
	addButton = new QPushButton("Добавить строку");
	addButton->setFixedWidth(130);
	
	acceptButton = new QPushButton("Подтвердить");
	acceptButton->setFixedWidth(130);

	removeButton = new QPushButton("Удалить строку");
	removeButton->setFixedWidth(130);

	QLabel* label = new QLabel("Введенная матрица");

	QHBoxLayout* h_layout = new QHBoxLayout;
	QVBoxLayout* v_layout = new QVBoxLayout(this);
	
	tv_model = new QStandardItemModel;

	tv = new QTableView(this);
	tv->setModel(tv_model);
	tv->verticalHeader()->hide();
	tv->setMinimumHeight(250);

	h_layout->addWidget(addButton);
	h_layout->addWidget(removeButton);
	v_layout->addWidget(label);
	v_layout->addWidget(tv);
	v_layout->addLayout(h_layout);
	v_layout->addWidget(acceptButton,0,Qt::AlignHCenter);
	
	setMinimumSize(300,400);

	connect(addButton,SIGNAL(clicked()),this,SLOT(addRow()));
	connect(removeButton,SIGNAL(clicked()),this,SLOT(removeRow()));
	connect(acceptButton,SIGNAL(clicked()),this,SLOT(setReturnData()));

	new QShortcut(QKeySequence("Ctrl+A"),addButton,SIGNAL(clicked()));
	new QShortcut(QKeySequence("Ctrl+D"),removeButton,SIGNAL(clicked()));
	
	connect(this,SIGNAL(rejected()),this,SLOT(setReturnData()));
}

void TableForDelegate::setReturnData()
{	
	int rowCount = tv_model->invisibleRootItem()->rowCount();
	int columnCount = tv_model->columnCount();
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
			connect(tv->itemDelegateForColumn(dep),SIGNAL(changeData(QAbstractItemModel*,QModelIndex)),multidelegate,SLOT(setRowMask(QAbstractItemModel*,QModelIndex)));
	}
	tv_model->setHorizontalHeaderLabels(header);
	tv->setMinimumWidth(n*100+2);
	tv->horizontalHeader()->setStretchLastSection(true);
	if(value==QVariant()||value.toList().count()==0)
		addRow();
	else
		addRowWithData(value.toList());
}

void TableForDelegate::addRow()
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
void TableForDelegate::addRowWithData(const QVariant& defaultData)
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
					stditem_list.append(new QStandardItem(var_list_val.toString()));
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
QVariantList TableForDelegate::returnDataForModel()
{
	return ret_model_values;
}
void TableForDelegate::removeRow()
{
	int n =tv->currentIndex().row();
	tv_model->removeRow(n);
	for(int i=0;i<tv_model->columnCount();i++)
		static_cast<MultiDelegate*>(tv->itemDelegateForColumn(i))->adjustDataLenght(n);
}	
