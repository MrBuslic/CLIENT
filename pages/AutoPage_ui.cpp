#include "../main_page/configdialog.h"
#include "AutoPage_ui.h"
#include "../xmlreader/myxmlreader.h"


AutoPage_ui::AutoPage_ui(QWidget* host) : host_widget(host)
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
	pageLayout = new QVBoxLayout(host_widget);

	//Дерево модулей (формирование первой строки "схемы страницы")
	QHBoxLayout* horizontalLayout = new QHBoxLayout();

	modules_tree_model = new QStandardItemModel;
	modules_tree_selection_model = new QItemSelectionModel(modules_tree_model);
	modules_tree = new QTreeView(host_widget);
	modules_tree->setModel(modules_tree_model);
	modules_tree->setSelectionModel(modules_tree_selection_model);
	modules_tree->setHeaderHidden(true);
	modules_tree->setFont(instruments::firstFont());
	modules_tree->setSelectionMode(QAbstractItemView::ExtendedSelection);
	
	recent_list_model = new QStandardItemModel;
	recent_list = new QListView();
	recent_list->setModel(recent_list_model);
    recent_list->setFont(instruments::firstFont());
	recent_list->setToolTip("Год.Месяц.День_Результат/ИОК");

	QMainWindow* main = new QMainWindow;
	main->setCentralWidget(recent_list);
	main->setFixedHeight(230);
	main->setMinimumWidth(700);
	QDockWidget* module_dock = new QDockWidget(main);
	module_dock->setAllowedAreas(Qt::LeftDockWidgetArea);
	module_dock->setFeatures(QDockWidget::NoDockWidgetFeatures);
	module_dock->setWidget(modules_tree);
	QLabel *hideTitle = new QLabel("Список ИОК");
	hideTitle->setAlignment(Qt::AlignHCenter);
	module_dock->setTitleBarWidget(hideTitle);
	main->addDockWidget(Qt::LeftDockWidgetArea, module_dock);
	module_dock->setMinimumWidth(600);
	horizontalLayout->addWidget(main);

	
	//Таблица очереди команд (3-ая строка страницы)
	QHBoxLayout* horizontalLayout_3 = new QHBoxLayout();

	chosen_model = new QStandardItemModel;
    chosen_table = new QTableView(host_widget);
    chosen_table->setObjectName(QString::fromUtf8("chosen_table"));
    chosen_table->setModel(chosen_model);
    chosen_table->setMinimumSize(QSize(300, 180));
    chosen_table->setMaximumSize(QSize(16777215, 180));
    chosen_table->setFont(instruments::firstFont());
	chosen_table->setSelectionMode(QAbstractItemView::ExtendedSelection);
	set_chosen_header();

	horizontalLayout_3->addWidget(chosen_table);


	QHBoxLayout* horizontalLayout_4 = new QHBoxLayout();

	dock = new QDockWidget("Окно сообщений");
	dock->setAllowedAreas(Qt::AllDockWidgetAreas);
	dock->setFeatures(QDockWidget::DockWidgetFloatable |QDockWidget::DockWidgetMovable);
	
	log_view = new LogView();

	dock->setWidget(log_view);

	horizontalLayout_4->addWidget(dock);
	horizontalLayout_4->addItem(new QSpacerItem(0, 0, QSizePolicy::Minimum, QSizePolicy::Expanding));

	pageLayout->addLayout(horizontalLayout);
	pageLayout->addLayout(horizontalLayout_3);
	pageLayout->addLayout(horizontalLayout_4);
	current_process = NULL;
	load_logs_auto();
	load_recent_list();
	QObject::connect(modules_tree,SIGNAL(clicked(QModelIndex)),host_widget,SLOT(tree_item_clicked(QModelIndex)));
	QObject::connect(modules_tree,SIGNAL(doubleClicked(QModelIndex)),host_widget,SLOT(tree_item_doubleclicked(QModelIndex)));
	QObject::connect(recent_list,SIGNAL(doubleClicked(QModelIndex)),host_widget,SLOT(recent_list_item_doubleclicked(QModelIndex)));
	QObject::connect(recent_list,SIGNAL(clicked(QModelIndex)),host_widget,SLOT(recent_list_item_clicked(QModelIndex)));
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
int AutoPage_ui::findProcessIndex(QString type,QString name)
{
	for(int i=0;i<processes.count();i++)
	{
		Process* process = processes.at(i);
		if(process->type == type && process->name == name)
			return i;
	}
	return -1;
}
void AutoPage_ui::makeProtocol(QStandardItem* parentItem,const QString& protocolPath, Process* process,QString protocolName)
{
	Protocol* protocol = new Protocol;
	protocol->path = protocolPath+"/"+protocolName;
	protocolName.chop(4);
	protocol->name = protocolName.mid(protocolName.indexOf('_')+1);
	QString ss = protocol->name.left(protocol->name.lastIndexOf("_"));
	rli_list.insert(QDateTime::fromString(ss,"dd.MM.yyyy_HH.mm.ss").toTime_t(),protocol->name+"/"+process->name);
	QStandardItem* tmp_item = new QStandardItem(protocol->name);
	tmp_item->setFlags(Qt::ItemIsEnabled);
	parentItem->appendRow(tmp_item);
	process->protocols.append(protocol);
}
//Составление дерева команд из XML файла
void AutoPage_ui::load_logs_auto()
{
	modules_tree_model->clear();
   /*QFileDialog::getOpenFileName(this, tr("Open Bookmark File"),QCoreApplication::applicationDirPath(),tr("XML Files (*.xml)"));*/
	QStringList dirslist = QDir(QCoreApplication::applicationDirPath()+"/processes").entryList(QDir::NoDotAndDotDot|QDir::Dirs);
	foreach(QString dirName,dirslist)
	{	
		QStandardItem* dir_item = new QStandardItem(dirName);
		dir_item->setFlags(Qt::ItemIsEnabled);
		QDir logsDir = QDir(QCoreApplication::applicationDirPath()+"/Протоколы");
		QStringList fileslist = QDir(QCoreApplication::applicationDirPath()+"/processes"+"/"+dirName).entryList(QDir::NoDotAndDotDot|QDir::Files);
		foreach(QString fileName,fileslist)
		{
			if(fileName.right(2)=="js")
			{
				Process* process = new Process;
				process->path = QCoreApplication::applicationDirPath()+"/processes"+"/"+dirName+"/"+fileName;
				fileName.chop(3);
				process->name = fileName;
				process->type = dirName;
				QStandardItem* tmp_item = new QStandardItem(fileName);
				tmp_item->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
				dir_item->appendRow(tmp_item);	
				if(logsDir.exists())
				{
					QStringList logsfileslist = logsDir.entryList(QDir::NoDotAndDotDot|QDir::Files);
					foreach(QString logfileName,logsfileslist)
						if(logfileName.startsWith(fileName+"_")&&logfileName.right(3)=="log")
							makeProtocol(tmp_item,logsDir.path(),process,logfileName);
				}
				processes.push_back(process);
			}
		}
		modules_tree_model->invisibleRootItem()->appendRow(dir_item);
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
	QString processName = index.data().toString().split("/").at(1);
	QModelIndex ind = instruments::findTreeItem(modules_tree_model->invisibleRootItem(),processName)->index();
	modules_tree->setCurrentIndex(ind);
	tree_item_clicked(ind);
	
}
void AutoPage_ui::recent_list_item_doubleclicked(const QModelIndex &index)
{
	QString dataTime = index.data().toString().split("/").at(0);
	tree_item_doubleclicked(instruments::findTreeItem(modules_tree_model->itemFromIndex(modules_tree->currentIndex()),dataTime)->index());
}
Process* AutoPage_ui::findProcess(const QModelIndex &index)
{
	QString type = modules_tree_model->data(index.parent()).toString();
	QString name = modules_tree_model->data(index).toString();

	return processes.at(findProcessIndex(type,name));
}
void AutoPage_ui::tree_item_clicked(const QModelIndex &index)
{	
	QModelIndex parentIndex = index.parent();
	if(parentIndex!=modules_tree_model->invisibleRootItem()->index())
	{
		if(parentIndex.parent() == modules_tree_model->invisibleRootItem()->index())
			current_process = findProcess(index);
		else 
			current_process = findProcess(index.parent());
	}
}

void AutoPage_ui::tree_item_doubleclicked(const QModelIndex &index)
{	
	QModelIndex parentIndex = index.parent();
	QModelIndex rootIndex = modules_tree_model->invisibleRootItem()->index();
	if(parentIndex==rootIndex||parentIndex.parent()==rootIndex)
		return;
	QString tmp_str = current_process->protocols.at(index.row())->name;
	process_dialog->setDate(tmp_str.left(tmp_str.indexOf('_')));
	process_dialog->setWindowTitle(tmp_str+"/"+parentIndex.data().toString());
	process_dialog->loadData(current_process->protocols.at(index.row())->path);
	process_dialog->exec();
}

QList<Process*> AutoPage_ui::addProcessToQueue()
{
	QList<Process*> processList;
	if(modules_tree->isActiveWindow())
	{
		foreach(QModelIndex index,modules_tree_selection_model->selectedIndexes())
		{
			if(index.parent().parent()==modules_tree_model->invisibleRootItem()->index())
			{
				processList.push_back(findProcess(index));
			
				QList<QStandardItem*> chosen_list;
				chosen_list.push_back(new QStandardItem(QTime(0,0,0,0).toString("hh:mm:ss:zzz")));
				QStandardItem *tmpStatus = new QStandardItem("В очереди");
				tmpStatus->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
				chosen_list.push_back(tmpStatus);
				QStandardItem *tmpProcess = new QStandardItem(processList.back()->name);
				tmpProcess->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
				chosen_list.push_back(tmpProcess);
				chosen_model->invisibleRootItem()->appendRow(chosen_list);
			}
		}
	}
	return processList;
}


void AutoPage_ui::deleteProcessFromChosenModel(int i)
{
	chosen_model->removeRow(i);
}

void AutoPage_ui::clearChosenModel()
{
	chosen_model->clear();
	set_chosen_header();
}

QString AutoPage_ui::getNameFocusProcess()
{
	return chosen_table->currentIndex().row();
}


void AutoPage_ui::changeProcessStatus()
{
	if(chosen_model->rowCount()>0)
	{
		chosen_model->setData(chosen_model->index(0,1),"Выполняется");
		chosen_model->setData(chosen_model->index(0,0),QTime(0,0,0,0).toString("hh:mm:ss:zzz"));
	}
}

void AutoPage_ui::updateTime()
{
	for(int i=0;i<chosen_model->rowCount();i++)
	{
		if(chosen_model->data(chosen_model->index(i,1),Qt::DisplayRole).toString()== "В очереди")
		{
			QTime time = chosen_model->data(chosen_model->index(i,0),Qt::DisplayRole).toTime();
			if(QTime(0,0,0,0).secsTo(time)>0)
				time = time.addSecs(-1);
			
			chosen_model->setData(chosen_model->index(0,0),time.toString("hh:mm:ss:zzz"));
			break;
		}
	}
}

void AutoPage_ui::disableProcessTimeDelay()
{
	chosen_model->item(0,0)->setEditable(false);
}
void AutoPage_ui::addProtocolToTree(const QString& processName, const QString& protocolName)
{
	QStandardItem* item = instruments::findTreeItem(modules_tree_model->invisibleRootItem(),processName);
	makeProtocol(item,QCoreApplication::applicationDirPath()+"/Протоколы",findProcess(item->index()),processName+"_"+protocolName);
	load_recent_list();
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

	QObject::connect(resume_but,SIGNAL(clicked()),controlDialog,SLOT(accept()));
	QObject::connect(abort_but,SIGNAL(clicked()),controlDialog,SLOT(accept()));
	QObject::connect(to_dm_but,SIGNAL(clicked()),controlDialog,SLOT(accept()));
	QObject::connect(repeat_but,SIGNAL(clicked()),controlDialog,SLOT(accept()));

	QObject::connect(resume_but,SIGNAL(clicked()),ITCObject::Instance().getUserExecThread(),SLOT(resume()));
	QObject::connect(abort_but,SIGNAL(clicked()),ITCObject::Instance().getUserExecThread(),SLOT(stopEvaluate()));
	QObject::connect(to_dm_but,SIGNAL(clicked()),ITCObject::Instance().getUserExecThread(),SLOT(toDM()));
	QObject::connect(repeat_but,SIGNAL(clicked()),ITCObject::Instance().getUserExecThread(),SLOT(restartLC()));

	controlDialog->exec();
}

void AutoPage_ui::disableCommandTimeDelay()
{	
	for(int i=0;i<chosen_model->columnCount();i++)
		chosen_model->item(0,i)->setEnabled(false);
}
QTime AutoPage_ui::getTimeDelay(int i)
{
	return chosen_model->data(chosen_model->index(i,0),Qt::DisplayRole).toTime();
}
void AutoPage_ui::changeCommandstatus()
{
	if(chosen_model->rowCount()>0)
	{
		chosen_model->setData(chosen_model->index(0,1),"Выполняется");
		chosen_model->setData(chosen_model->index(0,0),QTime(0,0,0,0).toString("hh:mm:ss:zzz"));
	}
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