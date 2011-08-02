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
    QFont font;
    font.setPointSize(11);
    font.setBold(true);
    font.setFamily(QString::fromUtf8("Arial"));


	QFont font2;
    font2.setPointSize(12);
    font2.setBold(true);
    font2.setFamily(QString::fromUtf8("Arial"));
    host_widget->setFont(font);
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
	modules_tree->setFont(font);
	modules_tree->setSelectionMode(QAbstractItemView::ExtendedSelection);
	

	modules_list_model = new QStandardItemModel;
	modules_list = new QListView();
	modules_list->setModel(modules_list_model);
	modules_list->setViewMode(QListView::IconMode);
	modules_list->setIconSize(QSize(40, 40));
	modules_list->setMovement(QListView::Static);
	modules_list->setGridSize(QSize(120, 120));
	modules_list->setWordWrap(true);
    modules_list->setMinimumSize(180,200);
    modules_list->setFont(font);
	
	QMainWindow* main = new QMainWindow;
	main->setCentralWidget(modules_list);
	main->setFixedHeight(230);
	main->setMinimumWidth(700);
	QDockWidget* module_dock = new QDockWidget(main);
	module_dock->setAllowedAreas(Qt::LeftDockWidgetArea);
	module_dock->setFeatures(QDockWidget::NoDockWidgetFeatures);
	module_dock->setWidget(modules_tree);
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
    chosen_table->setFont(font);
	chosen_table->setSelectionMode(QAbstractItemView::ExtendedSelection);
	set_chosen_header();

	horizontalLayout_3->addWidget(chosen_table);


	QHBoxLayout* horizontalLayout_4 = new QHBoxLayout();

	dock = new QDockWidget("Окно сообщений");
	dock->setAllowedAreas(Qt::AllDockWidgetAreas);
	dock->setFeatures(QDockWidget::DockWidgetFloatable |QDockWidget::DockWidgetMovable);
	
	log_view = new QListView;
	log_view->setFont(font);
	MSortFilterProxyModel *mmm = new MSortFilterProxyModel();
	mmm->setDynamicSortFilter(true);
	mmm->setFilterRegExp(".*");
	mmm->setSourceModel(&LOGSMODEL::Instance());
	log_view->setModel(mmm);

	proxyModel = new MSortFilterProxyModel(host_widget);
	proxyModel->setDynamicSortFilter(true);
	proxyModel->setFilterKeyColumn(0);

	LOGSMODEL::Instance().setFilterProxy(proxyModel);
	proxyModel->setSourceModel(&LOGSMODEL::Instance());
	log_view->setModel(proxyModel);

	log_view->setFlow(QListView::TopToBottom);
	
	dock->setWidget(log_view);

	horizontalLayout_4->addWidget(dock);
	horizontalLayout_4->addItem(new QSpacerItem(0, 0, QSizePolicy::Minimum, QSizePolicy::Expanding));

	pageLayout->addLayout(horizontalLayout);
	pageLayout->addLayout(horizontalLayout_3);
	pageLayout->addLayout(horizontalLayout_4);
	current_process = NULL;
	load_logs_auto();
	QObject::connect(modules_tree,SIGNAL(clicked(QModelIndex)),host_widget,SLOT(tree_item_clicked(QModelIndex)));
	QObject::connect(modules_tree,SIGNAL(doubleClicked(QModelIndex)),host_widget,SLOT(tree_item_doubleclicked(QModelIndex)));
	QObject::connect(modules_list,SIGNAL(doubleClicked(QModelIndex)),host_widget,SLOT(modules_list_item_doubleclicked(QModelIndex)));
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
//Составление дерева команд из XML файла
void AutoPage_ui::load_logs_auto()
{
   /*QFileDialog::getOpenFileName(this, tr("Open Bookmark File"),QDir::currentPath(),tr("XML Files (*.xml)"));*/
	QStringList dirslist = QDir(QDir::currentPath()+"/processes").entryList(QDir::NoDotAndDotDot|QDir::Dirs);
	foreach(QString dirName,dirslist)
	{	
		QStandardItem* dir_item = new QStandardItem(dirName);
		dir_item->setFlags(Qt::ItemIsEnabled);
		QDir logsDir = QDir(QDir::currentPath()+"/Протоколы");
		QStringList fileslist = QDir(QDir::currentPath()+"/processes"+"/"+dirName).entryList(QDir::NoDotAndDotDot|QDir::Files);
		foreach(QString fileName,fileslist)
		{
			if(fileName.right(2)=="js")
			{
				Process* process = new Process;
				process->path = QDir::currentPath()+"/processes"+"/"+dirName+"/"+fileName;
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
						if(logfileName.contains(fileName)&&logfileName.right(3)=="log")
						{
							Protocol* protocol = new Protocol;
							protocol->path = logsDir.path()+"/"+logfileName;
							logfileName.chop(4);
							QString tmp_str = logfileName.mid(logfileName.indexOf('_')+1);
							protocol->name = tmp_str;
							QStandardItem* tmp_include_item = new QStandardItem(logfileName);
							tmp_include_item->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
							tmp_item->appendRow(tmp_include_item);
							process->protocols.append(protocol);
						}
				}
				processes.push_back(process);
			}
		}
		modules_tree_model->invisibleRootItem()->appendRow(dir_item);
	}
}



//обновление списка
void AutoPage_ui::renew_list(Module* module)
{


	/*current_list_module = module;
	modules_list_model->clear();
	//name_lab->setText("");
	current_command = NULL;
	//цикл по вложенным модулям иконка папки в окне
	for (int i=0; i<module->children.count(); i++)
	{
		QStandardItem* tmp_item = new QStandardItem(module->children[i]->name);
		tmp_item->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
		modules_list_model->appendRow(tmp_item);
		tmp_item->setIcon(QIcon(":/images/archive.PNG"));
	}
	//цикл по командам (включить и т.д. иконка файлика в окне
	for (int i=0; i<module->commands.count(); i++)
	{
		QStandardItem* tmp_item = new QStandardItem(module->commands[i]->name);
		tmp_item->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
		modules_list_model->appendRow(tmp_item);
		tmp_item->setIcon(QIcon(":/images/file.PNG"));
	}*/
}

void AutoPage_ui::modules_list_item_doubleclicked(const QModelIndex &index)
{
	/*if (current_list_module->children.size()&&(index.row()<=(current_list_module->children.size()-1)))
	{
		renew_list(current_list_module->children[index.row()]);
		modules_tree->setExpanded(current_tree_index, true);
		modules_tree->setCurrentIndex(current_tree_index.child(index.row(),0));
		modules_tree_selection_model->select(current_tree_index.child(index.row(),0), QItemSelectionModel::Select);
	}*/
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
	QString date = tmp_str.left(tmp_str.indexOf('_'));
	process_dialog->setDate(date);
	process_dialog->loadData(current_process->protocols.at(index.row())->path);
	process_dialog->exec();
}

//рекурсивный поиск пути из корня и выдача указателя найденного модуля
Module* AutoPage_ui::find_module(const QModelIndex &index)
{
	QModelIndex tmp_index;
	if (index.parent()==tmp_index)
		return modules[index.row()];
	else
		return find_module(index.parent())->children[index.row()];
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

QVector<int> AutoPage_ui::deleteProcessFromChosenModel()
{
	QVector<int> ret_indexex;
	QModelIndexList list = chosen_table->selectionModel()->selectedIndexes();
	qStableSort(list.begin(),list.end(),qGreater<QModelIndex>());
	foreach(QModelIndex index,list)
	{
		ret_indexex.push_back(index.row());
		chosen_model->removeRow(index.row());
	}
	return ret_indexex;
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
int AutoPage_ui::getIndexFocusCommandFromChosenModel()
{
	return chosen_table->currentIndex().row();
}
