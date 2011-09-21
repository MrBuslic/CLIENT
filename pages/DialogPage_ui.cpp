#include "../main_page/configdialog.h"
#include "DialogPage_ui.h"
#include "../xmlreader/myxmlreader.h"
#include "../logs/logs_model.h"

#include "../additional_thread/execThread.h"
#include "../delegates/table_for_delegate.h"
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
	QFont font2;
    font2.setPointSize(12);
    font2.setBold(true);
    font2.setFamily(QString::fromUtf8("Arial"));
    host_widget->setFont(instruments::firstFont());
	/////////////////////////////
    
	//Главная "схема страницы"
	pageLayout = new QVBoxLayout(host_widget);

	modules_tree_model = new QStandardItemModel;
	modules_tree_selection_model = new QItemSelectionModel(modules_tree_model);
	modules_tree = new QTreeView(host_widget);
	modules_tree->setModel(modules_tree_model);
	modules_tree->setSelectionModel(modules_tree_selection_model);
	modules_tree->setHeaderHidden(true);
	modules_tree->setFont(instruments::firstFont());
	modules_tree->setToolTip("Список групп директив.");
	
	modules_list_model = new QStandardItemModel;
	modules_list = new QListView();
	modules_list->setModel(modules_list_model);
	modules_list->setViewMode(QListView::IconMode);
	modules_list->setIconSize(QSize(40, 40));
	modules_list->setMovement(QListView::Static);
	modules_list->setGridSize(QSize(120, 120));
	modules_list->setWordWrap(true);
    modules_list->setFont(instruments::firstFont());
	modules_list->setToolTip("Список вложенных групп директив и директив текущей группы.");

	searchEdit = new SearchBox(modules_list);
	searchEdit->setListData(XMLReader::Instance().getCommands().keys());
	searchEdit->setToolTip("Панель поиска директив.");

	QGroupBox* cwidget = new QGroupBox();
	cwidget->setFixedHeight(270);
	QVBoxLayout* c_layout = new QVBoxLayout(cwidget);
	c_layout->addWidget(modules_list);
	c_layout->addWidget(searchEdit);
	c_layout->setMargin(0);
	
	QDockWidget* module_dock = new QDockWidget;
	module_dock->setAllowedAreas(Qt::RightDockWidgetArea);
	module_dock->setFeatures(QDockWidget::NoDockWidgetFeatures);
	module_dock->setWidget(cwidget);
	QWidget* lTitleBar = module_dock->titleBarWidget();
	module_dock->setTitleBarWidget(new QWidget());
	delete lTitleBar;
	module_dock->setMinimumWidth(500);

	QMainWindow* main = new QMainWindow;
	modules_tree->setMinimumWidth(200);
	main->setCentralWidget(modules_tree);
	main->setFixedHeight(270);
	main->addDockWidget(Qt::RightDockWidgetArea, module_dock);
	//Таблица параметров (2-ая строка страницы)
	QHBoxLayout* horizontalLayout_2 = new QHBoxLayout();
	
	param_model = new QStandardItemModel;
    param_table = new QTableView(host_widget);
    param_table->setModel(param_model);
 	param_table->setFont(instruments::firstFont());
	param_table->setMinimumHeight(150);
	param_table->setToolTip("Таблица задания параметров выбранной из спика директивы.");
	set_param_header();
	
	chosen_model = new QStandardItemModel;
    chosen_table = new QTableView(host_widget);
    chosen_table->setObjectName(QString::fromUtf8("chosen_table"));
    chosen_table->setModel(chosen_model);
    chosen_table->setFont(instruments::firstFont());
	chosen_table->setMinimumHeight(150);
	chosen_table->setToolTip("Список директив ожидающих выполнения.\nВремя до выполнения задается в левой столбце в соотвествующем формате.");
	set_chosen_header();

	QVBoxLayout* v_layout = new QVBoxLayout;
	QVBoxLayout* v_layout2 = new QVBoxLayout;
	//Имя текщей команды
	QLabel* ch_header = new QLabel("Очередь на выполнение");
	name_lab = new QLabel("Текущая команда: ");
	
	QHBoxLayout* h_layout = new QHBoxLayout;
	v_layout->addWidget(name_lab);
	v_layout->addWidget(param_table);

	v_layout2->addWidget(ch_header,0,Qt::AlignHCenter);
	v_layout2->addWidget(chosen_table);
	horizontalLayout_2->addLayout(v_layout);
	horizontalLayout_2->addLayout(v_layout2);

	QHBoxLayout* horizontalLayout_4 = new QHBoxLayout();

	log_view = new LogView();
	log_w = new LogWindow(log_view);
	dock = new QDockWidget("Окно сообщений");
	dock->setAllowedAreas(Qt::AllDockWidgetAreas);

	dock->setFeatures(QDockWidget::DockWidgetFloatable |QDockWidget::DockWidgetMovable);

	dock->setWidget(log_w);

	horizontalLayout_4->addWidget(dock);
	horizontalLayout_4->addItem(new QSpacerItem(0, 0, QSizePolicy::Minimum, QSizePolicy::Expanding));

	pageLayout->addWidget(main);
	pageLayout->addLayout(h_layout);
	pageLayout->addLayout(horizontalLayout_2);
	pageLayout->addLayout(horizontalLayout_4);
	current_command = NULL;
	
	multidelegate = new MultiDelegate(host_widget->parentWidget()->parentWidget());
	timedelegate = new TimeEditDelegate(host_widget);
	chosen_table->setItemDelegateForColumn(0,timedelegate);
	load_logs_dialog();
	QObject::connect(searchEdit,SIGNAL(finishSearch(QString)),host_widget,SLOT(finishSearh(QString)));
	QObject::connect(modules_tree,SIGNAL(clicked(QModelIndex)),host_widget,SLOT(tree_item_clicked(QModelIndex)));
	QObject::connect(modules_list,SIGNAL(clicked(QModelIndex)),host_widget,SLOT(modules_list_item_clicked(QModelIndex)));
	QObject::connect(modules_list,SIGNAL(doubleClicked(QModelIndex)),host_widget,SLOT(modules_list_item_doubleclicked(QModelIndex)));
	QObject::connect(chosen_table,SIGNAL(doubleClicked(QModelIndex)),host_widget,SLOT(table_item_doubleclicked(QModelIndex)));
	QObject::connect(multidelegate,SIGNAL(changeData()),host_widget,SLOT(commandDataChange()));
	QObject::connect(multidelegate,SIGNAL(needShowTable(com_param*,QVariant)),host_widget,SLOT(showTable(com_param*,QVariant)));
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
	modules = XMLReader::Instance().getModules();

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
	//цикл по вложенным модулям иконка папки в окне
	for (int i=0; i<module->children.count(); i++)
	{
		QStandardItem* tmp_item = new QStandardItem(module->children[i]->name);
		tmp_item->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
		tmp_item->setIcon(QIcon(":/images/archive.PNG"));
		tmp_item->setToolTip(tmp_item->text());
		modules_list_model->appendRow(tmp_item);

	}
	//цикл по командам (включить и т.д. иконка файлика в окне
	for (int i=0; i<module->commands.count(); i++)
	{
		QStandardItem* tmp_item = new QStandardItem(module->commands[i]->name);
		tmp_item->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
		tmp_item->setIcon(QIcon(":/images/file.PNG"));
		tmp_item->setToolTip(tmp_item->text());
		modules_list_model->appendRow(tmp_item);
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
			QVariantList values;
			for(int i=0;i<current_command->params.count();i++)
				values.append("");
			fillParamTable(values);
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
void DialogPage_ui::fillParamTable(const QVariantList& values)
{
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
		QStandardItem *tmpParamValue;
		if(values.at(i).canConvert<QVariantList>())
			tmpParamValue= new QStandardItem(instruments::variantListToString(values[i].toList()));
		else
			tmpParamValue = new QStandardItem(values[i].toString());
		QStandardItem *tmpDescrValue = new QStandardItem(current_command->params[i]->description);
		tmpDescrValue->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
		param_model->setItem(i,0,tmpParamName);
		param_model->setItem(i,1,tmpParamType);
		param_model->setItem(i,2,tmpParamValue);
		param_model->setItem(i,3,tmpDescrValue);
	}
	param_table->setItemDelegateForColumn(2,multidelegate);
	multidelegate->setDefaultData(values);
}
void DialogPage_ui::modules_list_item_doubleclicked(const QModelIndex &index)
{
	if (current_list_module->children.size()&&(index.row()<=(current_list_module->children.size()-1)))
	{
		renew_list(current_list_module->children[index.row()]);
		modules_tree->setExpanded(current_tree_index, true);
		modules_tree->setCurrentIndex(current_tree_index.child(index.row(),0));
	}
	else
	{
		current_command = NULL;
		modules_list_item_clicked(index);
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
	param_table->update();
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

QList<int> DialogPage_ui::getIndexFocusCommandFromChosenModel()
{
	QList<int> list;
	foreach(QModelIndex index,chosen_table->selectionModel()->selectedIndexes())
		if(!list.contains(index.row()))
			list <<index.row();
	qStableSort(list.begin(), list.end(), qGreater<int>());
	return list;
}

QTime DialogPage_ui::getTimeDelay(int i)
{
	return chosen_model->data(chosen_model->index(i,0),Qt::DisplayRole).toTime();
}

void DialogPage_ui::changeCommandstatus(int index,bool status,int time_delay)
{
	if(index>=chosen_model->rowCount())
		return;
	QString str_status;
	status ? str_status = "Выполняется" : str_status = "Завершено";
	chosen_model->setData(chosen_model->index(index,0),QTime(0,0,0,0).addMSecs(time_delay).toString("hh:mm:ss:zzz"));
	chosen_model->setData(chosen_model->index(index,1),str_status);
}
void DialogPage_ui::enableChosenModel()
{
	for(int j=0;j<chosen_model->rowCount();j++)
		for(int i=0;i<chosen_model->columnCount();i++)
			chosen_model->item(j,i)->setEnabled(true);
}
void DialogPage_ui::updateTime(int index)
{
	QTime time = chosen_model->data(chosen_model->index(index,0),Qt::DisplayRole).toTime();
	if(QTime(0,0,0,0).secsTo(time)>0)
		time = time.addSecs(-1);
	chosen_model->setData(chosen_model->index(index,0),time.toString("hh:mm:ss:zzz"));
}

void DialogPage_ui::disableCommandTimeDelay(int index)
{	
	for(int i=0;i<chosen_model->columnCount();i++)
		chosen_model->item(index,i)->setEnabled(false);
}
bool DialogPage_ui::messageBox(bool tested)
{
	if(noNotification)
		return true;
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

	msgBox->setFont(instruments::firstFont());
	int dialog_state = msgBox->exec();
	if(check->checkState() == Qt::Checked)
		noNotification = true;
	return dialog_state==QDialog::Accepted;

}
void DialogPage_ui::chosen_table_item_doubleclicked(CCommand* pc)
{
	current_command = pc->com;
	fillParamTable(pc->values);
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


void DialogPage_ui::searchListItemClicked(const QString &com_name)
{
	QString module_name = findModuleByCommandName(com_name,modules);
	current_tree_index = instruments::findTreeItem(modules_tree_model->invisibleRootItem(),module_name)->index();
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
void DialogPage_ui::showTable(com_param* param,QVariant value)
{
	TableForDelegate* tbl = new TableForDelegate(host_widget);
	tbl->setData(param,value);
	tbl->exec();
	QVariant ret_val = tbl->returnData();
	QModelIndex index = param_table->currentIndex();
	multidelegate->setData(ret_val,index);
	param_model->setData(index,instruments::variantListToString(tbl->returnDataForModel()),Qt::EditRole);
}
bool DialogPage_ui::informationAboutExecMsg()
{
	QMessageBox msg(QMessageBox::Information,"Выполнение директивы","Не все директивы были выполнены.\nВы хотите продолжить?");
	msg.setFont(instruments::firstFont());
	msg.addButton(new QPushButton("Да"),QMessageBox::AcceptRole);
	msg.addButton(new QPushButton("Нет"),QMessageBox::RejectRole);
	return msg.exec();
}
void DialogPage_ui::setCommandEnable(int row)
{
	if(chosen_model->item(row,1)->text()=="В очереди")
		for(int i=0;i<chosen_model->columnCount();i++)
			chosen_model->item(row,i)->setEnabled(true);
}
void DialogPage_ui::resetCommandStatus(int row,int time)
{
	chosen_model->setData(chosen_model->index(row,0),QTime(0,0,0,0).addMSecs(time).toString("hh:mm:ss:zzz"));
	chosen_model->item(row,1)->setText("В очереди");
}
