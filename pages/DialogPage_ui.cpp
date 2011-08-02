#include "../main_page/configdialog.h"
#include "DialogPage_ui.h"
#include "../xmlreader/myxmlreader.h"
#include "../logs/logs_model.h"
#include "../searchwindow/searchwindow.h"

DialogPage_ui::DialogPage_ui(QWidget* host) : host_widget(host)
{
}

DialogPage_ui::~DialogPage_ui(void)
{
}
void DialogPage_ui::setUpDialog()
{
	noNotification = false;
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
	
	//Путь + лист модулей
	
	path_lab = new QLabel;
    path_lab->setFont(font2);
	path_lab->setAlignment(Qt::AlignHCenter);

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
	module_dock->setTitleBarWidget(path_lab);
	main->addDockWidget(Qt::LeftDockWidgetArea, module_dock);
	module_dock->setMinimumWidth(600);
	horizontalLayout->addWidget(main);


	//Таблица параметров (2-ая строка страницы)
	QHBoxLayout* horizontalLayout_2 = new QHBoxLayout();
	
	param_model = new QStandardItemModel;
    param_table = new QTableView(host_widget);
    param_table->setModel(param_model);
    param_table->setMinimumSize(QSize(500, 180));
    param_table->setMaximumSize(QSize(16777215, 180));
	param_table->setFont(font);

	set_param_header();
	horizontalLayout_2->addWidget(param_table);
	
	//Таблица очереди команд (3-ая строка страницы)
	QHBoxLayout* horizontalLayout_3 = new QHBoxLayout();

	chosen_model = new QStandardItemModel;
    chosen_table = new QTableView(host_widget);
    chosen_table->setObjectName(QString::fromUtf8("chosen_table"));
    chosen_table->setModel(chosen_model);
    chosen_table->setMinimumSize(QSize(300, 180));
    chosen_table->setMaximumSize(QSize(16777215, 180));
    chosen_table->setFont(font);
	set_chosen_header();

	horizontalLayout_3->addWidget(chosen_table);

	//Лист логов (4-ая строка страницы) Еще не подрубил
	QHBoxLayout* horizontalLayout_4 = new QHBoxLayout();

	dock = new QDockWidget("Окно сообщений");
	dock->setAllowedAreas(Qt::AllDockWidgetAreas);
	dock->setFeatures(QDockWidget::DockWidgetFloatable |QDockWidget::DockWidgetMovable);
	
	log_view = new QListView;
	log_view->setFont(font);
/*	MSortFilterProxyModel *mmm = new MSortFilterProxyModel();
	mmm->setDynamicSortFilter(true);
	mmm->setFilterRegExp(".*");
	mmm->setSourceModel(&LOGSMODEL::Instance());
	log_view->setModel(mmm);*/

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

	//Имя текщей команды
	name_lab = new QLabel("Текущая команда: ");
	name_lab->setFixedHeight(30);
	search_btn = new QPushButton("Поиск");

	QHBoxLayout* h_layout = new QHBoxLayout;
	h_layout->addWidget(name_lab);
	h_layout->addWidget(search_btn,0,Qt::AlignRight);

	pageLayout->addLayout(horizontalLayout);
	pageLayout->addLayout(h_layout);
	pageLayout->addLayout(horizontalLayout_2);
	pageLayout->addLayout(horizontalLayout_3);
	pageLayout->addLayout(horizontalLayout_4);
	current_command = NULL;

	multidelegate = new MultiDelegate(host_widget);

	load_logs_dialog();
	QObject::connect(modules_tree,SIGNAL(clicked(QModelIndex)),host_widget,SLOT(tree_item_clicked(QModelIndex)));
	QObject::connect(modules_list,SIGNAL(clicked(QModelIndex)),host_widget,SLOT(modules_list_item_clicked(QModelIndex)));
	QObject::connect(modules_list,SIGNAL(doubleClicked(QModelIndex)),host_widget,SLOT(modules_list_item_doubleclicked(QModelIndex)));
	QObject::connect(chosen_table,SIGNAL(doubleClicked(QModelIndex)),host_widget,SLOT(table_item_doubleclicked(QModelIndex)));
	QObject::connect(multidelegate,SIGNAL(changeData()),host_widget,SLOT(commandDataChange()));
	QObject::connect(search_btn,SIGNAL(clicked()),host_widget,SLOT(search_btn_clicked()));
}
void DialogPage_ui::set_param_header()
{
	QStringList headers;
	headers.push_back("Параметр");
	headers.push_back("Тип");
	headers.push_back("Значение");
	headers.push_back("Описание");
	param_model->setHorizontalHeaderLabels(headers);
    param_table->horizontalHeader()->setStretchLastSection(true);
	param_table->setColumnWidth(0, 100);
	param_table->setColumnWidth(1, 100);
	param_table->setColumnWidth(2, 100);
	param_table->horizontalHeader()->setResizeMode(QHeaderView::ResizeToContents);

}

void DialogPage_ui::set_chosen_header()
{
	QStringList headers;
	headers.push_back("Задержка");
	headers.push_back("Статус");
	headers.push_back("Оператор");
	chosen_model->setHorizontalHeaderLabels(headers);
    chosen_table->horizontalHeader()->setStretchLastSection(true);
	chosen_table->setColumnWidth(0, 120);
	chosen_table->setColumnWidth(1, 100);
}

//Составление дерева команд из XML файла
void DialogPage_ui::load_logs_dialog()
{
	QString fileName ="Directives/directive.xml";
	MyXMLReader reader;
	if(QString("SUCCESS!")!=reader.openFile(fileName))
		QMessageBox::critical(0,"Ошибка загрузки списка диалогового режима!",reader.openFile(fileName),QMessageBox::Ok);
	modules = reader.getModules();
	commandsList.append(reader.getCommands());
    for (int i=0;i<modules.count();i++)
    	build_tree(modules[i], modules_tree_model->invisibleRootItem());
}


//обновление дерева
void DialogPage_ui::build_tree(Module* module, QStandardItem* _parent)
{
	QStandardItem* tmp_item = new QStandardItem(module->name);
	tmp_item->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
	_parent->appendRow(tmp_item);
	tmp_item->setIcon(QIcon(":/images/archive.PNG"));
	for (int i=0; i<module->children.count(); i++)
		build_tree(module->children[i],tmp_item);

}

//обновление списка
void DialogPage_ui::renew_list(Module* module)
{
	current_list_module = module;
	modules_list_model->clear();
	//name_lab->setText("");
	param_model->clear();
	current_command = NULL;
	name_lab->setText("Текущая команда: ");
	set_param_header();
	path_lab->setText(module->path);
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
	}
}

void DialogPage_ui::modules_list_item_clicked(const QModelIndex &index)
{
	int tmp_ind = index.row()-current_list_module->children.size();
	if (current_list_module->commands.size()&&(tmp_ind>=0))
	{
		if (current_command != current_list_module->commands[tmp_ind])
		{
			current_command = current_list_module->commands[tmp_ind];
			param_model->clear();
			set_param_header();
			name_lab->setText("Текущая команда: " + current_command->name);
			multidelegate->setParam(&current_command->params);
			for (int i = 0;i<current_command->params.count();i++)
			{
				QStandardItem *tmpParamType = new QStandardItem;
				tmpParamType->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
				QStandardItem *tmpParamName = new QStandardItem(current_command->params[i]->name);
				tmpParamName->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
				tmpParamType->setText(current_command->params[i]->param_type);
				QStandardItem *tmpParamValue = new QStandardItem("");
				QStandardItem *tmpDescrValue = new QStandardItem(current_command->params[i]->description);
				tmpDescrValue->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
				param_model->setItem(i,0,tmpParamName);
				param_model->setItem(i,1,tmpParamType);
				param_model->setItem(i,2,tmpParamValue);
				param_model->setItem(i,3,tmpDescrValue);
			}
			param_table->setItemDelegateForColumn(2,multidelegate);
		}
	}
	else
	{
		param_model->clear();
		set_param_header();
		current_command = NULL;
		name_lab->setText("Текущая команда: ");
	}
}

void DialogPage_ui::modules_list_item_doubleclicked(const QModelIndex &index)
{
	if (current_list_module->children.size()&&(index.row()<=(current_list_module->children.size()-1)))
	{
		renew_list(current_list_module->children[index.row()]);
		modules_tree->setExpanded(current_tree_index, true);
		modules_tree->setCurrentIndex(current_tree_index.child(index.row(),0));
	}
}

void DialogPage_ui::tree_item_clicked(const QModelIndex &index)
{
	QModelIndex tmp_ind;
	Module* tmp_module = find_module(index);
	current_tree_index = index;
	renew_list(tmp_module);
}

//рекурсивный поиск пути из корня и выдача указателя найденного модуля
Module* DialogPage_ui::find_module(const QModelIndex &index)
{
	QModelIndex tmp_index;
	if (index.parent()==tmp_index)
		return modules[index.row()];
	else
		return find_module(index.parent())->children[index.row()];
}


Command* DialogPage_ui::getCommand()
{
	if(current_command==NULL)
		return NULL;
	else
		return current_command;
}
QVariantList DialogPage_ui::getCommandValues()
{
	if(current_command==NULL)
		return QVariantList();
	else
		return multidelegate->returnData();
}

void DialogPage_ui::addCommandToQueue(QString name)
{
		set_chosen_header();

		QList<QStandardItem*> chosen_list;
		chosen_list.push_back(new QStandardItem(QTime(0,0,0,0).toString("hh:mm:ss:zzz")));

		QStandardItem *tmpStatus = new QStandardItem("В очереди");
		tmpStatus->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
		chosen_list.push_back(tmpStatus);

		QStandardItem *tmpCommand = new QStandardItem(name);
		tmpCommand->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
		chosen_list.push_back(tmpCommand);

		chosen_model->invisibleRootItem()->appendRow(chosen_list);
}

void DialogPage_ui::deleteCommandFromChosenModel(int n)
{
	chosen_model->removeRow(n);
}

void DialogPage_ui::clearChosenModel()
{
	chosen_model->clear();
	if(current_command!=NULL)
		name_lab->setText("Текущая команда: " + current_command->name);
	else
		name_lab->setText("Текущая команда: ");
	set_chosen_header();
}

int DialogPage_ui::getIndexFocusCommandFromChosenModel()
{
	return chosen_table->currentIndex().row();
}

QTime DialogPage_ui::getTimeDelay(int i)
{
	return chosen_model->data(chosen_model->index(i,0),Qt::DisplayRole).toTime();
}

void DialogPage_ui::changeCommandstatus()
{
	name_lab->setText("Текущая команда: " + chosen_model->data(chosen_model->index(0,2),Qt::DisplayRole).toString());
	if(chosen_model->rowCount()>0)
	{
		chosen_model->setData(chosen_model->index(0,1),"Выполняется");
		chosen_model->setData(chosen_model->index(0,0),QTime(0,0,0,0).toString("hh:mm:ss:zzz"));
	}
}

void DialogPage_ui::updateTime()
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

void DialogPage_ui::disableCommandTimeDelay()
{	
	for(int i=0;i<chosen_model->columnCount();i++)
		chosen_model->item(0,i)->setEnabled(false);
}
bool DialogPage_ui::messageBox(bool tested)
{
	if(noNotification)
		return true;
	QFont font;
    font.setPointSize(11);
    font.setBold(true);
    font.setFamily(QString::fromUtf8("Arial"));
	QCheckBox* check = new QCheckBox("Отключить это уведомление");
	QPushButton* acceptButton = new QPushButton("Да");
	QPushButton* rejectButton = new QPushButton("Нет");
	QDialog* msgBox = new QDialog;
	QHBoxLayout* h_layout = new QHBoxLayout;
	h_layout->addWidget(acceptButton);
	h_layout->addWidget(rejectButton);
	QVBoxLayout* v_layout = new QVBoxLayout(msgBox);
	QLabel* text = new QLabel("Вы уверены что хотите выполнить директиву?");
	text->setAlignment(Qt::AlignHCenter);
	v_layout->addWidget(text);
	v_layout->addLayout(h_layout);
	v_layout->addWidget(check);
	QObject::connect(acceptButton,SIGNAL(clicked()),msgBox,SLOT(accept()));
	QObject::connect(rejectButton,SIGNAL(clicked()),msgBox,SLOT(reject()));
	if(!tested)
	{
		QMessageBox::critical(0,"Ошибка","МКПА не протестировано. Выполнение директив запрещено. Протестируйте МКПА.",QMessageBox::Ok);
		return false;
	}

	msgBox->setFont(font);
	int dialog_state = msgBox->exec();
	if(check->checkState() == Qt::Checked)
		noNotification = true;
	if(dialog_state==QDialog::Accepted)
		return true;
	else
		return false;
}
void DialogPage_ui::chosen_table_item_doubleclicked(CProcess* pc)
{
	param_model->clear();
	set_param_header();
	name_lab->setText("Текущая команда: " + pc->com->name);
	multidelegate->setParam(&pc->com->params);
	multidelegate->setDefaultData(pc->values);
	for (int i = 0;i<pc->com->params.count();i++)
	{
		QStandardItem *tmpParamType = new QStandardItem;
		tmpParamType->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
		QStandardItem *tmpParamName = new QStandardItem(pc->com->params[i]->name);
		tmpParamName->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
		tmpParamType->setText(pc->com->params[i]->param_type);
		QStandardItem *tmpParamValue;
		if(pc->com->params[i]->matrix_params.count()>0)
			tmpParamValue= new QStandardItem(instruments::variantListToString(pc->values[i].toList()));
		else
			tmpParamValue = new QStandardItem(pc->values[i].toString());
		QStandardItem *tmpDescrValue = new QStandardItem(pc->com->params[i]->description);
		tmpDescrValue->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
		param_model->setItem(i,0,tmpParamName);
		param_model->setItem(i,1,tmpParamType);
		param_model->setItem(i,2,tmpParamValue);
		param_model->setItem(i,3,tmpDescrValue);
	}
	param_table->setItemDelegateForColumn(2,multidelegate);
}
Command* DialogPage_ui::find_command(QString command_name, const QList<Module*>& modules)
{
	for(int i=0; i<modules.count();i++)
	{
		for(int j=0;j<modules.at(i)->commands.count();j++)
			if(modules.at(i)->commands.at(j)->name == command_name)
				return modules.at(i)->commands.at(j);
		Command* tmp_com = find_command(command_name,modules.at(i)->children);
		if(tmp_com!=NULL)
			return tmp_com;
	}
	return NULL;
}

void DialogPage_ui::makeSearchWindow()
{
	SearchWindow* searchWindow = new SearchWindow(static_cast<QDialog*>(host_widget));
	searchWindow->setListData(commandsList);
	searchWindow->exec();

}

void DialogPage_ui::searchListItemClicked(const QString &com_name)
{
	QString module_name = findModuleByCommandName(com_name,modules);
	current_tree_index = modules_tree_model->findItems(module_name).at(0)->index();
	modules_tree->setExpanded(current_tree_index.parent(), true);
	modules_tree->setCurrentIndex(current_tree_index);
	tree_item_clicked(current_tree_index);
	
	QModelIndex listIndex = modules_list_model->findItems(com_name).at(0)->index();
	modules_list_item_clicked(listIndex);
	modules_list->setCurrentIndex(listIndex);

}

QString DialogPage_ui::findModuleByCommandName(const QString& com_name, const QList<Module*>& modules)
{
	for(int i=0; i<modules.count();i++)
	{
		for(int j=0;j<modules.at(i)->commands.count();j++)
			if(modules.at(i)->commands.at(j)->name == com_name)
				return modules.at(i)->name;
		QString tmp_module_name = findModuleByCommandName(com_name,modules.at(i)->children);
		if(tmp_module_name!="")
			return tmp_module_name;
	}
	return "";
}
