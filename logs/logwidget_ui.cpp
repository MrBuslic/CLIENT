#include "logwidget_ui.h"
#include <QTextStream>

Log_Widget::Log_Widget(QWidget *parent): QWidget(parent), logging(true), filtering(false)
{
	setFixedSize(280,400);
	/*setMinimumSize(QSize(280, 400));
    setMaximumSize(QSize(280, 400));*/
    QFont font;
    font.setPointSize(11);
    font.setBold(true);
    font.setFamily(QString::fromUtf8("Arial"));
    verticalLayout_2 = new QVBoxLayout(this);
    verticalLayout_2->setSpacing(6);
    verticalLayout_2->setObjectName(QString::fromUtf8("verticalLayout_2"));
    /*QSizePolicy sizePolicy2(QSizePolicy::Fixed, QSizePolicy::Expanding);
    sizePolicy2.setHorizontalStretch(0);
    sizePolicy2.setVerticalStretch(0);*/

	//Дерево фильтров
	filter_tree = new QTreeWidget(this);
	makeFilterTree();
	filter_tree->setFixedSize(270, 150);
	/*filter_tree->setSizePolicy(sizePolicy2);
    filter_tree->setMinimumSize(QSize(270, 150));
    filter_tree->setMaximumSize(QSize(270, 300));*/
    filter_tree->setFont(font);
    filter_tree->setHeaderHidden(true);
    //sizePolicy2.setHeightForWidth(filter_tree->sizePolicy().hasHeightForWidth());
    
    verticalLayout_2->addWidget(filter_tree);

    filter_group = new QGroupBox(this);
    filter_group->setObjectName(QString::fromUtf8("filter_group"));
    filter_group->setMinimumSize(QSize(270, 180));
    filter_group->setMaximumSize(QSize(270, 180));
    prot_radio = new QRadioButton(filter_group);
    prot_radio->setObjectName(QString::fromUtf8("prot_radio"));
    prot_radio->setGeometry(QRect(5, 20, 90, 17));
    log_radio = new QRadioButton(filter_group);
    log_radio->setObjectName(QString::fromUtf8("log_radio"));
    log_radio->setGeometry(QRect(5, 40, 82, 17));
    filter_edit = new QLineEdit(filter_group);
    filter_edit->setObjectName(QString::fromUtf8("filter_edit"));
    filter_edit->setGeometry(QRect(100, 110, 163, 20));
    contain_box = new QCheckBox(filter_group);
    contain_box->setObjectName(QString::fromUtf8("contain_box"));
    contain_box->setGeometry(QRect(5, 110, 100, 16));
    filter_lab = new QLabel(filter_group);
    filter_lab->setObjectName(QString::fromUtf8("filter_lab"));
    filter_lab->setGeometry(QRect(15, 110, 100, 16));
    filterlog_btn = new QPushButton(filter_group);
    filterlog_btn->setObjectName(QString::fromUtf8("filterlog_btn"));
    filterlog_btn->setGeometry(QRect(32, 140, 92, 23));
    cancelfilter_btn = new QPushButton(filter_group);
    cancelfilter_btn->setObjectName(QString::fromUtf8("cancelfilter_btn"));
    cancelfilter_btn->setGeometry(QRect(142, 140, 92, 23));
    savelog_btn = new QPushButton(filter_group);
    savelog_btn->setObjectName(QString::fromUtf8("savelog_btn"));
    savelog_btn->setGeometry(QRect(100, 50, 163, 23));
    clearlog_btn = new QPushButton(filter_group);
    clearlog_btn->setObjectName(QString::fromUtf8("clearlog_btn"));
    clearlog_btn->setGeometry(QRect(100, 80, 163, 23));
    run_stop_logging_btn = new QPushButton(filter_group);
    run_stop_logging_btn->setObjectName(QString::fromUtf8("run_stop_logging_btn"));
    run_stop_logging_btn->setGeometry(QRect(100, 20, 163, 23));
	run_stop_logging_btn->setText(tr("Приостановить"));
	//******************************************************************
	filter_group->setTitle(tr("Управление протоколом"));
    prot_radio->setText(tr("протокол"));
    log_radio->setText(tr("журнал"));
    //contain_box->setText(tr("содержит"));
    filter_lab->setText(tr("Содержит"));
    contain_box->hide();
    filterlog_btn->setText(tr("Применить"));
	cancelfilter_btn->setText(tr("Отмена"));
    savelog_btn->setText(tr("Сохранить протокол"));
    clearlog_btn->setText(tr("Очистить"));

    verticalLayout_2->addWidget(filter_group);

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