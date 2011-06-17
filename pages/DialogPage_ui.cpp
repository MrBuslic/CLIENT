#include "../main_page/configdialog.h"
#include "DialogPage_ui.h"
#include "../xmlreader/myxmlreader.h"
#include "../logs/logs_model.h"

DialogPage_ui::DialogPage_ui(QWidget* host) : host_widget(host)
{
}

DialogPage_ui::~DialogPage_ui(void)
{
}
void DialogPage_ui::setUpDialog()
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
    
	//Главная "схема страницы"
	pageLayout = new QVBoxLayout(host_widget);
	
	//Дерево модулей (формирование первой строки "схемы страницы")
	horizontalLayout = new QHBoxLayout();
    
	modules_tree_model = new QStandardItemModel;
	modules_tree_selection_model = new QItemSelectionModel(modules_tree_model);
	modules_tree = new QTreeView(host_widget);
	modules_tree->setModel(modules_tree_model);
	modules_tree->setSelectionModel(modules_tree_selection_model);
	modules_tree->setHeaderHidden(true);
	modules_tree->setFont(font);
    modules_tree->setMinimumSize(QSize(250, 250));
	modules_tree->setMaximumWidth(300);

	//Путь + лист модулей
	verticalLayout = new QVBoxLayout();
	
	path_lab = new QLabel(host_widget);
    path_lab->setFont(font2);
	

	modules_list_model = new QStandardItemModel;
	modules_list = new QListView(host_widget);
	modules_list->setModel(modules_list_model);
	modules_list->setViewMode(QListView::IconMode);
	modules_list->setIconSize(QSize(40, 40));
	modules_list->setMovement(QListView::Static);
	modules_list->setGridSize(QSize(120, 120));
	modules_list->setWordWrap(true);
    modules_list->setMinimumSize(QSize(0, 218));
    modules_list->setMaximumSize(QSize(16777215, 218));
    modules_list->setFont(font);

	verticalLayout->addWidget(path_lab);
	verticalLayout->addWidget(modules_list);
	
	horizontalLayout->addWidget(modules_tree);
	horizontalLayout->addLayout(verticalLayout);

	
	//Таблица параметров (2-ая строка страницы)
	horizontalLayout_2 = new QHBoxLayout();

	multiDelegate = new MultiDelegate();	//Редактор данных таблицы
	
	param_model = new QStandardItemModel;
    param_table = new QTableView(host_widget);
    param_table->setModel(param_model);
    param_table->setMinimumSize(QSize(500, 180));
    param_table->setMaximumSize(QSize(16777215, 180));
	param_table->setItemDelegateForColumn(2, multiDelegate);
	param_table->setFont(font);

	set_param_header();
	horizontalLayout_2->addWidget(param_table);
	
	//Таблица очереди команд (3-ая строка страницы)
	horizontalLayout_3 = new QHBoxLayout();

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
	horizontalLayout_4 = new QHBoxLayout();

	dock = new QDockWidget("Customers");
	dock->setAllowedAreas(Qt::AllDockWidgetAreas);
	dock->setFeatures(QDockWidget::DockWidgetClosable | QDockWidget::DockWidgetFloatable |QDockWidget::DockWidgetMovable);
	log_view = new QListView;
	log_view->setModel(&LOGSMODEL::Instance());
	log_view->setFlow(QListView::TopToBottom);
	dock->setWidget(log_view);

	horizontalLayout_4->addWidget(dock);
	horizontalLayout_4->addItem(new QSpacerItem(0, 0, QSizePolicy::Minimum, QSizePolicy::Expanding));

	pageLayout->addLayout(horizontalLayout);
	pageLayout->addLayout(horizontalLayout_2);
	pageLayout->addLayout(horizontalLayout_3);
	pageLayout->addLayout(horizontalLayout_4);

	load_logs_dialog();
	
}
void DialogPage_ui::set_param_header()
{
	QStringList headers;
	headers.push_back(QObject::tr("Параметр"));
	headers.push_back(QObject::tr("Тип"));
	headers.push_back(QObject::tr("Значение"));
	headers.push_back(QObject::tr("Описание"));
	param_model->setHorizontalHeaderLabels(headers);
    param_table->horizontalHeader()->setStretchLastSection(true);
	param_table->setColumnWidth(0, 100);
	param_table->setColumnWidth(1, 100);
	param_table->setColumnWidth(2, 100);

}

void DialogPage_ui::set_chosen_header()
{
	QStringList headers;
	headers.push_back(QObject::tr("Задержка"));
	headers.push_back(QObject::tr("Статус"));
	headers.push_back(QObject::tr("Оператор"));
	chosen_model->setHorizontalHeaderLabels(headers);
    chosen_table->horizontalHeader()->setStretchLastSection(true);
	chosen_table->setColumnWidth(0, 120);
	chosen_table->setColumnWidth(1, 100);
}

//Составление дерева команд из XML файла
void DialogPage_ui::load_logs_dialog()
{
   /*QFileDialog::getOpenFileName(this, tr("Open Bookmark File"),QDir::currentPath(),tr("XML Files (*.xml)"));*/
	QString fileName ="E:/testQTXMLReader.xml";
	MyXMLReader reader;
	if(QString("SUCCESS!")!=reader.openFile(fileName))
		QMessageBox::critical(0,"Ошибка загрузки списка диалогового режима!",reader.openFile(fileName),QMessageBox::Ok);
	modules = reader.getModules();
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
			current_command_ind = tmp_ind;
			current_command = current_list_module->commands[current_command_ind];
			param_model->clear();
			set_param_header();
			multiDelegate->clearParams();
			//name_lab->setText(current_command->name);// не могу вспомнить где это О_о
			for (int i = 0;i<current_command->params.count();i++)
			{
				multiDelegate->setParam(current_command->params[i]);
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
		}
	}else
	{
		param_model->clear();
		set_param_header();
		current_command = NULL;
		current_command_ind = -1;
		//name_lab->setText("");// не могу вспомнить где это О_о
	}
}

void DialogPage_ui::modules_list_item_doubleclicked(const QModelIndex &index)
{
	if (current_list_module->children.size()&&(index.row()<=(current_list_module->children.size()-1)))
	{
		renew_list(current_list_module->children[index.row()]);
		modules_tree->setExpanded(current_tree_index, true);
		modules_tree->setCurrentIndex(current_tree_index.child(index.row(),0));
		modules_tree_selection_model->select(current_tree_index.child(index.row(),0), QItemSelectionModel::Select);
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

QWidget* DialogPage_ui::getListPointer()
{
	return static_cast<QWidget*>(modules_list);
}

QWidget* DialogPage_ui::getTreePointer()
{
	return static_cast<QWidget*>(modules_tree);
}