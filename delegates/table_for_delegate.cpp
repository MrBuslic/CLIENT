#include "table_for_delegate.h"
#include "../tmp/modcompar.h"


TableForDelegate::TableForDelegate(QWidget *parent, int tv_columns)
{
	addButton = new QPushButton(tr("Добавить"));
	addButton->setFixedWidth(100);

	acceptButton = new QPushButton(tr("Подтвердить"));
	acceptButton->setFixedWidth(100);

	list_model = new QStandardItemModel;

	list = new QListView;
	list->setFixedWidth(150);
	list->setModel(list_model);

	key_model = new QStandardItemModel;	
	key_model->setColumnCount(1);
	key_model->setRowCount(1);

	key = new QTableView;
	key->setFixedSize(100,32);
	key->setModel(key_model);
	key->verticalHeader()->hide();
	key->horizontalHeader()->hide();

	QHBoxLayout* h_layout = new QHBoxLayout;
	QVBoxLayout* v_layout = new QVBoxLayout;
	QVBoxLayout* center_v_layout = new QVBoxLayout;
	
	table_model = new QStandardItemModel;
	table_model->setColumnCount(tv_columns);
	table_model->setRowCount(1);

	tv = new QTableView(this);
	tv->setFixedHeight(50);
	tv->verticalHeader()->hide();
	tv->setModel(table_model);
	for(int i =0; i<tv_columns;i++)
		tv->setColumnWidth(i,50);
	tv->setMinimumWidth(52);
	tv->setFixedWidth(tv_columns*50+2);
	label = new QLabel("Введите значение");
	center_v_layout->addWidget(label);
	center_v_layout->addWidget(key,0,Qt::AlignCenter);
	center_v_layout->addWidget(addButton,0,Qt::AlignCenter);
	center_v_layout->addWidget(acceptButton,0,Qt::AlignCenter);

	v_layout->addWidget(new QLabel("Заполните матрицу"));
	v_layout->addWidget(tv,0,Qt::AlignTop);
	v_layout->addItem(new QSpacerItem(20,40,QSizePolicy::Minimum, QSizePolicy::Expanding));

	h_layout->addWidget(list);
	h_layout->addLayout(center_v_layout);
	h_layout->addLayout(v_layout);

	this->setLayout(h_layout);
	if(tv_columns>1)
		this->setFixedSize(list->width()+addButton->width()+tv->width()+30,150);
	else
		this->setFixedSize(list->width()+addButton->width()+tv->width()+80,150);
	connect(addButton,SIGNAL(clicked()),this,SLOT(addButton_clicked()));
	connect(acceptButton,SIGNAL(clicked()),this,SLOT(setReturnData()));

	this->show();
}

void TableForDelegate::addButton_clicked()
{
	if(!key->isHidden())
	{
		ret_str ="[";
		ret_str+=key_model->data(key_model->index(0,0),Qt::EditRole).toString();
		ret_str+=",[";	
		for(int j=0;j<table_model->columnCount();j++)
		{
			ret_str+=table_model->data(table_model->index(0,j),Qt::EditRole).toString();
			if(j+1!=table_model->columnCount())
				ret_str+=",";
		}
		ret_str+="]]";
	}
	else
	{
		if(table_model->columnCount()==1)
			ret_str+=table_model->data(table_model->index(0,0),Qt::EditRole).toString();
		else
		{
			ret_str ="[";
			for(int j=0;j<table_model->columnCount();j++)
			{
				ret_str+=table_model->data(table_model->index(0,j),Qt::EditRole).toString();
				if(j+1!=table_model->columnCount())
					ret_str+=",";
			}
			ret_str+="]";
		}	
	}
	QStandardItem *tmpItem = new QStandardItem(ret_str);	
	list_model->invisibleRootItem()->appendRow(tmpItem);
	ret_str.clear();
}
void TableForDelegate::setReturnData()
{	
	int count = list_model->invisibleRootItem()->rowCount()-1;
	if(count>0)
	{
		ret_str = "[";
		for(int i =0;i<=count;i++)
		{
			ret_str+=list_model->data(list_model->index(i,0),Qt::EditRole).toString();
			if(i!=count)
				ret_str+=",";
		}
		ret_str+="]";
	}
	else
		if(count==0)
			ret_str = list_model->data(list_model->index(0,0),Qt::EditRole).toString();
	close();
}
void TableForDelegate::setData(com_param* param)
{
	for(int i=0;i<param->matrix_params.count();i++)
	{
		MultiDelegate* mdelegate = new MultiDelegate();
		mdelegate->setParam(param->matrix_params[i]);
		tv->setItemDelegateForColumn(i,mdelegate);
	}
	if(param->key!=NULL)
	{
		MultiDelegate* key_mdelegate = new MultiDelegate();
		key_mdelegate->setParam(param->key);
		key->setItemDelegateForColumn(0,key_mdelegate);
	}
	else
	{	
		key->hide();
		label->hide();
	}
}

QString TableForDelegate::returnData()
{
	return ret_str;
}