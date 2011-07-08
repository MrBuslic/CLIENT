#include "table_for_delegate.h"
#include "../tmp/modcompar.h"


TableForDelegate::TableForDelegate(QWidget *parent)
{
	key = false;

	QFont font;
    font.setPointSize(11);
    font.setBold(true);
    font.setFamily(QString::fromUtf8("Arial"));
	setFont(font);

	addButton = new QPushButton(tr("Добавить строку"));
	addButton->setFixedWidth(130);
	
	connect(addButton,SIGNAL(clicked()),this,SLOT(addRow()));

	acceptButton = new QPushButton(tr("Подтвердить"));
	acceptButton->setFixedWidth(130);

	removeButton = new QPushButton("Удалить строку");
	removeButton->setFixedWidth(130);
	connect(removeButton,SIGNAL(clicked()),this,SLOT(removeRow()));

	QLabel* label = new QLabel("Введенная матрица");

	QHBoxLayout* h_layout = new QHBoxLayout;
	QVBoxLayout* v_layout = new QVBoxLayout(this);
	
	tv_model = new QStandardItemModel;

	tv = new QTableView(this);
	tv->setModel(tv_model);
	tv->setFont(font);
	tv->verticalHeader()->hide();
	tv->setMinimumHeight(250);
	
	h_layout->addWidget(addButton);
	h_layout->addWidget(removeButton);
	v_layout->addWidget(label);
	v_layout->addWidget(tv);
	v_layout->addLayout(h_layout);
	v_layout->addWidget(acceptButton,0,Qt::AlignHCenter);
	
	setMinimumSize(300,400);
	connect(acceptButton,SIGNAL(clicked()),this,SLOT(setReturnData()));

	show();
}

void TableForDelegate::setReturnData()
{	
	int rowCount = tv_model->invisibleRootItem()->rowCount();
	int columnCount = tv_model->columnCount();
	if(columnCount==1)
		for(int i=0;i<rowCount;i++)
			ret_values.push_back(tv_model->data(tv_model->index(i,0)));
	else
	{
		if(key)
		{
			QVariantMap values_with_key;
			if(columnCount==2)
				for(int i=0;i<rowCount;i++)
				{
					QVariantMap tmp_map;
					tmp_map.insert(tv_model->data(tv_model->index(i,0)).toString(),tv_model->data(tv_model->index(i,1)));
					ret_values.push_back(tmp_map);
				}
			
			else
			{
				for(int i=0;i<rowCount;i++)
				{	
					QVariantList row_values;
					for(int j=1;j<columnCount;j++)
						row_values.append(tv_model->data(tv_model->index(i,j)));
					QVariantMap tmp_map;
					tmp_map.insert(tv_model->data(tv_model->index(i,0)).toString(),row_values);
					ret_values.push_back(tmp_map);
				}
			}
		}
		else
		{
			for(int i=0;i<rowCount;i++)
			{	
				QVariantList row_values;
				for(int j=0;j<columnCount;j++)
					row_values.append(tv_model->data(tv_model->index(i,j)));
				ret_values.push_back(row_values);
			}
		}
	}
	close();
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
		multidelegate->setParam(&param->matrix_params);
		if(value.toList().count()>0)
			multidelegate->setDefaultData(value.toList());
		multidelegate->setParamSingleMode(true,i);
		tv->setItemDelegateForColumn(i,multidelegate);
	}

	tv_model->setHorizontalHeaderLabels(header);
	tv->setMinimumWidth(n*100+2);
	tv->horizontalHeader()->setStretchLastSection(true);
	if(value==QVariant()||value.toList().count()==0)
		addRow();
	else
		addRowWithData(value);
}

void TableForDelegate::addRow()
{
    QList<QStandardItem*> stditem_list;
    for(int i=0;i<tv_model->columnCount();i++)
        stditem_list.append(new QStandardItem(""));
	tv_model->appendRow(stditem_list);
}
void TableForDelegate::addRowWithData(const QVariant& defaultData)
{
	foreach(QVariant var, defaultData.toList())
	{	
		QList<QStandardItem*> stditem_list;
		if(var.canConvert<QVariantList>())
		{
			QVariantList var_list = var.toList();
			foreach(QVariant var_list_val, var_list)
				stditem_list.append(new QStandardItem(var_list_val.toString()));
		}
		else
		{
			if(var.canConvert<QVariantMap>())
			{
				QVariantMap var_map = var.toMap();
				stditem_list.append(new QStandardItem(var_map.keys().at(0)));
				if(var_map.values().at(0).canConvert<QVariantList>())
				{
					QVariantList var_list = var_map.values().at(0).toList();
					foreach(QVariant var_list_val, var_list)
						stditem_list.append(new QStandardItem(var_list_val.toString()));
				}
				else
					stditem_list.append(new QStandardItem(var_map.values().at(0).toString()));
			}
			else
				stditem_list.append(new QStandardItem(var.toString()));
		}
		tv_model->appendRow(stditem_list);
	}

}
QVariantList TableForDelegate::returnData()
{
	return ret_values;
}
void TableForDelegate::removeRow()
{
	int n = tv->currentIndex().row();
	tv_model->removeRow(n);
}	