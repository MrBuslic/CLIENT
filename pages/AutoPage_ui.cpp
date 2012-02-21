#include "../main_page/configdialog.h"
#include "AutoPage_ui.h"
#include "../delegates/multi_delegate.h"
#include <QScriptEngine>
#include <QScriptEngineDebugger>

InDialog::InDialog(QString text, QString _name, QString _reg_limit, QWidget *parent):QDialog(parent),name(_name),reg_limit(_reg_limit)
{
	setWindowTitle("Ввод значения переменной");
	setWindowFlags(Qt::SubWindow);
	setFont(instruments::firstFont());

	QVBoxLayout* v_layout = new QVBoxLayout(this);

	confirm_btn = new QPushButton("Подтвердить");
	value_field = new QLineEdit(this);

	v_layout->addWidget(new QLabel(text,this));
	v_layout->addWidget(value_field);
	v_layout->addWidget(confirm_btn);

	connect(value_field,SIGNAL(textChanged(QString)),this,SLOT(returnTextColor()));
	connect(confirm_btn,SIGNAL(clicked()),this,SLOT(checkValue()));
}
void InDialog::returnTextColor()
{
	pal.setColor(QPalette::Active,QPalette::Text,Qt::black);
	value_field->setPalette(pal);
}
QString InDialog::getValue()
{
	return value_field->text();
}

void InDialog::checkValue()
{
	if(reg_limit=="0")
		return accept();
	pal.setColor(QPalette::Active,QPalette::Text,Qt::red);
	QScriptEngine eng;
	eng.evaluate(QString("%1 = %2;\n").arg(name).arg(value_field->text()));
	eng.evaluate(reg_limit).toBool() ? accept() : value_field->setPalette(pal);
}

AutoPage_ui::AutoPage_ui(QWidget* host) : host_widget(host),protocolpath(instruments::protocolsFullPath()),processpath(instruments::getProcessDirPath())
{
}

AutoPage_ui::~AutoPage_ui(void)
{
}
void AutoPage_ui::setUpDialog()
{
	//Настройка шрифтов

	QFont font2;
    font2.setPointSize(12);
    font2.setBold(true);
    font2.setFamily(QString::fromUtf8("Arial"));
    host_widget->setFont(instruments::firstFont());
	/////////////////////////////
    
	process_dialog = new ProtocolDialog;
	//Главная "схема страницы"
	QVBoxLayout *pageLayout = new QVBoxLayout(host_widget);
	
	//Дерево модулей (формирование первой строки "схемы страницы")
	QHBoxLayout* horizontalLayout = new QHBoxLayout();
	
	process_tree_model = new QStandardItemModel;
	process_tree_selection_model = new QItemSelectionModel(process_tree_model);
	process_tree = new QTreeView(host_widget);
	process_tree->setModel(process_tree_model);
	process_tree->setSelectionModel(process_tree_selection_model);
	process_tree->setHeaderHidden(true);
	process_tree->setFont(instruments::firstFont());
	process_tree->setSelectionMode(QAbstractItemView::ExtendedSelection);
	process_tree->setToolTip("Список ИОК с результатами их выполнения.\nДля обновления нажмите специально предназначенную для этого кнопку.");

	
	recent_list_model = new QStandardItemModel;
	recent_list = new QListView();
	recent_list->setModel(recent_list_model);
    recent_list->setFont(instruments::firstFont());
	recent_list->setToolTip("Год.Месяц.День_Результат/ИОК");
	
	QWidget* cwidget = new QWidget();
	QLabel* c_title_lab = new QLabel("Результаты выполнения");
	c_title_lab->setAlignment(Qt::AlignHCenter);
	QVBoxLayout* c_layout = new QVBoxLayout(cwidget);
	c_layout->addWidget(c_title_lab);
	c_layout->addWidget(recent_list);
	c_layout->setMargin(0);
	c_layout->setSpacing(0);

	QHBoxLayout* dock_title_layout = new QHBoxLayout;

	QLabel* title_lab = new QLabel("Список ИОК");
	title_lab->setToolTip("ИОК - программа \"Информационное обеспечение контроля (испытаний) БКУПИ\"");
	title_lab->setAlignment(Qt::AlignHCenter);

	QMainWindow* main = new QMainWindow;
	main->setCentralWidget(cwidget);
	main->setFixedHeight(230);
	main->setMinimumWidth(250);
	QDockWidget* module_dock = new QDockWidget(main);
	module_dock->setFeatures(QDockWidget::NoDockWidgetFeatures);
	module_dock->setWidget(process_tree);
	module_dock->setTitleBarWidget(title_lab);
	module_dock->titleBarWidget()->setLayout(dock_title_layout);
	main->addDockWidget(Qt::LeftDockWidgetArea, module_dock);
	module_dock->setMinimumWidth(250);
	horizontalLayout->addWidget(main);

	
	//Таблица очереди команд (3-ая строка страницы)
	QHBoxLayout* horizontalLayout_3 = new QHBoxLayout();

	chosen_model = new QStandardItemModel;
    chosen_table = new RowDDTableView(host_widget);
    chosen_table->setObjectName(QString::fromUtf8("chosen_table"));
    chosen_table->setModel(chosen_model);
    chosen_table->setMinimumSize(QSize(300, 180));
    chosen_table->setFont(instruments::firstFont());
	chosen_table->setSelectionMode(QAbstractItemView::ExtendedSelection);
	chosen_table->setToolTip("Очередь на выполнение. \nВремя до выполнения задается в левой столбце в соотвествующем формате.");
	set_chosen_header();

	horizontalLayout_3->addWidget(chosen_table);


	QHBoxLayout* horizontalLayout_4 = new QHBoxLayout();

	dock = new QDockWidget("Окно сообщений");
	dock->setAllowedAreas(Qt::AllDockWidgetAreas);
	dock->setFeatures(QDockWidget::DockWidgetFloatable |QDockWidget::DockWidgetMovable);
	log_view = new LogView();
	log_w = new LogWindow(log_view);
	dock->setWidget(log_w);
	
	horizontalLayout_4->addWidget(dock);
	horizontalLayout_4->addItem(new QSpacerItem(0, 0, QSizePolicy::Minimum, QSizePolicy::Expanding));

	pageLayout->addLayout(horizontalLayout);
	pageLayout->addLayout(horizontalLayout_3);
	pageLayout->addLayout(horizontalLayout_4);
	chosen_table->setItemDelegateForColumn(0,new TimeEditDelegate(host_widget));
	load_logs_auto();
	load_recent_list();

	QObject::connect(chosen_table, SIGNAL(shiftRows(int,int)), host_widget, SLOT(shiftCommands(int,int)));
	QObject::connect(process_tree, SIGNAL(clicked(QModelIndex)), host_widget,SLOT(tree_item_clicked(QModelIndex)));
	QObject::connect(process_tree, SIGNAL(doubleClicked(QModelIndex)),host_widget,SLOT(tree_item_doubleclicked(QModelIndex)));
	QObject::connect(recent_list,  SIGNAL(doubleClicked(QModelIndex)),host_widget,SLOT(recent_list_item_doubleclicked(QModelIndex)));
	QObject::connect(recent_list,  SIGNAL(clicked(QModelIndex)),host_widget,SLOT(recent_list_item_clicked(QModelIndex)));
}

void AutoPage_ui::set_chosen_header()
{
	QStringList headers;
	headers.push_back("Время");
	headers.push_back("Статус");
	headers.push_back("Процесс");
	chosen_model->setHorizontalHeaderLabels(headers);
    chosen_table->horizontalHeader()->setStretchLastSection(true);
	chosen_table->setColumnWidth(0, 120);
	chosen_table->setColumnWidth(1, 100);
}

boost::shared_ptr<Process> AutoPage_ui::findProcessByPath(QString processPath)
{
	for(int i=0; i<processes.count(); i++)
		if(processes[i]->path == processPath)
			return processes[i];

	LOGSMODEL::Instance().addProtocol("Ошибка: директива с таким именем не найдена.");
	return boost::shared_ptr<Process> ();

}
void AutoPage_ui::makeProtocol(QStandardItem* parentItem, Process* process,QString protocolName)
{
	protocolName.chop(4);
	QString shortName = protocolName.mid(QRegExp("\\d+\\.\\d+\\.\\d+\\_\\d+\\.\\d+\\.\\d+").indexIn(protocolName));
	QString tmp_str;
	if(process->internalPath!="")
		tmp_str = process->internalPath+"+";
	rli_list.insert(QDateTime::fromString(protocolName.left(protocolName.lastIndexOf("_")),"dd.MM.yyyy_HH.mm.ss").toTime_t(),shortName+"/"+tmp_str+process->name);
	QStandardItem* tmp_item = new QStandardItem(shortName);
	tmp_item->setData("log",Qt::UserRole);
	tmp_item->setIcon(QIcon(":/images/journal.gif"));
	tmp_item->setFlags(Qt::ItemIsEnabled);
	parentItem->appendRow(tmp_item);
	process->protocols.append(protocolName);
}
//Составление дерева команд из XML файла
void AutoPage_ui::load_logs_auto()
{
	rli_list.clear();
	process_tree_model->clear();
	updateItem = new QStandardItem(QIcon(":images/refresh.jpeg"),"Обновить список");
	updateItem->setFlags(Qt::ItemIsEnabled);
	process_tree_model->invisibleRootItem()->appendRow(updateItem);
	readDirWithFiles(processpath,process_tree_model->invisibleRootItem());
}


void AutoPage_ui::readDirWithFiles(QString path,QStandardItem* parent)
{
	QDir parentDir(path);
	QStringList dirslist = parentDir.entryList(QDir::NoDotAndDotDot|QDir::Dirs);
	foreach(QString dirName,dirslist)
	{
		QStandardItem* dir_item = new QStandardItem(QIcon(":/images/archive.PNG"),dirName);
		dir_item->setFlags(Qt::ItemIsEnabled);
		dir_item->setData("dir",Qt::UserRole);
		parent->appendRow(dir_item);
		readDirWithFiles(path+"/"+dirName,dir_item);
	}
	QDir logsDir = QDir(protocolpath);
	QStringList filters;
	filters.append("*.js");
	QStringList fileslist = parentDir.entryList(filters,QDir::NoDotAndDotDot|QDir::Files);
	foreach(QString fileName,fileslist)
	{
		boost::shared_ptr<Process> process(new Process);
		process->path = path+"/"+fileName;
		fileName.chop(3);
		process->name = fileName;
		if(path!=processpath)
		{
			process->internalPath = path;
			process->internalPath.remove(processpath+"/").replace("/","+");
		}
		QStandardItem* tmp_item = new QStandardItem(QIcon(":/images/jsfile.png"),fileName);
		tmp_item->setData("jsfile",Qt::UserRole);
		tmp_item->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
		parent->appendRow(tmp_item);	
		if(logsDir.exists())
		{
			QStringList log_filters;
			if(process->internalPath!="")
				log_filters.append(process->internalPath+"+"+fileName+"_*.log");
			else
				log_filters.append(fileName+"_*.log");
			foreach(QString logfileName,logsDir.entryList(log_filters,QDir::NoDotAndDotDot|QDir::Files))
				makeProtocol(tmp_item,process.get(),logfileName);
		}
		processes.push_back(process);
	}
}

void AutoPage_ui::load_recent_list()
{
	recent_list_model->clear();
	for(int_map::iterator i=rli_list.begin();i!=rli_list.end();i++)
	{
		QStandardItem* tmp_item = new QStandardItem(i.value());
		tmp_item->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
		recent_list_model->appendRow(tmp_item);
	}
	recent_list_model->sort(0,Qt::DescendingOrder);
}
void AutoPage_ui::recent_list_item_clicked(const QModelIndex &index)
{
	QString internalPath = index.data().toString().split("/").at(1);
	process_tree->setCurrentIndex(getItemByProcessInternalPath(internalPath.split("+"),process_tree_model->invisibleRootItem())->index());
	current_process = *findProcessByPath(processpath+"/"+internalPath.replace("+","/")+".js");
}
void AutoPage_ui::recent_list_item_doubleclicked(const QModelIndex &index)
{
	QStringList tmp_list = index.data().toString().split("/").at(0).split("+");
	QStandardItem* curTreeItem = process_tree_model->itemFromIndex(process_tree->currentIndex());
	curTreeItem = getItemByProcessInternalPath(tmp_list,curTreeItem);
	process_tree->setCurrentIndex(curTreeItem->index());
	tree_item_doubleclicked(curTreeItem->index());
}

void AutoPage_ui::tree_item_clicked(const QModelIndex &index)
{	
	if(updateItem == process_tree_model->itemFromIndex(index))
		load_logs_auto();
	if("jsfile"==index.data(Qt::UserRole).toString())
		current_process = *findProcessByPath(processpath+"/"+makeInternalPathByModelIndex(index)+".js").get();
	else if("log"==index.data(Qt::UserRole).toString())
		current_process = *findProcessByPath(processpath+"/"+makeInternalPathByModelIndex(index.parent())+".js").get();
}

void AutoPage_ui::tree_item_doubleclicked(const QModelIndex &index)
{	
	if("log"!=index.data(Qt::UserRole).toString())
		return;
	QString tmp_str = index.data().toString();
	process_dialog->makeTimeMap(tmp_str.left(tmp_str.indexOf('_')));
	process_dialog->setWindowTitle(tmp_str+"/"+index.parent().data().toString());
	process_dialog->loadData(protocolpath,current_process.protocols.at(index.row())+".log");
	process_dialog->exec();
}

QStringList AutoPage_ui::selectedProcessesInTree()
{
	QStringList processPathList;
	foreach(QModelIndex index,process_tree_selection_model->selectedIndexes())
		if("jsfile"==index.data(Qt::UserRole).toString())
			processPathList.push_back(processpath+"/"+makeInternalPathByModelIndex(index)+".js");
	return processPathList;
}

QStringList AutoPage_ui::addProcessToQueue()
{
	QStringList processList;
	if(process_tree->isActiveWindow())
	{
		foreach(QModelIndex index,process_tree_selection_model->selectedIndexes())
		{
			if("jsfile"==index.data(Qt::UserRole).toString())
			{
				boost::shared_ptr<Process> tmp_proc = findProcessByPath(processpath+"/"+makeInternalPathByModelIndex(index)+".js");
				processList << tmp_proc->name << tmp_proc->path;
			
				QList<QStandardItem*> chosen_list;
				chosen_list.push_back(new QStandardItem(QTime(0,0,0,0).toString("hh:mm:ss:zzz")));
				QStandardItem *tmpStatus = new QStandardItem("В очереди");
				tmpStatus->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
				chosen_list.push_back(tmpStatus);
				QStandardItem *tmpProcess = new QStandardItem(tmp_proc->name);
				tmpProcess->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
				chosen_list.push_back(tmpProcess);
				chosen_model->invisibleRootItem()->appendRow(chosen_list);
			}
		}
	}
	return processList;
}


void AutoPage_ui::deleteProcessFromChosenModel(int row)
{
	chosen_model->removeRow(row);
}

void AutoPage_ui::clearChosenModel()
{
	chosen_model->clear();
	set_chosen_header();
}

void AutoPage_ui::enableChosenModel()
{
	for(int j=0;j<chosen_model->rowCount();j++)
		for(int i=0;i<chosen_model->columnCount();i++)
			chosen_model->item(j,i)->setEnabled(true);
}
void AutoPage_ui::updateTime(int row)
{
	QTime time = chosen_model->data(chosen_model->index(row,0),Qt::DisplayRole).toTime();
	if(QTime(0,0,0,0).secsTo(time)>0)
		time = time.addSecs(-1);
	chosen_model->setData(chosen_model->index(row,0),time.toString("hh:mm:ss:zzz"));
}

void AutoPage_ui::disableProcessTimeDelay(int row)
{
	for(int i=0;i<chosen_model->columnCount();i++)
		chosen_model->item(row,i)->setEnabled(false);
}
void AutoPage_ui::addProtocolToTree(const QString& processPath, const QString& protocolName)
{
	boost::shared_ptr<Process> proc = findProcessByPath(processPath);
	QString i_path(proc->internalPath+"+"+proc->name);
	QStandardItem* item = getItemByProcessInternalPath(i_path.split("+"),process_tree_model->invisibleRootItem());
	makeProtocol(item,proc.get(),proc->internalPath+"+"+proc->name+"_"+protocolName);
	
	load_recent_list();
}
QString AutoPage_ui::makeInternalPathByModelIndex(const QModelIndex& index)
{
	QString text = index.data().toString();
	if(index.parent() != process_tree->rootIndex())
		return makeInternalPathByModelIndex(index.parent())+"/"+text;
	return text;
}

void AutoPage_ui::serverErrorDialogInAutoMode(QString error)
{
	chosen_model->setData(chosen_model->index(0,0),"00:00:00:000");
	QPushButton* repeat_but = new QPushButton("Повторить выполнение оператора");
	QPushButton* resume_but = new QPushButton("Продолжить процесс управления");
	QPushButton* to_dm_but = new QPushButton("Выйти в ДИАЛОГ");
	QPushButton* abort_but = new QPushButton("Прекратить контроль");

	QDialog* controlDialog = new QDialog;
	controlDialog->setFont(instruments::firstFont());
	controlDialog->setWindowFlags(Qt::SubWindow);
	controlDialog->setWindowTitle("Ошибка на сервере. Выберите действие");
	controlDialog->setMinimumSize(300,250);
	QVBoxLayout* v_layout = new QVBoxLayout(controlDialog);
	QTextEdit* text_edit = new QTextEdit;
	text_edit->setFont(instruments::firstFont());
	text_edit->setFixedHeight(100);
	text_edit->setText(error);
	v_layout->addWidget(text_edit);

	QHBoxLayout* h_layout = new QHBoxLayout;
	
	h_layout->addWidget(to_dm_but);
	h_layout->addWidget(abort_but);
	v_layout->addWidget(repeat_but);
	v_layout->addWidget(resume_but);
	v_layout->addLayout(h_layout);

	QObject::connect(resume_but, SIGNAL(clicked()),	controlDialog,								SLOT(accept()));
	QObject::connect(abort_but,  SIGNAL(clicked()),	controlDialog,								SLOT(accept()));
	QObject::connect(to_dm_but,  SIGNAL(clicked()),	controlDialog,								SLOT(accept()));
	QObject::connect(repeat_but, SIGNAL(clicked()),	controlDialog,								SLOT(accept()));

	QObject::connect(resume_but, SIGNAL(clicked()), &ITCObject::Instance().getAutoExecThread(), SLOT(resume()));
	QObject::connect(abort_but,  SIGNAL(clicked()), &ITCObject::Instance().getAutoExecThread(), SLOT(stopEvaluate()));
	QObject::connect(to_dm_but,  SIGNAL(clicked()), &ITCObject::Instance().getAutoExecThread(), SLOT(toDM()));
	QObject::connect(repeat_but, SIGNAL(clicked()), &ITCObject::Instance().getAutoExecThread(), SLOT(restartLC()));

	controlDialog->exec();
}
void AutoPage_ui::inputValueDialog(const QString& text, const QString& name, const QString& reg_lim)
{
	InDialog in_dial(text,name,reg_lim);
	in_dial.exec();
	
	ITCObject::Instance().writeRes(in_dial.getValue());
	SetEvent(ITCObject::Instance().inputDataEvent);
}

QTime AutoPage_ui::getTimeDelay(int row)
{
	return chosen_model->data(chosen_model->index(row,0),Qt::DisplayRole).toTime();
}
void AutoPage_ui::changeCommandstatus(int row,bool executing,int time_delay)
{
	if(row>=chosen_model->rowCount())
		return;
	QString str_status;
	executing ? str_status = "Выполняется" : str_status = "Завершено";
	chosen_model->setData(chosen_model->index(row,0),QTime(0,0,0,0).addMSecs(time_delay).toString("hh:mm:ss:zzz"));
	chosen_model->setData(chosen_model->index(row,1),str_status);
}
QList<int> AutoPage_ui::getIndexFocusCommandFromChosenModel()
{
	QList<int> list;
	foreach(QModelIndex index,chosen_table->selectionModel()->selectedIndexes())
		if(!list.contains(index.row()))
			list <<index.row();
	qStableSort(list.begin(), list.end(), qGreater<int>());
	return list;
}
QStandardItem* AutoPage_ui::getItemByProcessInternalPath(QStringList internalPath, QStandardItem *parentItem)
{
	QString itemName = internalPath.takeFirst();
	for(int i=0;i<parentItem->rowCount();i++)
	{
		QStandardItem* item = parentItem->child(i,0);
		if(item->text()==itemName)
		{
			if(internalPath.count()==0)
				return item;
			return getItemByProcessInternalPath(internalPath,item);
		}
	}
	return new QStandardItem();
}
void AutoPage_ui::setProcessEnable(int row)
{
	if(chosen_model->item(row,1)->text()=="В очереди")
		for(int i=0;i<chosen_model->columnCount();i++)
			chosen_model->item(row,i)->setEnabled(true);
}

void AutoPage_ui::resetProcessStatus(int row,int time)
{
	chosen_model->setData(chosen_model->index(row,0),QTime(0,0,0,0).addMSecs(time).toString("hh:mm:ss:zzz"));
	chosen_model->item(row,1)->setText("В очереди");
}
