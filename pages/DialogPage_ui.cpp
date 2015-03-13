#include "../main_page/configdialog.h"
#include "DialogPage_ui.h"
#include "../xmlreader/myxmlreader.h"
#include "../logs/logs_model.h"

#include "../additional_thread/itc_object.h"
#include "../delegates/table_for_delegate.h"

DialogPage_ui::~DialogPage_ui()
{
	for(int i = 0, end = modules.count(); i < end; ++i)
		delete modules[i];

	delete modules_list_model;
    delete modules_tree_model;
	delete param_model;
    delete chosen_model;
	delete multidelegate;
}

void DialogPage_ui::setUpDialog(const ClientOptions* options)
{
	Trace T("DialogPage::setUpDialog");
	op = options;
	//Настройка шрифтов
    host_widget->setFont(instruments::mainFont());
	/////////////////////////////
    
	//Главная "схема страницы"
	QVBoxLayout *pageLayout = new QVBoxLayout(host_widget);

	modules_tree_model = new QStandardItemModel;
	modules_tree_selection_model = new QItemSelectionModel(modules_tree_model);
	modules_tree = new QTreeView(host_widget);
	modules_tree->setModel(modules_tree_model);
	modules_tree->setSelectionModel(modules_tree_selection_model);
	modules_tree->setHeaderHidden(true);
	modules_tree->setFont(instruments::mainFont());
	modules_tree->setToolTip("Список групп директив.");
	
	modules_list_model = new QStandardItemModel;
	modules_list = new QListView();
	modules_list->setModel(modules_list_model);
	modules_list->setMovement(QListView::Static);
	//modules_list->setWordWrap(true);
    modules_list->setFont(instruments::mainFont());
	modules_list->setToolTip("Список вложенных групп директив и директив текущей группы.");

	searchEdit = new SearchBox();
	auto tmp_list = XMLReader::Instance().getCommands();

	searchEdit->setToolTip("Панель поиска директив.");

	QWidget* cwidget = new QWidget();
	QHBoxLayout* c_layout = new QHBoxLayout(cwidget);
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
 	param_table->setFont(instruments::mainFont());
	param_table->setMinimumHeight(150);
	param_table->setToolTip("Таблица задания параметров выбранной из спиcка директивы.");
	set_param_header();

	
	chosen_model = new QStandardItemModel;
    chosen_table = new RowDDTableView(host_widget);
	chosen_table->setFont(instruments::mainFont());
    chosen_table->setObjectName(QString::fromUtf8("chosen_table"));
    chosen_table->setModel(chosen_model);
	chosen_table->setMinimumHeight(150);
	chosen_table->setToolTip("Список директив ожидающих выполнения.\nВремя до выполнения задается в левом столбце в соответствующем формате.");
	set_chosen_header();
	chosen_table->makeHeaderCheckable();

	QVBoxLayout* v_layout = new QVBoxLayout;
	QVBoxLayout* v_layout2 = new QVBoxLayout;
	QHBoxLayout* h_layout = new QHBoxLayout;

	//Имя текущей команды
	QLabel* ch_header = new QLabel("Очередь на выполнение");
	name_lab = new QLabel("Текущая команда: ");
	
	v_layout->addWidget(name_lab);
	v_layout->addWidget(param_table);

	v_layout2->addWidget(ch_header, 0, Qt::AlignHCenter);
	v_layout2->addWidget(chosen_table);
	horizontalLayout_2->addLayout(v_layout);
	horizontalLayout_2->addLayout(v_layout2);

	QHBoxLayout* horizontalLayout_4 = new QHBoxLayout();

	log_w = new LogWindow(options);

	horizontalLayout_4->addWidget(log_w);
	horizontalLayout_4->addItem(new QSpacerItem(0, 0, QSizePolicy::Minimum, QSizePolicy::Expanding));

	pageLayout->addWidget(main);
	pageLayout->addLayout(h_layout);
	pageLayout->addLayout(horizontalLayout_2);
	pageLayout->addLayout(horizontalLayout_4);
	current_command = NULL;
	
	multidelegate = new MultiDelegate(host_widget->parentWidget()->parentWidget());
	chosen_table->setItemDelegateForColumn(1, new TimeEditDelegate(host_widget));
	load_logs_dialog();
	searchEdit->setListData(show_commands_list);

	QObject::connect(searchEdit,   SIGNAL(finishSearch(QString)), host_widget, SLOT(finishSearh(QString)));
	QObject::connect(chosen_table, SIGNAL(shiftRows(int,int)),    host_widget, SLOT(shiftCommands(int,int)));
	QObject::connect(modules_tree->selectionModel(),SIGNAL(currentChanged(QModelIndex,QModelIndex)),host_widget,SLOT(tree_item_clicked(QModelIndex)));
	QObject::connect(modules_list->selectionModel(),SIGNAL(currentChanged(QModelIndex,QModelIndex)),host_widget,SLOT(modules_list_item_clicked(QModelIndex)));
	QObject::connect(modules_list,SIGNAL(doubleClicked(QModelIndex)),host_widget,SLOT(modules_list_item_doubleclicked(QModelIndex)));
	QObject::connect(chosen_table,SIGNAL(doubleClicked(QModelIndex)),host_widget,SLOT(table_item_doubleclicked(QModelIndex)));
	QObject::connect(multidelegate,SIGNAL(changeData(QAbstractItemModel*,QModelIndex)),host_widget,SLOT(commandDataChange(QAbstractItemModel*,QModelIndex)));
	QObject::connect(multidelegate,SIGNAL(needShowTable(com_param*,QVariant,QString)),host_widget,SLOT(showTable(com_param*,QVariant,QString)));
//	QObject::connect(param_table, SIGNAL(clicked(QModelIndex)), host_widget, SLOT(ChangeKeypad(QModelIndex)));
	QObject::connect(param_table->selectionModel(), SIGNAL(currentChanged(QModelIndex const&,QModelIndex const&)), host_widget, SLOT(ChangeKeypad(QModelIndex)));
}

void DialogPage_ui::set_param_header()
{
	try
	{
		Trace T("DialogPage_ui::set_param_header");
		param_model->setHorizontalHeaderLabels(QStringList() << "Параметр" << "Тип" << "Значение" << "Описание");
		param_table->horizontalHeader()->setStretchLastSection(true);
		param_table->horizontalHeader()->setResizeMode(QHeaderView::ResizeToContents);
	}
	CATCH_EXCEPTION("DialogPage_ui::set_param_header()");
}

void DialogPage_ui::set_chosen_header()
{
	try
	{
		Trace T("DialogPage_ui::set_chosen_header");
		chosen_model->setHorizontalHeaderLabels(QStringList() << "" << "Задержка" << "Статус" << "Оператор");
		chosen_table->setColumnWidth(0, 30);
		chosen_table->setColumnWidth(1, 120);
		chosen_table->setColumnWidth(2, 100);
	}
	CATCH_EXCEPTION("DialogPage_ui::set_chosen_header()");
}

//Составление дерева команд из XML файла
void DialogPage_ui::load_logs_dialog()
{
	try
	{
		Trace T("DialogPage_ui::load_logs_dialog");
		modules = XMLReader::Instance().getModules();

		show_commands_list.clear();
		foreach(Module* module, modules)
			build_tree(module, modules_tree_model->invisibleRootItem());
	}
	CATCH_EXCEPTION("DialogPage_ui::load_logs_dialog()");
}


//обновление дерева
void DialogPage_ui::build_tree(Module* module, QStandardItem* _parent)
{
	try
	{
		bool need_add_module = false;
		for(auto itr(module->commands.begin()), end(module->commands.end()); itr != end; ++itr)
		{
			if(ITCObject::Instance().servesContainsDirective((*itr)->header))
			{
				show_commands_list.push_back((*itr)->name);
				need_add_module = true;
			}
		}
		if(need_add_module)
		{
			Trace T(QString("DialogPage_ui::build_tree module_name %1 parent_item %2").arg(module->name).arg(_parent->text()).toStdString());
			QStandardItem* tmp_item = new QStandardItem(module->name);
			tmp_item->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
			_parent->appendRow(tmp_item);
			tmp_item->setIcon(QIcon(":/images/archive.PNG"));

			for(auto itr(module->children.begin()), end(module->children.end()); itr != end; ++itr)
				build_tree(*itr, tmp_item);
		}	
	}
	CATCH_EXCEPTION("DialogPage_ui::build_tree()");
}

void DialogPage_ui::makeModulesListItem(QString text,QString icon_path)
{
	try
	{
		Trace T("DialogPage::makeModulesListItem");
		QStandardItem* tmp_item = new QStandardItem(text);
		tmp_item->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);

		if(!icon_path.isEmpty())
			tmp_item->setIcon(QIcon(icon_path));

		tmp_item->setToolTip(tmp_item->text());
		modules_list_model->appendRow(tmp_item);
	}
	CATCH_EXCEPTION("DialogPage_ui::makeModulesListItem()");
}

//обновление списка
void DialogPage_ui::renew_list(Module* module)
{
	try
	{
		Trace T(QString("DialogPage_ui::renew_list module_name %1").arg(module->name).toStdString());
		current_list_module = module;
		modules_list_model->clear();
		param_model->clear();
		current_command = NULL;
		name_lab->setText("Текущая команда: ");
		set_param_header();
		

		foreach(Module* cur_mod, module->children)
			makeModulesListItem(cur_mod->name, ":/images/archive.PNG");

		foreach(Command* cur_com, module->commands)
		{
			show_commands_list.contains(cur_com->name);
			makeModulesListItem(cur_com->name, ":/images/file.PNG");
		}
	}
	CATCH_EXCEPTION("DialogPage_ui::renew_list()");
}

void DialogPage_ui::modules_list_item_clicked(const QModelIndex &index)
{
	try
	{
		Trace T(QString("DialogPage_ui::modules_list_item_clicked row %1").arg(index.row()).toStdString());
		int tmp_ind = index.row()-current_list_module->children.size();
		if (current_list_module->commands.size() && (tmp_ind >= 0))
		{
			current_command = current_list_module->commands[tmp_ind];
			QVariantList values;
			QStringList show_values;
			foreach(com_param* cur_par, current_command->params)
			{
				if(cur_par->param_type == "массив")
				{
					QString def_val = cur_par->default_value;
					if(!def_val.isEmpty())
					{
						QStringList str_values = def_val.split(",");
						values << QVariant(str_values);
	
						QString str_value = "";
						foreach(QString str, str_values)
							str_value += QString("%1,").arg(instruments::displayString(cur_par->default_value));
						str_value.chop(1);
						show_values << (str_values.count() ? QString("[%1]").arg(str_value)  : "");
					}
					else
						show_values << "[]";
				}
				else
				{
					values << cur_par->default_value;
					show_values << cur_par->default_value;
				}
			}
			fillParamTable(values,show_values);
		}
		else
		{
			param_model->clear();
			set_param_header();
			current_command = NULL;
			name_lab->setText("Текущая команда: ");
		}
	}
	CATCH_EXCEPTION("DialogPage_ui::modules_list_item_clicked()");
}

void DialogPage_ui::fillParamTable(const QVariantList& values, const QStringList& show_values)
{
	try
	{
		Trace T(QString("DialogPage_ui::fillParamTable values %1 show_values %2").arg(instruments::variantListToString(values)).arg(show_values.join(", ")).toStdString() );
		param_model->clear();
		set_param_header();
		name_lab->setText("Текущая команда: " + current_command->name);
		multidelegate->setParam(&current_command->params);
		for (int i = 0, end = current_command->params.count(); i < end; ++i)
		{
			QString param_type = current_command->params[i]->param_type;
			QStandardItem *tmpParamType = new QStandardItem(param_type);
			tmpParamType->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);

			QStandardItem *tmpParamName = new QStandardItem(current_command->params[i]->name);
			tmpParamName->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);


			QStandardItem *tmpDescrValue = new QStandardItem(current_command->params[i]->description);
			tmpDescrValue->setToolTip(current_command->params[i]->description);
			tmpDescrValue->setFlags(Qt::ItemIsSelectable | Qt::ItemIsEnabled);

			QString str_val = show_values[i];
			//str_val = (str_val.isEmpty()  && param_type == "строка") ? "\"\"" : str_val;
			if((param_type == "строка") && !QRegExp("^\".*\"$").exactMatch(str_val))
				str_val = QString("\"%1\"").arg(str_val);

			param_model->setItem(i, 0, tmpParamName);
			param_model->setItem(i, 1, tmpParamType);
			param_model->setItem(i, 2, new QStandardItem(str_val));
			param_model->setItem(i, 3, tmpDescrValue);

			int dep = current_command->params.at(i)->dependence;
			if(dep >= 0) 
			{
				QObject::connect(multidelegate, SIGNAL(changeData(QAbstractItemModel*, QModelIndex)), multidelegate, SLOT(setRowMask(QAbstractItemModel*, QModelIndex)));
				multidelegate->setRowsDependent(dep, i);
			}
		}
		param_table->setItemDelegateForColumn(2, multidelegate);
		multidelegate->setDefaultData(param_model, values);
	}
	CATCH_EXCEPTION("DialogPage_ui::fillParamTable()");
}

void DialogPage_ui::modules_list_item_doubleclicked(const QModelIndex &index)
{
	try
	{
		Trace T(QString("DialogPage_ui::modules_list_item_doubleclicked row %1").arg(index.row()).toStdString());
		if (current_list_module->children.size() && (index.row() <= (current_list_module->children.size()-1)))
		{
			renew_list(current_list_module->children[index.row()]);
			modules_tree->setExpanded(current_tree_index, true);
			modules_tree->setCurrentIndex(current_tree_index.child(index.row(), 0));
		}
		else
		{
			current_command = NULL;
			modules_list_item_clicked(index);
		}
	}
	CATCH_EXCEPTION("DialogPage_ui::modules_list_item_doubleclicked()");
}

void DialogPage_ui::tree_item_clicked(const QModelIndex &index)
{
	try
	{
		Trace T("DialogPage_ui::tree_item_clicked");
		current_tree_index = index;
		renew_list(find_module(index));
	}
	CATCH_EXCEPTION("DialogPage_ui::tree_item_clicked()");
}

Module* DialogPage_ui::find_module(const QModelIndex &index)
{
	try
	{
		Trace T(QString("DialogPage_ui::find_module(row %1)").arg(index.row()).toStdString());
		if(index.parent() == QModelIndex()) 
		{
			auto itr = std::find_if(modules.begin(), modules.end(), [index](Module* mod){return (mod->name == index.data(Qt::DisplayRole).toString());});
			return (itr != modules.end()) ? *itr : 0;
		}
		else
			return find_module(index.parent())->children[index.row()];
	}
	CATCH_EXCEPTION("DialogPage_ui::find_module()");
	return 0;
}

Command* DialogPage_ui::getCommand()
{
	Trace T("DialogPage_ui::getCommand");
	return current_command;
}

QVariantList DialogPage_ui::getCommandValues()
{
	try
	{
		Trace T("DialogPage_ui::getCommandValues");
		param_table->update();
		return (current_command == NULL) ? QVariantList() : multidelegate->returnData();
	}
	CATCH_EXCEPTION("DialogPage_ui::getCommandValues()");
	return QVariantList();
}

QStringList DialogPage_ui::getCommandShowValues()
{
	try
	{
		Trace T("DialogPage_ui::getCommandShowValues");
		QStringList show_values;
		param_table->update();
		if(current_command != NULL)
		{
			for(int i = 0, end = param_model->rowCount(); i < end; ++i)
			{
				QString val = param_model->item(i, 2)->text();
				QString type = param_model->item(i, 1)->text();
				
				if(val.isEmpty())
				{
					if(type.contains("запись") || type.contains("строка"))
						show_values.push_back("\"\"");
					else
					{
						if(type.contains("целое"))
							show_values.push_back("0");

						if(type.contains("вещественное"))
							show_values.push_back("0.0");

						if(type.contains("массив"))
							show_values.push_back("[]");
					}
				}
				else
				{
					if(type.contains("строка")/* && val != "\"\""*/)
						show_values.push_back(val);//QString("\"%1\"").arg(val));
					else
						show_values.push_back(val);
				}
			}
		}
		return show_values;
	}
	CATCH_EXCEPTION("DialogPage_ui::getCommandShowValues()");
	return QStringList();
}

void DialogPage_ui::addCommandToQueue(QString name, Qt::CheckState checked)
{
	try
	{
		Trace T(QString("DialogPage_ui::addCommandToQueue(name %1, checked %2)").arg(name).arg(checked).toStdString());
		set_chosen_header();

		QList<QStandardItem*> chosen_list;

		QStandardItem *check_item = new QStandardItem();
		check_item->setCheckable(true);
		check_item->setCheckState(checked);
		check_item->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled|Qt::ItemIsUserCheckable);
		chosen_list.push_back(check_item);

		chosen_list.push_back(new QStandardItem(QTime(0,0,0,0).toString("hh:mm:ss:zzz")));

		QStandardItem *tmpStatus = new QStandardItem("В очереди");
		tmpStatus->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
		chosen_list.push_back(tmpStatus);

		QStandardItem *tmpCommand = new QStandardItem(name);
		tmpCommand->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
		chosen_list.push_back(tmpCommand);

		chosen_model->invisibleRootItem()->appendRow(chosen_list);
		chosen_table->updateCheckBox();
	}
	CATCH_EXCEPTION("DialogPage_ui::addCommandToQueue()");
}

void DialogPage_ui::deleteCommandFromChosenModel(int row)
{
	try
	{
		Trace T(QString("DialogPage_ui::deleteCommandFromChosenModel row %1").arg(row).toStdString());
		chosen_model->removeRow(row);
		if(!chosen_model->rowCount())
			name_lab->setText(QString("Текущая команда: %1").arg((current_command != NULL) ? current_command->name : ""));
	}
	CATCH_EXCEPTION("DialogPage_ui::deleteCommandFromChosenModel()");
}

void DialogPage_ui::clearChosenModel()
{
	try
	{
		Trace T("DialogPage_ui::clearChosenModel");
		chosen_model->clear();
		name_lab->setText(QString("Текущая команда: %1").arg((current_command != NULL) ? current_command->name : ""));
		set_chosen_header();
	}
	CATCH_EXCEPTION("DialogPage_ui::clearChosenModel()");
}

QList<int> DialogPage_ui::getIndexFocusCommandFromChosenModel()
{
	try
	{
		Trace T("DialogPage_ui::getIndexFocusCommandFromChosenModel");
		QList<int> list;
		foreach(QModelIndex index, chosen_table->selectionModel()->selectedIndexes())
			if(!list.contains(index.row()))
				list << index.row();
		qStableSort(list.begin(), list.end(), qGreater<int>());
		return list;
	}
	CATCH_EXCEPTION("DialogPage_ui::getIndexFocusCommandFromChosenModel()");
	return QList<int>();
}

QTime DialogPage_ui::getTimeDelay(int row)
{
	try
	{
		Trace T(QString("DialogPage_ui::getTimeDelay row %1").arg(row).toStdString());
		return chosen_model->data(chosen_model->index(row, 1), Qt::DisplayRole).toTime();
	}
	CATCH_EXCEPTION("DialogPage_ui::getIndexFocusCommandFromChosenModel()");
	return QTime(0, 0, 0, 0);
}

void DialogPage_ui::commandIsMissed(int row)
{
	try
	{
		Trace T(QString("DialogPage_ui::commandIsMissed row %1").arg(row).toStdString());
		if(row < chosen_model->rowCount())
			chosen_model->setData(chosen_model->index(row, 2), "Пропущено");
	}
	CATCH_EXCEPTION("DialogPage_ui::commandIsMissed()");
}

void DialogPage_ui::changeCommandstatus(int row, QString status, int time_delay)
{
	try
	{
		Trace T(QString("DialogPage_ui::changeCommandstatus row %1 status %2 time_delay %3").arg(row).arg(status).arg(time_delay).toStdString());
		if(row >= chosen_model->rowCount())
			return;

		chosen_model->setData(chosen_model->index(row, 1), QTime(0, 0, 0, 0).addMSecs(time_delay).toString("hh:mm:ss:zzz"));
		chosen_model->setData(chosen_model->index(row, 2), status);
	}
	CATCH_EXCEPTION("DialogPage_ui::changeCommandstatus()");
}

void DialogPage_ui::enableChosenModel()
{
	try
	{
		Trace T("DialogPage_ui::enableChosenModel");
		for(int i = 0, end_i = chosen_model->rowCount(); i < end_i; ++i)
			for(int j = 0, end_j = chosen_model->columnCount(); j < end_j; ++j)
				chosen_model->item(i, j)->setEnabled(true);
	}
	CATCH_EXCEPTION("DialogPage_ui::enableChosenModel()");
}

void DialogPage_ui::updateTime(int row)
{
	try
	{
		Trace T(QString("DialogPage_ui::updateTime row %1").arg(row).toStdString());
		QTime time = chosen_model->data(chosen_model->index(row, 1), Qt::DisplayRole).toTime();
		if(QTime(0, 0, 0, 0).secsTo(time) > 0)
			time = time.addSecs(-1);
		chosen_model->setData(chosen_model->index(row, 1), time.toString("hh:mm:ss:zzz"));
	}
	CATCH_EXCEPTION("DialogPage_ui::updateTime()");
}

void DialogPage_ui::disableCommandTimeDelay(int row)
{	
	try
	{
		Trace T(QString("DialogPage_ui::disableCommandTimeDelay row %1").arg(row).toStdString());
		if((row >= 0) && row < chosen_model->rowCount())
			for(int i = 0, end = chosen_model->columnCount(); i < end; ++i)
				chosen_model->item(row, i)->setEnabled(false);
	}
	CATCH_EXCEPTION("DialogPage_ui::disableCommandTimeDelay()");
}

void DialogPage_ui::highlightChosenEditingCommand(int row, bool editing)
{
	try
	{
		Trace T(QString("DialogPage_ui::highlightChosenEditingCommand row %1 editing %2").arg(row).arg(editing).toStdString());
		QBrush brush = chosen_table->palette().base();
		
		for(int i = 0, end = chosen_model->rowCount(); i < end; ++i)
			for(int j = 0, end = chosen_model->columnCount(); j < end; ++j)
				chosen_model->item(i, j)->setBackground(brush);

		if(editing)
		{
			QColor bg_color(248,34,18);
			chosen_table->setDropBackgroundColor(bg_color);
			name_lab->setText(current_command->name + "<span style=\"background-color:#f83418\">(Из очереди)</span>");
			brush.setColor(bg_color);
			for(int j = 0, end = chosen_model->columnCount(); j < end; ++j)
				chosen_model->item(row, j)->setBackground(brush);
		}
		else
		{
			chosen_table->setDropBackgroundColor(QColor(Qt::white));
			name_lab->clear();
			param_model->clear();
			current_command = NULL;
		}
	}
	CATCH_EXCEPTION("DialogPage_ui::highlightChosenEditingCommand()");
}

void DialogPage_ui::chosen_table_item_doubleclicked(CCommand* pc)
{
	try
	{
		Trace T(QString("DialogPage_ui::chosen_table_item_doubleclicked CCommand %1").arg(pc->com->name).toStdString());
		current_command = pc->com;
		fillParamTable(pc->values, pc->show_values);
	}
	CATCH_EXCEPTION("DialogPage_ui::chosen_table_item_doubleclicked()");
}

Command* DialogPage_ui::find_command(QString command_name, const QList<Module*>& modules)
{
	try
	{
		Trace T(QString("DialogPage_ui::find_command command_name %1").arg(command_name).toStdString());
		for(int i = 0, mod_end = modules.count(); i< mod_end; ++i)
		{
			for(int j = 0, com_end = modules[i]->commands.count(); j < com_end; ++j)
				if(modules.at(i)->commands.at(j)->name == command_name)
					return modules[i]->commands[j];

			if(!modules[i]->children.isEmpty())
			{
				Command* tmp_com = find_command(command_name, modules.at(i)->children);
				if(tmp_com != NULL)
					return tmp_com;
			}
		}
	}
	CATCH_EXCEPTION("DialogPage_ui::find_command()");
	return NULL;
}

void DialogPage_ui::searchListItemClicked(const QString &com_name)
{
	try
	{
		Trace T(QString("DialogPage_ui::searchListItemClicked command_name %1").arg(com_name).toStdString());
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
			QString str = listIndex.data().toString();
	
			setFocusToParamTable();
		}
	}
	CATCH_EXCEPTION("DialogPage_ui::searchListItemClicked()");
}

QString DialogPage_ui::findModuleByCommandName(const QString& com_name, const QList<Module*>& modules)
{
	try
	{
		Trace T(QString("DialogPage_ui::findModuleByCommandName command_name %1").arg(com_name).toStdString());
		for(int i = 0, mod_end = modules.count(); i< mod_end; ++i)
		{
			for(int j = 0, com_end = modules[i]->commands.count(); j < com_end; ++j)
				if(modules[i]->commands[j]->name == com_name)
					return modules[i]->name;

			QString tmp_module_name = findModuleByCommandName(com_name, modules[i]->children);
			if(!tmp_module_name.isEmpty())
				return tmp_module_name;
		}
	}
	CATCH_EXCEPTION("DialogPage_ui::findModuleByCommandName()");
	return "";
}

void DialogPage_ui::showTable(com_param* param,QVariant value,QString control_val)
{
	Trace T(QString("DialogPage_ui::showTable parem_name %1 value %2 control_val %3").arg(param->name).arg(instruments::QVariantToString(value, false)).arg(control_val).toStdString());
	TableForDelegate::makeNewTable(param, value, control_val, param_table, multidelegate); 
}

void DialogPage_ui::setCommandEnable(int row)
{
	try
	{
		Trace T(QString("DialogPage_ui::setCommandEnable row %1").arg(row).toStdString());
		if(chosen_model->item(row, 2)->text() == "В очереди")
			for(int i = 0, end = chosen_model->columnCount(); i < end; ++i)
				chosen_model->item(row, i)->setEnabled(true);
	}
	CATCH_EXCEPTION("DialogPage_ui::setCommandEnable()");
}

void DialogPage_ui::resetCommandStatus(int row,int time)
{
	try
	{
		Trace T(QString("DialogPage_ui::setCommandEnable row %1 time %2").arg(row).arg(time).toStdString());
		chosen_model->setData(chosen_model->index(row, 1),QTime(0, 0, 0, 0).addMSecs(time).toString("hh:mm:ss:zzz"));
		chosen_model->item(row, 2)->setText("В очереди");
	}
	CATCH_EXCEPTION("DialogPage_ui::resetCommandStatus()");
}

bool DialogPage_ui::isFirstColumnElementFocused()
{
	try
	{
		Trace T("DialogPage_ui::isFirstColumnElementFocused");
		return (modules_list->hasFocus() && (modules_list->currentIndex().column() == 0));
	}
	CATCH_EXCEPTION("DialogPage_ui::isFirstColumnElementFocused()");
	return false;
}

QList<int> DialogPage_ui::getCheckedRows()
{
	try
	{
		Trace T("DialogPage_ui::getCheckedRows");
		QList<int> ret_list;
		QStandardItem* root_item = chosen_model->invisibleRootItem();

		for(int i = 0, end = root_item->rowCount(); i < end; ++i)
			if(root_item->child(i, 0)->checkState() == Qt::Checked)
				ret_list.push_back(i);

		return ret_list;
	}
	CATCH_EXCEPTION("DialogPage_ui::getCheckedRows()");
	return QList<int>();
}

void DialogPage_ui::setConnectsToLogWindow(Log_Widget* l_widget)
{
	Trace T("DialogPage_ui::setConnectsToLogWindow");
	log_w->makeInteraction(l_widget);
}

void DialogPage_ui::showLogs(bool show)
{
	Trace T(QString("DialogPage_ui::showLogs show " + show ? "true" : "false").toStdString());
	log_w->updateTab(show);
}

void DialogPage_ui::setFocusToParamTable()
{
	
	param_table->setFocus();
	QModelIndex SelectIndex = param_table->model()->index(0, 1);
	if (param_model->data(SelectIndex).toString() == "строка")
		ActivateKeyboardLayout((HKL)MAKELANGID(LANG_RUSSIAN, SUBLANG_DEFAULT), KLF_SETFORPROCESS);
	else
		ActivateKeyboardLayout((HKL)MAKELANGID(LANG_ENGLISH, SUBLANG_DEFAULT), KLF_SETFORPROCESS);
	SelectIndex = param_table->model()->index(0, 2);
	param_table->setCurrentIndex(SelectIndex);
}

QWidget* DialogPage_ui::getSearchWindow()
{
	return static_cast<QWidget*>(searchEdit);
}
