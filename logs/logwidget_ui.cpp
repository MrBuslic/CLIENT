#include "logwidget_ui.h"
#include <QTextStream>

Log_Widget::Log_Widget(QWidget *parent): QGroupBox(parent), logging(true), filtering(false)
{
	setFixedSize(327,400);
	setTitle("Управление фильтрами");

    QFont font;
    font.setPointSize(11);
    font.setBold(true);
    font.setFamily(QString::fromUtf8("Arial"));

	//v_layout->addWidget(new QLabel("Дерево фильтров"));

	filter_tree = new QTreeWidget(this);
	filter_tree->setGeometry(15,20,300,180);
	makeFilterTree();
    filter_tree->setFont(font);
    filter_tree->setHeaderHidden(true);

    filter_group = new QGroupBox(this);
    filter_group->setFixedSize(300, 180);
	filter_group->setTitle("Управление протоколом");
    filter_group->setGeometry(15,210,300,180);

	prot_radio = new QRadioButton("Протокол",filter_group);
    prot_radio->setGeometry(QRect(15, 20, 90, 17));

    log_radio = new QRadioButton("Журнал",filter_group);
    log_radio->setGeometry(QRect(15, 40, 82, 17));
   
	filter_edit = new QLineEdit(filter_group);
	filter_edit->setGeometry(QRect(120, 110, 163, 20));

    contain_box = new QCheckBox(filter_group);
    contain_box->setGeometry(QRect(15, 110, 100, 16));
	contain_box->hide();
    filter_lab = new QLabel("Содержит",filter_group);
    filter_lab->setGeometry(QRect(25, 110, 100, 16));

    filterlog_btn = new QPushButton("Применить",filter_group);
    filterlog_btn->setGeometry(QRect(42, 140, 92, 23));

    cancelfilter_btn = new QPushButton("Отмена",filter_group);
    cancelfilter_btn->setGeometry(QRect(162, 140, 92, 23));

    savelog_btn = new QPushButton("Сохранить протокол",filter_group);
    savelog_btn->setGeometry(QRect(120, 50, 163, 23));

    clearlog_btn = new QPushButton("Очистить",filter_group);
	clearlog_btn->setGeometry(QRect(120, 80, 163, 23));

    run_stop_logging_btn = new QPushButton("Приостановить",filter_group);
    run_stop_logging_btn->setGeometry(QRect(120, 20, 163, 23));

    prot_radio->setChecked(true);

	connect(filter_tree, SIGNAL(itemChanged(QTreeWidgetItem*, int)),this,SLOT(filter_tree_itemChanged(QTreeWidgetItem*, int)));
    connect(prot_radio, SIGNAL(clicked()), this, SLOT(radio_clicked()));
    connect(log_radio, SIGNAL(clicked()), this, SLOT(radio_clicked()));
    connect(clearlog_btn, SIGNAL(clicked()), this, SLOT(clearlog_btn_clicked()));
    connect(run_stop_logging_btn, SIGNAL(clicked()), this, SLOT(run_stop_logging()));
    connect(filterlog_btn, SIGNAL(clicked()), this, SLOT(filterlog_btn_clicked()));
    connect(cancelfilter_btn, SIGNAL(clicked()), this, SLOT(cancelfilter_btn_clicked()));
    connect(savelog_btn, SIGNAL(clicked()), this, SLOT(savelog_btn_clicked()));
	connect(filter_edit, SIGNAL(textChanged(QString)),this,SLOT(addUserFilter(QString)));
}



//Обработка нажатия чекбокса в дереве фильтров
void Log_Widget::filter_tree_itemChanged(QTreeWidgetItem * item, int column)
{
	QString tmp_str = item->data(0,2).toString();
	if(item->checkState(column) != 2)
		LOGSMODEL::Instance().remove_filter(tmp_str);
	else
	{
		if(item->childCount()==0)
			LOGSMODEL::Instance().add_filter(tmp_str);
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
	QTreeWidgetItem* tmp_item = new QTreeWidgetItem(parent);
	tmp_item->setFlags(tmp_item->flags()|Qt::ItemIsUserCheckable|Qt::ItemIsTristate);
	tmp_item->setCheckState(0,Qt::Unchecked);
	tmp_item->setText(0, text);
	return tmp_item;
}

//Функция создания дерева фильтров
void Log_Widget::makeFilterTree()
{
	QStringList str_list = LOGSMODEL::Instance().getSettings()->allKeys();
	for(int i=0;i<str_list.count();i++)
	{
		QStringList internal_keys = str_list.at(i).split("/");
		makelistbranch(filter_tree->invisibleRootItem(),internal_keys);
	}
}

//Функция вывода строки на экран
void Log_Widget::show_line(QString str)
{
	if(!filtering)
		return;
	LOGSMODEL::Instance().addData(str);
}

//Функция очистки окна вывода сообщений
void Log_Widget::clearlog_btn_clicked()
{
	LOGSMODEL::Instance().clearLogs();
}

//Функция обработки смены типа выводимых сообщений: журнал,протокол
void Log_Widget::radio_clicked()
{	
	if(!filtering)
		return;
	if(log_radio->isChecked())
	{
		LOGSMODEL::Instance().remove_filter("Протокол");
		LOGSMODEL::Instance().add_filter("Журнал");
	}
	else
	{
		LOGSMODEL::Instance().remove_filter("Журнал");
		LOGSMODEL::Instance().add_filter("Протокол");
	}
}

//Функция отключения журнала и протокола
void Log_Widget::run_stop_logging()
{
	logging = !logging;
	if (logging)
	{
		run_stop_logging_btn->setText(tr("Приостановить"));
		LOGSMODEL::Instance().enable_filters(true);
	}
	else
	{
		run_stop_logging_btn->setText(tr("Возобновить"));
		LOGSMODEL::Instance().enable_filters(false);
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
		LOGSMODEL::Instance().enable_filters(true);
		radio_clicked();
	//}
}

//Функция отключения фильтров
void Log_Widget::cancelfilter_btn_clicked()
{
	filtering = false;
	LOGSMODEL::Instance().enable_filters(false);
}
//Функция добавления фильтра
void Log_Widget::addUserFilter(QString text)
{		
	if(filtering)
	{	
		LOGSMODEL::Instance().remove_filter(previousText);
		LOGSMODEL::Instance().add_filter(text);
		editPreviousText = text;
	}
}

//функция сохранения протокола
void Log_Widget::savelog_btn_clicked()
{
	QFile _file(QFileDialog::getSaveFileName(0, tr("Сохранение протокола")));
	_file.open(QIODevice::WriteOnly);
	QTextStream in(&_file);
	in.setCodec("utf-8");
	LOGSMODEL::Instance().addData("Журнал тест 1");
	LOGSMODEL::Instance().addData("Журнал тест 2");
	LOGSMODEL::Instance().addData("Протокол тест 1");
	LOGSMODEL::Instance().addData("Протокол тест 2");
/*	for (int i = 0; i< LOGSMODEL::Instance().rowCount(QModelIndex()); i++)
		in << LOGSMODEL::Instance().data(LOGSMODEL::Instance().index(i,0),Qt::DisplayRole).toString() << endl;*/
	_file.close();
}