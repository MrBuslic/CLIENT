#include "../main_page/configdialog.h"
#include "DialogPage_ui.h"
#include "../xmlreader/myxmlreader.h"
#include "../logs/logs_model.h"

#include "../additional_thread/execThread.h"
#include "../delegates/table_for_delegate.h"
DialogPage_ui::DialogPage_ui(QWidget* host) : host_widget(host),listIconMode(true)
{
}

DialogPage_ui::~DialogPage_ui(void)
{
}
void DialogPage_ui::setUpDialog()
{
	//Настройка шрифтов
	QFont font2;
    font2.setPointSize(12);
    font2.setBold(true);
    font2.setFamily(QString::fromUtf8("Arial"));
    host_widget->setFont(instruments::firstFont());
	/////////////////////////////
    
	//Главная "схема страницы"
	QVBoxLayout *pageLayout = new QVBoxLayout(host_widget);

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
	setModulesListMode(QListView::IconMode);
	modules_list->setMovement(QListView::Static);
	//modules_list->setWordWrap(true);
    modules_list->setFont(instruments::firstFont());
	modules_list->setToolTip("Список вложенных групп директив и директив текущей группы.");

	searchEdit = new SearchBox();
	searchEdit->setListData(XMLReader::Instance().getCommands().keys());
	searchEdit->setToolTip("Панель поиска директив.");

	chg_listview_mode_btn = new QPushButton("Сменить вид");
	chg_listview_mode_btn->setFixedWidth(110);

	QWidget* cwidget = new QWidget();
	QHBoxLayout* c_layout = new QHBoxLayout(cwidget);
	c_layout->addWidget(chg_listview_mode_btn);
	c_layout->addWidget(searchEdit);
	c_layout->setMargin(0);
	c_layout->setSpacing(0);
	

	QDockWidget* module_dock = new QDockWidget;
	module_dock->setFeatures(QDockWidget::NoDockWidgetFeatures);
	module_dock->setWidget(modules_list);
	module_dock->setTitleBarWidget(cwidget);
	module_dock->setMinimumWidth(250);

	QMainWindow* main = new QMainWindow;
	modules_tree->setMinimumWidth(250);
	main->setCentralWidget(modules_tree);
	main->setFixedHeight(270);
	main->addDockWidget(Qt::RightDockWidgetArea, module_dock);

	QHBoxLayout* horizontalLayout_2 = new QHBoxLayout();
	
	param_model = new QStandardItemModel;
    param_table = new QTableView(host_widget);
    param_table->setModel(param_model);
 	param_table->setFont(instruments::firstFont());
	param_table->setMinimumHeight(150);
	param_table->setToolTip("Таблица задания параметров выбранной из спика директивы.");
	set_param_header();
	
	chosen_model = new QStandardItemModel;
    chosen_table = new RowDDTableView(host_widget);
    chosen_table->setObjectName(QString::fromUtf8("chosen_table"));
    chosen_table->setModel(chosen_model);
    chosen_table->setFont(instruments::firstFont());
	chosen_table->setMinimumHeight(150);
	chosen_table->setToolTip("Список директив ожидающих выполнения.\nВремя до выполнения задается в левой столбце в соотвествующем формате.");
	set_chosen_header();

	QVBoxLayout* v_layout = new QVBoxLayout;
	QVBoxLayout* v_layout2 = new QVBoxLayout;
	QHBoxLayout* h_layout = new QHBoxLayout;

	//Имя текщей команды
	QLabel* ch_header = new QLabel("Очередь на выполнение");
	name_lab = new QLabel("Текущая команда: ");
	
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
	chosen_table->setItemDelegateForColumn(0,new TimeEditDelegate(host_widget));
	load_logs_dialog();
	QObject::connect(searchEdit,   SIGNAL(finishSearch(QString)), host_widget, SLOT(finishSearh(QString)));
	QObject::connect(chosen_table, SIGNAL(shiftRows(int,int)),    host_widget, SLOT(shiftCommands(int,int)));
	//QObject::connect(modules_tree,SIGNAL(clicked(QModelIndex)),host_widget,SLOT(tree_item_clicked(QModelIndex)));
	//QObject::connect(modules_list,SIGNAL(clicked(QModelIndex)),host_widget,SLOT(modules_list_item_clicked(QModelIndex)));
	QObject::connect(modules_tree->selectionModel(),SIGNAL(currentChanged(QModelIndex,QModelIndex)),host_widget,SLOT(tree_item_clicked(QModelIndex)));
	QObject::connect(modules_list->selectionModel(),SIGNAL(currentChanged(QModelIndex,QModelIndex)),host_widget,SLOT(modules_list_item_clicked(QModelIndex)));
	QObject::connect(modules_list,SIGNAL(doubleClicked(QModelIndex)),host_widget,SLOT(modules_list_item_doubleclicked(QModelIndex)));
	QObject::connect(chosen_table,SIGNAL(doubleClicked(QModelIndex)),host_widget,SLOT(table_item_doubleclicked(QModelIndex)));
	QObject::connect(multidelegate,SIGNAL(changeData(QAbstractItemModel*,QModelIndex)),host_widget,SLOT(commandDataChange()));
	QObject::connect(multidelegate,SIGNAL(needShowTable(com_param*,QVariant,QString)),host_widget,SLOT(showTable(com_param*,QVariant,QString)));
	QObject::connect(chg_listview_mode_btn,SIGNAL(clicked()),host_widget,SLOT(changeModulesListMode()));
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
void DialogPage_ui::makeModulesListItem(QString text,QString icon_path)
{
	QStandardItem* tmp_item = new QStandardItem(text);
	tmp_item->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
	if(!icon_path.isEmpty())
		tmp_item->setIcon(QIcon(icon_path));
	tmp_item->setToolTip(tmp_item->text());
	modules_list_model->appendRow(tmp_item);
}
void DialogPage_ui::setModulesListMode(QListView::ViewMode mode)
{	
	int icon_size = -1,grid_size = -1;
	modules_list->setViewMode(mode);
	if(mode==QListView::IconMode)
	{
		icon_size = 40;
		grid_size = 120;
	}
	modules_list->setIconSize(QSize(icon_size, icon_size));
	modules_list->setGridSize(QSize(grid_size, grid_size));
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
	for (int i=0; i<module->children.count(); i++)
		makeModulesListItem(module->children[i]->name,":/images/archive.PNG");
	for (int i=0; i<module->commands.count(); i++)
		makeModulesListItem(module->commands[i]->name,":/images/file.PNG");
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
				values.append(current_command->params.at(i)->default_value);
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
		tmpDescrValue->setToolTip(current_command->params[i]->description);
		tmpDescrValue->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
		param_model->setItem(i,0,tmpParamName);
		param_model->setItem(i,1,tmpParamType);
		param_model->setItem(i,2,tmpParamValue);
		param_model->setItem(i,3,tmpDescrValue);
		int dep = current_command->params.at(i)->dependence;
		if(dep>=0) 
		{
			QObject::connect(multidelegate,SIGNAL(changeData(QAbstractItemModel*,QModelIndex)),multidelegate,SLOT(setRowMask(QAbstractItemModel*,QModelIndex)));
			multidelegate->setRowsDependent(dep,i);
		}
	}
	param_table->setItemDelegateForColumn(2,multidelegate);
	multidelegate->setDefaultData(param_model,values);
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
QString DialogPage_ui::getCommandShowValues()
{
	QString show_values_str;
	//param_table->update();
	if(current_command!=NULL)
	{
		for(int i=0; i<param_model->rowCount();i++)
		{
			QString tmp_str = param_model->item(i,2)->text();
			QString type = param_model->item(i,1)->text();
			if(type=="строка")
				tmp_str = "\""+tmp_str+"\",";
			else
				tmp_str += ",";
			show_values_str += tmp_str;
		}
		show_values_str.chop(1);
	}
	return show_values_str;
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

void DialogPage_ui::deleteCommandFromChosenModel(int row)
{
	chosen_model->removeRow(row);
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

QTime DialogPage_ui::getTimeDelay(int row)
{
	return chosen_model->data(chosen_model->index(row,0),Qt::DisplayRole).toTime();
}

void DialogPage_ui::changeCommandstatus(int row,bool executing,int time_delay)
{
	if(row>=chosen_model->rowCount())
		return;
	QString str_status;
	executing  ? str_status = "Выполняется" : str_status = "Завершено";
	chosen_model->setData(chosen_model->index(row,0),QTime(0,0,0,0).addMSecs(time_delay).toString("hh:mm:ss:zzz"));
	chosen_model->setData(chosen_model->index(row,1),str_status);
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

void DialogPage_ui::disableCommandTimeDelay(int row)
{	
	for(int i=0;i<chosen_model->columnCount();i++)
		chosen_model->item(row,i)->setEnabled(false);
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
	if(!com_name.isEmpty())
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
void DialogPage_ui::showTable(com_param* param,QVariant value,QString control_val)
{
	TableForDelegate* tbl = new TableForDelegate(host_widget);
	tbl->setFont(instruments::firstFont());
	if(control_val!="")
		tbl->setMaskMode(control_val,param,value);
	else
		tbl->setData(param,value);
	tbl->exec();

	QVariant ret_val = tbl->returnData();
	QModelIndex index = param_table->currentIndex();

	if(tbl->isConfirmed())
	{
		if(ret_val.toList().count()==0)
		{
			multidelegate->setData(param_model,"",index);
			param_model->setData(index,"",Qt::EditRole);
		}
		else
		{
			multidelegate->setData(param_model,ret_val,index);
			param_model->setData(index,instruments::variantListToString(tbl->returnDataForModel()),Qt::EditRole);
		}
	}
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
bool DialogPage_ui::isFirstColumnElementFocused()
{
	return (modules_list->hasFocus()&&(modules_list->currentIndex().column()==0));
}
