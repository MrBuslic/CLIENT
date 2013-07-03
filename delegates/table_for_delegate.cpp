#include "table_for_delegate.h"
#include "../tmp/modcompar.h"
#include "../common_functions/instruments.h"
#include "../logs/logs_model.h"

TableForDelegate::TableForDelegate(QWidget *_parent): QDialog(_parent),key(false),maskMode(false),confirmed(false)
{
	setFont(instruments::mainFont());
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
	tv->setFont(instruments::mainFont());
	tv->setModel(tv_model);
	tv->setMinimumHeight(250);

	h_layout->addWidget(addButton);
	h_layout->addWidget(removeButton);
	v_layout->addWidget(tv);
	v_layout->addLayout(h_layout);
	v_layout->addWidget(acceptButton, 0, Qt::AlignHCenter);
	
	setMinimumSize(300, 400);
	connect(addButton,	  SIGNAL(clicked()), this, SLOT(addEmptyRow()));
	connect(removeButton, SIGNAL(clicked()), this, SLOT(removeRow()));
	connect(acceptButton, SIGNAL(clicked()), this, SLOT(setReturnData()));
}

void TableForDelegate::keyPressEvent(QKeyEvent * ev)
{
	try
	{
		Trace T("TableForDelegate::keyPressEvent");
		int modifiers = ev->modifiers();

		if(((ev->key() == Qt::Key_Return) || (ev->key() == Qt::Key_Enter)) && (modifiers & Qt::ControlModifier)) 
			setReturnData();

		if((ev->key() == Qt::Key_D) && (modifiers & Qt::ControlModifier))
			removeRow();

		QDialog::keyPressEvent(ev);
	}
	CATCH_EXCEPTION("TableForDelegate::keyPressEvent()");
}

void TableForDelegate::setReturnData()
{	
	try
	{
		Trace T("TableForDelegate::setReturnData");
		if(maskMode)
		{
			if(!checkValuesInMaskMode())
			{
				QMessageBox msg(QMessageBox::Critical,"Ошибка ввода данных","Недопустимое значение целого числа");
				msg.setFont(instruments::mainFont());
				msg.exec();
				return;
			}
		}
		int rowCount = tv_model->invisibleRootItem()->rowCount();
		int columnCount = tv_model->columnCount();
		tv->verticalHeader()->show();
		ret_values.clear();
		ret_model_values.clear();
		if(columnCount == 1)
		{
			for(int i = 0; i < rowCount; ++i)
				ret_model_values.push_back(tv_model->data(tv_model->index(i,0)));
			ret_values.append(static_cast<MultiDelegate*>(tv->itemDelegateForColumn(0))->returnData());
		}
		else
		{
			if(key)
			{
				QVariantMap values_with_key;
				QVariantMap tmp_map;
				QVariantMap tmp_model_map;
				if(columnCount == 2)
				{
					QVariantList val_list = static_cast<MultiDelegate*>(tv->itemDelegateForColumn(1))->returnData();
					for(int i = 0; i < rowCount; ++i)
					{
						tmp_model_map.insert(tv_model->data(tv_model->index(i, 0)).toString(), tv_model->data(tv_model->index(i, 1)));
						tmp_map.insert(tv_model->data(tv_model->index(i ,0)).toString(), val_list.at(i));
					}
					ret_values = instruments::MapToList(tmp_map);
					ret_model_values = instruments::MapToList(tmp_model_map);
				}
				else
				{
					for(int i = 0; i < rowCount; ++i)
					{	
						QVariantList row_values;
						QVariantList row_model_values;
						for(int j = 1; j < columnCount; ++j)
						{
							row_model_values.append(tv_model->data(tv_model->index(i, j)));
							row_values.append(static_cast<MultiDelegate*>(tv->itemDelegateForColumn(j))->returnData().at(i));
						}
						tmp_model_map.insert(tv_model->data(tv_model->index(i, 0)).toString(), row_model_values);
						tmp_map.insert(tv_model->data(tv_model->index(i, 0)).toString(), row_values);
					}
					ret_values = instruments::MapToList(tmp_map);
					ret_model_values = instruments::MapToList(tmp_model_map);
				}
			}
			else
			{
				for(int i = 0; i < rowCount; ++i)
				{	
					QVariantList row_values;
					QVariantList row_model_values;
					for(int j = 0; j < columnCount; ++j)
					{
						row_model_values.append(tv_model->data(tv_model->index(i, j)));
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
	CATCH_EXCEPTION("TableForDelegate::setReturnData()");
}
void TableForDelegate::setData(com_param* param,const QVariant& value)
{
	try
	{
		Trace T(QString("TableForDelegate::setReturnData param %1 value %2").arg(param->name).arg(instruments::QVariantToString(value, true)).toStdString());
		QStringList header;
		int n = param->matrix_params.count();
		tv_model->setColumnCount(param->matrix_params.count());
		key = param->matrix_params.at(0)->key;
		for(int i = 0; i < n; ++i)
		{
			tv->setColumnWidth(i, 100);
			header.push_back(param->matrix_params.at(i)->name);
			MultiDelegate* multidelegate = new MultiDelegate();
			multidelegate->setParamSingleMode(true, i);
			multidelegate->setParam(&param->matrix_params);
			tv->setItemDelegateForColumn(i, multidelegate);

			int dep = param->matrix_params.at(i)->dependence;
			if(dep >= 0) 
			{
				connect(multidelegate,					SIGNAL(needShowTable(com_param*, QVariant, QString)), this,			SLOT(showTable(com_param*, QVariant, QString)));
				connect(tv->itemDelegateForColumn(dep), SIGNAL(changeData(QAbstractItemModel*, QModelIndex)), multidelegate, SLOT(setRowMask(QAbstractItemModel*, QModelIndex)));
			}
		}
		tv_model->setHorizontalHeaderLabels(header);
		tv->setMinimumWidth(n * 100 + 2);
		tv->horizontalHeader()->setStretchLastSection(true);
		if((value == QVariant()) || !value.toList().count())
			addEmptyRow();
		else
			addRowsWithDefaultData(value.toList());
	}
	CATCH_EXCEPTION("TableForDelegate::setData()");
}
void TableForDelegate::setMaskMode(QString c_val, com_param* param,QVariant value)
{
	try
	{
		Trace T(QString("TableForDelegate::setMaskMode c_val %1 com_param %2 value %3")
			.arg(c_val).arg(param->name).arg(instruments::QVariantToString(value, true)).toStdString());
		addButton->hide();
		removeButton->hide();
		removeButton->setDisabled(true);
		addButton->setDisabled(true);
		QStringList header;
		maskMode=true;
		mask_param_list.push_back(param);
		
		tv->setColumnWidth(0, 100);
		header.push_back(param->name);
		MultiDelegate* multidelegate = new MultiDelegate();
		multidelegate->setParamSingleMode(true, 0);
		multidelegate->setParam(&mask_param_list);
		multidelegate->setStaticMask(param->mask[c_val]);
		tv->setItemDelegateForColumn(0, multidelegate);
		tv_model->setHorizontalHeaderLabels(header);
		tv->setMinimumWidth(102);
		tv->horizontalHeader()->setStretchLastSection(true);

		QVariantList tmp_list;
		QList<ParamMask*> tmp_param_list = param->mask.value(c_val);
		if(value == QVariant() || !value.toList().count())
		{
			for(int i = 0, end = tmp_param_list.count(); i < end; ++i)
				tmp_list.push_back(tmp_param_list.at(i)->getDefaultVal());
			addRowsWithDefaultData(tmp_list);
		}
		else
		{
			addDataToSingleColumn(convertIntToHexString(value.toList()));
			multidelegate->setDefaultData(tv->model(), value.toList());
		}
	}
	CATCH_EXCEPTION("TableForDelegate::setMaskMode()");
}
void TableForDelegate::addEmptyRow()
{
	try
	{
		Trace T("TableForDelegate::addEmptyRow");
		QList<QStandardItem*> stditem_list;
		int n = tv_model->columnCount();
		for(int i = 0; i < n; ++i)
		{
			static_cast<MultiDelegate*>(tv->itemDelegateForColumn(i))->adjustDataLenght(tv_model->rowCount() + 1);
			stditem_list.append(new QStandardItem(""));
		}
		tv_model->appendRow(stditem_list);
		tv->setCurrentIndex(tv_model->index(tv_model->rowCount() - 1, 0));
	}
	CATCH_EXCEPTION("TableForDelegate::addEmptyRow()");
}
void TableForDelegate::addDataToSingleColumn(const QStringList& column_data)
{
	try
	{
		Trace T(QString("TableForDelegate::addDataToSingleColumn column_data %1").arg(column_data.join(", ")).toStdString());
		static_cast<MultiDelegate*>(tv->itemDelegateForColumn(0))->adjustDataLenght(column_data.count());
		foreach(QString str, column_data)
			tv_model->appendRow(new QStandardItem(str));
	}
	CATCH_EXCEPTION("TableForDelegate::addEmptyRow()");
}

void TableForDelegate::addDataToItem(QVariant var, QVariantList& newMDDataList, QList<QStandardItem*>& stditem_list, int ind)
{
	try
	{
		Trace T("TableForDelegate::addDataToItem");
		QVariantList tmplist = newMDDataList[ind].toList();
		tmplist.append(var);
		newMDDataList.replace(ind, tmplist);
		QString tmp_str = var.canConvert<QVariantList>() ? instruments::variantListToString(var.toList()) 
						: ((var.type() == QVariant::Int) ? QString("0x%1").arg(var.toInt(), 0, 16) : var.toString());
		stditem_list.append(new QStandardItem(tmp_str));
	}
	CATCH_EXCEPTION("TableForDelegate::addDataToItem()");
}

void TableForDelegate::addRowsWithDefaultData(const QVariant& defaultData)
{
	try
	{
		Trace T("TableForDelegate::addRowsWithDefaultData");
		QVariantList deflist = defaultData.toList();
		QVariantList newMDDataList;
		for(int i = 0, end = tv->model()->columnCount(); i < end; ++i)
			newMDDataList.push_back(QVariantList());

		foreach(QVariant new_var, deflist)
		{	
			QList<QStandardItem*> stditem_list;
			int ind = key ? 1 : 0;
			QVariant var = new_var;
			if(key)
			{
				QVariantList list_with_key = new_var.toList();
				addDataToItem(list_with_key[0], newMDDataList, stditem_list);
				var = list_with_key[1];
			}

			if(var.canConvert<QVariantList>())
			{
				QVariantList tmpdeflist = var.toList();
				for(int j = ind; j < tmpdeflist.count(); ++j)
					addDataToItem(tmpdeflist[j], newMDDataList, stditem_list, ind);
			}
			else
				addDataToItem(var, newMDDataList, stditem_list, ind);

			tv_model->appendRow(stditem_list);
		}
		for(int i = newMDDataList.count() - 1; i >= 0; --i)
			static_cast<MultiDelegate*>(tv->itemDelegateForColumn(i))->setDefaultData(tv->model(), newMDDataList.at(i).toList());
	}
	CATCH_EXCEPTION("TableForDelegate::addRowsWithDefaultData()");
}	


QVariantList TableForDelegate::returnData()
{
	return ret_values;
}
void TableForDelegate::removeRow()
{
	try
	{
		Trace T("TableForDelegate::removeRow");
		int n = tv->currentIndex().row();
		tv_model->removeRow(n);
		for(int i = 0, end = tv_model->columnCount(); i < end; ++i)
			static_cast<MultiDelegate*>(tv->itemDelegateForColumn(i))->adjustDataLenght(n);
	}
	CATCH_EXCEPTION("TableForDelegate::removeRow()");
}	
QStringList TableForDelegate::convertIntToHexString(QVariantList in_list)
{
	try
	{
		Trace T("TableForDelegate::convertIntToHexString");
		QStringList out_list;
		foreach(QVariant val, in_list)
		{
			QString tmp_str = val.toString();
			out_list.push_back((!tmp_str.contains("X") ? QString("0x%1").arg(val.toInt(), 0, 16) : tmp_str));
		}
		return out_list;
	}
	CATCH_EXCEPTION("TableForDelegate::convertIntToHexString()");
	return QStringList();
}

bool TableForDelegate::checkValuesInMaskMode()
{
	try
	{
		Trace T("TableForDelegate::checkValuesInMaskMode");
		for(int i = 0, end = tv_model->rowCount(); i < end; ++i)
			if(tv_model->index(i, 0).data().toString().contains("X"))
				return false;

		return true;
	}
	CATCH_EXCEPTION("TableForDelegate::checkValuesInMaskMode()");
	return false;
}
void TableForDelegate::showTable(com_param* param, QVariant value, QString control_val)
{
	try
	{
		Trace T(QString("TableForDelegate::showTable param %1 value %2 control_val %3")
			.arg(param->name).arg(instruments::QVariantToString(value, true)).arg(control_val).toStdString());
		makeNewTable(param, value, control_val, tv, static_cast<MultiDelegate*>(tv->itemDelegateForColumn(tv->currentIndex().column())));
	}
	CATCH_EXCEPTION("TableForDelegate::showTable()");
}

void TableForDelegate::makeNewTable(com_param* param, QVariant value, QString control_val, QTableView* table_view, MultiDelegate* multidelegate)
{
	try
	{
		Trace T("TableForDelegate::makeNewTable");
		TableForDelegate* tbl = new TableForDelegate();
		tbl->setFont(instruments::mainFont());
		control_val.isEmpty() ? tbl->setData(param, value) : tbl->setMaskMode(control_val, param, value);
		tbl->exec();

		QVariant ret_val = tbl->returnData();
		QModelIndex index = table_view->currentIndex();
		if(tbl->isConfirmed())
			(!ret_val.toList().count()) ? multidelegate->setData(table_view->model(), index) 
										: multidelegate->setData(table_view->model(), index, ret_val, tbl->returnDataForModel());
	}
	CATCH_EXCEPTION("TableForDelegate::makeNewTable()");
}