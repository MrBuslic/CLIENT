#include "logwidget_ui.h"
#include <QTextStream>
#include "../common_functions/instruments.h"

LogView::LogView(QWidget *parent):QListView(parent)
{
	setFont(instruments::firstFont());

	proxyModel = new MSortFilterProxyModel();
	proxyModel->setDynamicSortFilter(true);
	proxyModel->setFilterKeyColumn(0);
	proxyModel->setSourceModel(&LOGSMODEL::Instance());

	setModel(proxyModel);

	setFlow(QListView::TopToBottom);
	connect(&LOGSMODEL::Instance(),SIGNAL(protocolsLineAdded(QString)),this,SLOT(scrollToBottom()));
	connect(&LOGSMODEL::Instance(),SIGNAL(logsLineAdded(QString)),this,SLOT(scrollToBottom()));

}
MSortFilterProxyModel* LogView::getProxyModel()
{
	return proxyModel;
}

Log_Widget::Log_Widget(QWidget *parent): QGroupBox(parent), logging(true), filtering(false)
{
	//setFixedHeight(400);
	setTitle("Управление фильтрами");

	QVBoxLayout* v_layout = new QVBoxLayout(this);

	filter_tree = new QTreeWidget(this);
	makeFilterTree();
    filter_tree->setFont(instruments::firstFont());
    filter_tree->setHeaderHidden(true);

    filter_group = new QGroupBox(this);
    filter_group->setFixedHeight(180);
	filter_group->setTitle("Управление протоколом");
	
	QVBoxLayout* v_layout2 = new QVBoxLayout(filter_group);
	
	QVBoxLayout* v_layout3 = new QVBoxLayout;

	prot_radio = new QRadioButton("Протокол");
    log_radio = new QRadioButton("Журнал");
	filter_lab = new QLabel("Содержит");

	v_layout3->addWidget(prot_radio);
	v_layout3->addWidget(log_radio);
	v_layout3->addSpacerItem(new QSpacerItem(13,26,QSizePolicy::Minimum, QSizePolicy::Expanding));
	v_layout3->addWidget(filter_lab);
	
	QVBoxLayout* v_layout4 = new QVBoxLayout;

	filter_edit = new QLineEdit(filter_group);
	run_stop_logging_btn = new QPushButton("Приостановить",filter_group);
    savelog_btn = new QPushButton("Сохранить протокол",filter_group);
    clearlog_btn = new QPushButton("Очистить",filter_group);

	v_layout4->addWidget(run_stop_logging_btn);
	v_layout4->addWidget(savelog_btn);
	v_layout4->addWidget(clearlog_btn);
	v_layout4->addWidget(filter_edit);

   /* contain_box = new QCheckBox(filter_group);
    contain_box->setGeometry(QRect(15, 110, 100, 16));
	contain_box->hide();*/

	QHBoxLayout* h_layout = new QHBoxLayout;
	h_layout->addLayout(v_layout3);
	h_layout->addLayout(v_layout4);

	QHBoxLayout* h_layout2 = new QHBoxLayout;
	
    filterlog_btn = new QPushButton("Применить",filter_group);
    cancelfilter_btn = new QPushButton("Отмена",filter_group);

	h_layout2->addWidget(filterlog_btn);
	h_layout2->addWidget(cancelfilter_btn);
	
	v_layout2->addLayout(h_layout);
	v_layout2->addLayout(h_layout2);

	prot_radio->setChecked(true);

	QGridLayout* g_layout = new QGridLayout;
	
	add_filter_edit = new QLineEdit();
	savefilters_btn = new QPushButton("Сохранить");

	addfilter_btn = new QPushButton("Добавить");
	removefilter_btn = new QPushButton("Удалить");

	g_layout->addWidget(add_filter_edit,0,0);
	g_layout->addWidget(savefilters_btn,0,1);
	g_layout->addWidget(addfilter_btn,1,0);
	g_layout->addWidget(removefilter_btn,1,1);
	g_layout->setColumnStretch(1,1000);
	g_layout->setColumnStretch(0,1000);

	v_layout->addWidget(filter_tree);
	v_layout->addLayout(g_layout);
	v_layout->addWidget(filter_group);

	connect(filter_tree, SIGNAL(itemChanged(QTreeWidgetItem*, int)),this,SLOT(filter_tree_itemChanged(QTreeWidgetItem*, int)));
    connect(prot_radio, SIGNAL(toggled(bool)), this, SLOT(radio_clicked()));
	connect(this,SIGNAL(updateRadioState()),this,SLOT(radio_clicked()));
    connect(clearlog_btn, SIGNAL(clicked()), this, SLOT(clearlog_btn_clicked()));
    connect(run_stop_logging_btn, SIGNAL(clicked()), this, SLOT(run_stop_logging()));
    connect(filterlog_btn, SIGNAL(clicked()), this, SLOT(filterlog_btn_clicked()));
    connect(cancelfilter_btn, SIGNAL(clicked()), this, SLOT(cancelfilter_btn_clicked()));
    connect(savelog_btn, SIGNAL(clicked()), this, SLOT(savelog_btn_clicked()));
	connect(filter_edit, SIGNAL(textChanged(QString)),this,SLOT(addUserFilter(QString)));
	connect(addfilter_btn,SIGNAL(clicked()),this,SLOT(addfilter_btn_clicked()));
	connect(removefilter_btn,SIGNAL(clicked()),this,SLOT(removefilter_btn_clicked()));
	connect(savefilters_btn,SIGNAL(clicked()),this,SLOT(savefilters_btn_clicked()));
}



//Обработка нажатия чекбокса в дереве фильтров
void Log_Widget::filter_tree_itemChanged(QTreeWidgetItem * item, int column)
{
	QString tmp_str = item->data(0,2).toString();
	if(item->checkState(column) != 2)
		emit removeFilter(tmp_str);
	else
	{
		if(item->childCount()==0)
			emit addFilter(tmp_str);
	}
} 

//Функция поиска элемента в дереве фильтров
QTreeWidgetItem* Log_Widget::findItem(QTreeWidgetItem* item, QString text)
{
	if(item->childCount()>0)
	{
		for(int i=0;i<item->childCount();i++)
		{
			QTreeWidgetItem* tmp_item = findItem(item->child(i),text);
			if(tmp_item->text(0)!="")
				return tmp_item;
		}
	}
	if(item->text(0)==text)
		return item;
	QTreeWidgetItem* empty_item = new QTreeWidgetItem;
	return empty_item;
}


//Рекурсивная функция создания "ветки" дерева фильтров, по строке из настроек
void Log_Widget::makelistbranch(QTreeWidgetItem* parent,QStringList str)
{
	QTreeWidgetItem* item = findItem(parent,str.at(0));
	if(item->text(0)!="")
	{
		str.removeAt(0);
		if(str.count()!=0)
			makelistbranch(item,str);
	}
	else
	{
		QTreeWidgetItem* tmp_item = makeFilterTreeBranch(parent,str.at(0));
		str.removeAt(0);
		if(str.count()!=0)
			makelistbranch(tmp_item,str);
	}
}

//Функция создания "листа" на "ветке" дерева фильтров
QTreeWidgetItem* Log_Widget::makeFilterTreeBranch(QTreeWidgetItem* parent,QString text)
{
	QTreeWidgetItem* item = findItem(filter_tree->invisibleRootItem(),text);
	if(item->text(0)=="")
	{
		QTreeWidgetItem* tmp_item = new QTreeWidgetItem(parent);
		tmp_item->setFlags(tmp_item->flags()|Qt::ItemIsUserCheckable|Qt::ItemIsTristate);
		tmp_item->setCheckState(0,Qt::Unchecked);
		tmp_item->setText(0, text);
		return tmp_item;
	}
	return item;
}

//Функция создания дерева фильтров
void Log_Widget::makeFilterTree()
{
	QStringList str_list = LOGSMODEL::Instance().getFilterSettings()->allKeys();
	for(int i=0;i<str_list.count();i++)
	{
		QStringList internal_keys = str_list.at(i).split("/");
		makelistbranch(filter_tree->invisibleRootItem(),internal_keys);
	}
}

//Функция очистки окна вывода сообщений
void Log_Widget::clearlog_btn_clicked()
{
	LOGSMODEL::Instance().clearLogs();
}

//Функция обработки смены типа выводимых сообщений: журнал,протокол
void Log_Widget::radio_clicked()
{	
	LOGSMODEL::Instance().setProtocolType(prot_radio->isChecked());
}

//Функция отключения журнала и протокола
void Log_Widget::run_stop_logging()
{
	logging = !logging;
	if (logging)
	{
		run_stop_logging_btn->setText("Приостановить");
		emit changeFilterStatus(true);
	}
	else
	{
		run_stop_logging_btn->setText("Возобновить");
		emit changeFilterStatus(false);
	}
}

//Функция включения фильтров
void Log_Widget::filterlog_btn_clicked()
{
	/*if (contain_box->isChecked()&&(filter_edit->text() == QString()))
	{
		//Вообще хз к чему этот contain_box
		QMessageBox::warning(0, tr("Ошибка"), tr("Не задано значение параметра \"содержит\""));
	}
	else
	{*/
		filtering = true;
		emit changeFilterStatus(true);
	//}
}

//Функция отключения фильтров
void Log_Widget::cancelfilter_btn_clicked()
{
	filtering = false;
	emit changeFilterStatus(false);
}
//Функция добавления фильтра
void Log_Widget::addUserFilter(QString text)
{		
	if(filtering)
	{	
		emit removeFilter(previousText);
		if(text!="")
		{
			emit addFilter(text);
			previousText = text;
		}
	}
}

//функция сохранения протокола
void Log_Widget::savelog_btn_clicked()
{
	QFile _file(QFileDialog::getSaveFileName(0, "Сохранение протокола"));
	_file.open(QIODevice::WriteOnly);
	QTextStream in(&_file);
	in.setCodec("UTF-8");
	LOGSMODEL::Instance().setProtocolType(true);
	for (int i = 0; i< LOGSMODEL::Instance().rowCount(QModelIndex()); i++)
		in << LOGSMODEL::Instance().data(LOGSMODEL::Instance().index(i,0),Qt::DisplayRole).toString() << endl;
	_file.close();
}

void Log_Widget::addfilter_btn_clicked()
{
	QString text = add_filter_edit->text();
	if(text=="")
		return;
	if(text.contains("/"))
	{
		if(text.at(0)=='/')
			text.remove(0,1);
		QStringList internal_keys =text.split("/");
		makelistbranch(filter_tree->invisibleRootItem(),internal_keys);
	}
	else
	{
		QStringList internal_keys;
		internal_keys.append(text);
		if(filter_tree->currentIndex() == QModelIndex())
			makelistbranch(filter_tree->invisibleRootItem(),internal_keys);
		else
			makelistbranch(filter_tree->currentItem(),internal_keys);
	}
}

void Log_Widget::removefilter_btn_clicked()
{
	QModelIndex cur_index = filter_tree->currentIndex();
	if(cur_index != QModelIndex())
		filter_tree->model()->removeRow(cur_index.row(),cur_index.parent());
}
void Log_Widget::savefilters_btn_clicked()
{
	QTreeWidgetItem* root_item = filter_tree->invisibleRootItem();
	if(root_item->childCount()==0)
		return;
	QStringList filtersPath;
	makeFilterPath(root_item,"",filtersPath);
	LOGSMODEL::Instance().setFilterSettings(filtersPath);
}

void Log_Widget::makeFilterPath(QTreeWidgetItem* item,QString path,QStringList& filtersPath)
{

	if(item->childCount()==0)
		filtersPath.append(path);
	else
	{
		if(path!="")
			path+="/";
		for(int i=0;i<item->childCount();i++)
			makeFilterPath(item->child(i),path+item->child(i)->text(0),filtersPath);		
	}
}