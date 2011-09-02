#include "table_for_delegate.h"
#include "../tmp/modcompar.h"
#include "../common_functions/instruments.h"



TableForDelegate::TableForDelegate(QWidget *parent): QWidget(parent)
{
	key = false;
	installEventFilter(this);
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
			{
				QVariantMap tmp_map;
				for(int i=0;i<rowCount;i++)
					tmp_map.insert(tv_model->data(tv_model->index(i,0)).toString(),tv_model->data(tv_model->index(i,1)));
				ret_values = instruments::MapToList(tmp_map);
			}
			else
			{
				QVariantMap tmp_map;
				for(int i=0;i<rowCount;i++)
				{	
					QVariantList row_values;
					for(int j=1;j<columnCount;j++)
						row_values.append(tv_model->data(tv_model->index(i,j)));
					tmp_map.insert(tv_model->data(tv_model->index(i,0)).toString(),row_values);
				}
				ret_values = instruments::MapToList(tmp_map);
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
	tv_model->clear();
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
		multidelegate->setParamSingleMode(true,i);
		tv->setItemDelegateForColumn(i,multidelegate);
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
			if(key)
			{
				stditem_list.append(new QStandardItem(var.toList().at(0).toString()));

				if(var.toList().at(1).canConvert<QVariantList>())
					foreach(QVariant var_list_val, var.toList().at(1).toList())
						stditem_list.append(new QStandardItem(var_list_val.toString()));
				else
					stditem_list.append(new QStandardItem(var.toList().at(1).toString()));
			}
			else
			{
				foreach(QVariant var_list_val, var.toList())
					stditem_list.append(new QStandardItem(var_list_val.toString()));
			}
		}
		else
			stditem_list.append(new QStandardItem(var.toString()));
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
bool TableForDelegate::eventFilter(QObject *object, QEvent *event)
{
	QMouseEvent* m = static_cast<QMouseEvent*>(event);
	QRegion vrect = visibleRegion();

	if((event->type() == QEvent::Hide)||(event->type() == QEvent::MouseMove)||(event->type() == QEvent::MouseButtonPress)||(event->type() == QEvent::MouseButtonRelease)||(event->type() == QEvent::MouseTrackingChange)||(event->type() == QEvent::MouseButtonDblClick))
	{
		if(!vrect.contains(m->pos()))
			return false;
	}
	if(event->type() == QEvent::Close)
		setReturnData();
	return QWidget::eventFilter(object, event);
}