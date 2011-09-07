#include "logwidget_ui.h"
#include <QTextStream>
#include "../common_functions/instruments.h"

LogView::LogView(QWidget *_parent):QListView(_parent),scrolling(true)
{
	setFont(instruments::firstFont());

	proxyModel = new MSortFilterProxyModel();
	proxyModel->setDynamicSortFilter(true);
	proxyModel->setFilterKeyColumn(0);
	proxyModel->setSourceModel(&LOGSMODEL::Instance());

	setModel(proxyModel);

	setFlow(QListView::TopToBottom);
	connect(&LOGSMODEL::Instance(),SIGNAL(protocolsLineAdded(QString)),this,SLOT(scrollListToBot()));
	connect(&LOGSMODEL::Instance(),SIGNAL(logsLineAdded(QString)),this,SLOT(scrollListToBot()));

}
void LogView::scrollListToBot()
{
	if(scrolling)
		scrollToBottom();
}

Log_Widget::Log_Widget(QWidget *_parent,QListView *_logsList): QGroupBox(_parent), scrolling(true)
{
	logsList = static_cast<LogView*>(_logsList);

	connect(this,SIGNAL(changeScroll(bool)),logsList,SLOT(setScroll(bool)));
	connect(this,SIGNAL(addFilter(QString)),logsList->model(),SLOT(AddFilter(QString)));
	connect(this,SIGNAL(removeFilter(QString)),logsList->model(),SLOT(RemoveFilter(QString)));
	connect(_parent, SIGNAL(updateRadioState()),this,SLOT(updateFilters()));

	setTitle("Фильтрация сообщений");

	QVBoxLayout* v_layout = new QVBoxLayout(this);

	filter_tree = new QTreeWidget(this);
	makeFilterTree();
    filter_tree->setFont(instruments::firstFont());
    filter_tree->setHeaderHidden(true);
    filter_group = new QGroupBox(this);
    filter_group->setFixedHeight(130);
	filter_group->setTitle("Управление протоколом");
	
	
	QVBoxLayout* v_layout3 = new QVBoxLayout;

	prot_radio = new QRadioButton("Протокол");
    log_radio = new QRadioButton("Журнал");

	v_layout3->addWidget(prot_radio);
	v_layout3->addWidget(log_radio);
	
	QVBoxLayout* v_layout4 = new QVBoxLayout;


	run_stop_logging_btn = new QPushButton("Приостановить",filter_group);
    savelog_btn = new QPushButton("Сохранить протокол",filter_group);
    clearlog_btn = new QPushButton("Очистить",filter_group);

	v_layout4->addWidget(run_stop_logging_btn);
	v_layout4->addWidget(savelog_btn);
	v_layout4->addWidget(clearlog_btn);

   /* contain_box = new QCheckBox(filter_group);
    contain_box->setGeometry(QRect(15, 110, 100, 16));
	contain_box->hide();*/

	QHBoxLayout* h_layout = new QHBoxLayout(filter_group);
	h_layout->addLayout(v_layout3);
	h_layout->addLayout(v_layout4);

	prot_radio->setChecked(true);
		
	filter_edit = new QLineEdit(filter_group);
	filter_edit->setFixedWidth(130);
	filter_lab = new QLabel("Ввод фильтра");
	addfilter_btn = new QPushButton("Добавить фильтр");
	removefilter_btn = new QPushButton("Удалить фильтр");


	QVBoxLayout* v_layout2 = new QVBoxLayout;
	v_layout2->addWidget(filter_lab);
	v_layout2->addWidget(filter_edit);

	QVBoxLayout* v_layout5 = new QVBoxLayout;
	v_layout5->addWidget(removefilter_btn);
	v_layout5->addWidget(addfilter_btn);

	QHBoxLayout* h_layout2 = new QHBoxLayout;
	h_layout2->addLayout(v_layout2);
	h_layout2->addLayout(v_layout5);

	v_layout->addWidget(filter_tree);
	v_layout->addLayout(h_layout2);
	v_layout->addWidget(filter_group);

	connect(filter_tree, SIGNAL(itemChanged(QTreeWidgetItem*, int)),this,SLOT(filter_tree_itemChanged(QTreeWidgetItem*, int)));
    connect(prot_radio, SIGNAL(toggled(bool)), this, SLOT(radio_clicked()));
    connect(clearlog_btn, SIGNAL(clicked()), this, SLOT(clearlog_btn_clicked()));
    connect(run_stop_logging_btn, SIGNAL(clicked()), this, SLOT(run_stop_logging()));
    connect(savelog_btn, SIGNAL(clicked()), this, SLOT(savelog_btn_clicked()));
	connect(filter_edit, SIGNAL(textChanged(QString)),this,SLOT(addUserFilter(QString)));
	connect(addfilter_btn,SIGNAL(clicked()),this,SLOT(addfilter_btn_clicked()));
	connect(removefilter_btn,SIGNAL(clicked()),this,SLOT(removefilter_btn_clicked()));
}



//Изменение списка по нажатию чекбокса 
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
void Log_Widget::makelistbranch(QTreeWidgetItem* parent,QStringList str_list,Qt::CheckState checkstate)
{
	QString tmp_str = str_list.at(0);
	if(chosenFiltersList.contains(tmp_str))
		checkstate = Qt::Checked;
	QTreeWidgetItem* tmp_item = findItem(parent,tmp_str);
	if(tmp_item->text(0)=="")
		tmp_item = makeFilterTreeBranch(parent,tmp_str,checkstate);
	str_list.removeAt(0);
	if(str_list.count()!=0)
		makelistbranch(tmp_item,str_list,checkstate);
}

//Функция создания "листа" на "ветке" дерева фильтров
QTreeWidgetItem* Log_Widget::makeFilterTreeBranch(QTreeWidgetItem* parent,QString text,Qt::CheckState checkstate)
{
	QTreeWidgetItem* item = findItem(rootItem,text);
	if(item->text(0)=="")
	{
		item = new QTreeWidgetItem;(parent);
		item->setFlags(item->flags()|Qt::ItemIsUserCheckable|Qt::ItemIsTristate);
		item->setCheckState(0,checkstate);
		item->setText(0, text);
		parent->addChild(item);
		filter_tree_itemChanged(item,0);
	}
	return item;
}

//Функция создания дерева фильтров
void Log_Widget::makeFilterTree()
{
	rootItem = new QTreeWidgetItem(filter_tree->invisibleRootItem());
	rootItem->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
	rootItem->setText(0, "Фильтры");

	QSettings tmp_settings(QCoreApplication::applicationDirPath()+"/chosen_filters.ini",QSettings::IniFormat,this);
	chosenFiltersList = tmp_settings.allKeys();

	QStringList str_list = LOGSMODEL::Instance().getFilterSettings()->allKeys();
	
	for(int i=0;i<str_list.count();i++)
	{	
		QStringList internal_keys = str_list.at(i).split("/");
		makelistbranch(rootItem,internal_keys,Qt::Unchecked);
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
	scrolling = !scrolling;
	emit changeScroll(scrolling);
	scrolling ? run_stop_logging_btn->setText("Приостановить") : run_stop_logging_btn->setText("Возобновить");
}

//Функция добавления фильтра
void Log_Widget::addUserFilter(QString text)
{	
	if(previousText!="")
		emit removeFilter(previousText);
	previousText = text;
	if(text!="")
		emit addFilter(text);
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
	QTreeWidgetItem* item = rootItem;
	QStringList internal_keys;
	QString text = filter_edit->text();
	if(text=="")
		return;
	if(text.contains("/"))
	{
		if(text.at(0)=='/')
			text.remove(0,1);
		internal_keys =text.split("/");
	}
	else
	{
		internal_keys.append(text);
		if(filter_tree->currentIndex() != QModelIndex())
			item = filter_tree->currentItem();	
	}
	makelistbranch(item,internal_keys,Qt::Checked);
	expandeFilterTree(item);
	
	saveFilters();
}

void Log_Widget::saveFilters()
{
	QStringList filtersPath;
	makeFilterPath(rootItem,"",filtersPath);
	LOGSMODEL::Instance().setFilterSettings(filtersPath);
}

void Log_Widget::expandeFilterTree(QTreeWidgetItem* item)
{
	item->setExpanded(true);

	if(item== rootItem)
		return;

	QTreeWidgetItem* parent = item->parent();
	expandeFilterTree(parent);
}
void Log_Widget::removefilter_btn_clicked()
{
	QModelIndex cur_index = filter_tree->currentIndex();
	
	if(filter_tree->currentItem()== rootItem)
		return;
	if(cur_index != QModelIndex())
		filter_tree->model()->removeRow(cur_index.row(),cur_index.parent());
	
	saveFilters();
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
void Log_Widget::updateFilters()
{
	filter_tree->clear();
	makeFilterTree();
	if(LOGSMODEL::Instance().getProtocolType())
		prot_radio->setChecked(true);
	else
		log_radio->setChecked(true);
}
