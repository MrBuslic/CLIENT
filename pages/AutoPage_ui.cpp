#include "../main_page/configdialog.h"
#include "AutoPage_ui.h"
#include "../delegates/multi_delegate.h"
#include <QScriptEngine>
#include <QScriptEngineDebugger>

int ChooseDialog::start(QString text, QStringList vals, int wait_time, QVariantList checkbox_states)
{
		
	time_off = false;
	foreach(QHBoxLayout* row_lay, lay_rows_list)
		v_lay.removeItem(row_lay);

	v_lay.removeWidget(&wait_lab);

	text_lab.setText(text);
	lay_rows_list.clear();

	QHBoxLayout* first_row_lay = new QHBoxLayout;
	lay_rows_list.push_back(first_row_lay);
	v_lay.addLayout(first_row_lay);
	static QRegExp tmp_rx("^\".*\"$"), lab_rx("^(\\l|\\n\\l).*$"), n_rx("^\n.*$"), cb_rx("^(\\f|\\n\\f).*$");

	static QRegExp lt_rx("<(?![/]{0,1}font)");

	for(QStringList::const_iterator begin(vals.begin()), itr(begin), end(vals.end()); itr != end; ++itr)
	{
		
		QString val = *itr;
		val.replace(lt_rx, "&lt;");
		if(tmp_rx.exactMatch(val))
		{
			val.chop(1);
			val.remove(0, 1);
		}

		bool is_label = lab_rx.exactMatch(val);
		bool is_checkbox = cb_rx.exactMatch(val);

		if(is_label)
			val.remove('\l');

		else if(is_checkbox)
			val.remove('\f');

		if(n_rx.exactMatch(val))
		{
			val.remove(0, 1);
			QHBoxLayout* new_row_lay = new QHBoxLayout;
			new_row_lay->setSpacing(10);
			lay_rows_list.push_back(new_row_lay);
			v_lay.addLayout(new_row_lay);
					
		}
			
		if(is_label)
		{
			QLabel* lab = new QLabel(val);
			lay_rows_list.last()->addWidget(lab, 0, Qt::AlignHCenter);
		}
		else 
		{
			if(is_checkbox)
			{
				QCheckBox* cb = new QCheckBox;
				cb->setFont(instruments::mainFont());
				MyBtn::setBtnHtmlText(val, cb);

				if(!checkbox_states.isEmpty())
					cb->setCheckState(checkbox_states.takeFirst().toInt() ? Qt::Checked : Qt::Unchecked);

				lay_rows_list.last()->addWidget(cb, 0, Qt::AlignLeft);
			}
			else
			{
				MyBtn* btn = new MyBtn(val, itr - begin, this);
				connect(btn, SIGNAL(btn_clicked(int)), this, SLOT(btn_clicked(int)));
				lay_rows_list.last()->addWidget(btn);
			}
		}
	}
	if(wait_time > 0)
	{
		cur_wait_time = wait_time;
		timer.start(wait_time * 1000);

		connect(&timer, SIGNAL(timeout()), this, SLOT(timeout()));
		v_lay.addWidget(&wait_lab, 0, Qt::AlignHCenter);
		updateWaitTime();
	}

	QHBoxLayout* empty_row_lay = new QHBoxLayout;
	empty_row_lay->addItem(new QSpacerItem(40, 20));
	v_lay.addLayout(empty_row_lay);
	lay_rows_list.push_back(empty_row_lay);
	v_lay.setMargin(40);

	update();
	update_timer.start(1000);
	exec();
	update_timer.stop();
	timer.stop();
	disconnect(&timer, SIGNAL(timeout()), this, SLOT(timeout()));
	return (time_off) ?  -1 : ret_btn;
}

InDialog::InDialog(QWidget *parent): QDialog(parent)
{
	setWindowTitle("Ввод значения переменной");
	setWindowFlags(Qt::SubWindow);
	setFont(instruments::mainFont());

	QVBoxLayout* v_layout = new QVBoxLayout(this);

	confirm_btn = new QPushButton("Подтвердить", this);
	
	value_field = new QLineEdit(this);
	value_field->setFocus();
	discr_lab = new QLabel(this);
	
	v_layout->addWidget(discr_lab);
	v_layout->addWidget(value_field);
	v_layout->addWidget(confirm_btn);

	connect(value_field, SIGNAL(textChanged(QString)),  this, SLOT(returnTextColor()));
	connect(confirm_btn, SIGNAL(clicked()),				this, SLOT(checkValue()));
	confirm_btn->grabShortcut(QKeySequence("Ctrl + M"));
	show();
	hide();
}
void InDialog::finish() 
{
	try
	{
		//Trace T("InDialog::finish");
		ITCObject::Instance().writeRes(value_field->text());

		/*(ITCObject::Instance().getEvalParam(Evaluator::DEBUG).toBool()) ? */ITCObject::Instance().userReady()/* : SetEvent(ITCObject::Instance().inputDataEvent)*/;
		accept();
	}
	CATCH_EXCEPTION("InDialog::finish()");
}

void InDialog::keyPressEvent(QKeyEvent * ev)
{
	if((ev->key() == Qt::Key_Return) || (ev->key() == Qt::Key_Enter)) 
		checkValue();

	QWidget::keyPressEvent(ev);
}

void InDialog::start(QString text, QString _name, QString _reg_limit)
{
	try
	{
		//Trace T(QString("InDialog::start(%1, %2, %3)").arg(text).arg(_name).arg(_reg_limit).toStdString());
		value_field->clear();
		discr_lab->setText(text);
		name = _name;
		reg_limit = _reg_limit;
		exec();
	}
	CATCH_EXCEPTION("InDialog::start()");
}

void InDialog::returnTextColor()
{
	try
	{
		//Trace T("InDialog::returnTextColor");
		pal.setColor(QPalette::Active,QPalette::Text,Qt::black);
		value_field->setPalette(pal);
	}
	CATCH_EXCEPTION("InDialog::returnTextColor()");
}

void InDialog::checkValue()
{
	try
	{
		//Trace T("InDialog::checkValue");
		if((reg_limit == "0") || reg_limit.trimmed().isEmpty())
			finish();

		QScriptEngine eng;
		QString text = value_field->text();

		if(!text.contains(QRegExp("\\[|\\]")))
			text = instruments::displayString(text);
		if(text.isEmpty())
		{
			text = "\"\"";
			value_field->setText(text);
		}
		
		pal.setColor(QPalette::Active, QPalette::Text,Qt::red);

		eng.evaluate(QString("var %1 = %2;\n").arg(name).arg(text));
		eng.evaluate(reg_limit).toBool() ? finish() : value_field->setPalette(pal);
	}
	CATCH_EXCEPTION("InDialog::checkValue()");
}

AutoPage_ui::AutoPage_ui(QWidget* host) : host_widget(host),
										curEPparent(0)
{

}

AutoPage_ui::~AutoPage_ui()
{
	delete recent_list_model;
    delete process_tree_model;
    delete exec_process_tree_model;
    delete chosen_model;
	delete multipleChoceMsg;
	delete in_dial;
}

void AutoPage_ui::saveRecentList()
{
	try
	{
		//Trace T("AutoPage_ui::saveRecentList");
		QString table_name = LOGSMODEL::Instance().getDbTableName(ClientDB::OP_RECENT_FILES);
		LOGSMODEL::Instance().queryToDB(ClientDB::OPTIONS, QString("DELETE FROM %1").arg(table_name));
		for(int i = 0, end = recent_list_model->rowCount(); i < end; ++i)
		{
			QModelIndex ind = recent_list_model->index(i, 0);
			LOGSMODEL::Instance().queryToDB(ClientDB::OPTIONS, QString("INSERT INTO %1 VALUES (NULL, '%2')").arg(table_name).arg(ind.data().toString()));
		}
	}
	CATCH_EXCEPTION("AutoPage_ui::saveRecentList()");
}

void AutoPage_ui::setUpDialog(const ClientOptions* options)
{
	op = options;

	processpath = instruments::fullPath(op->get(ClientOptions::PROCESSES).toString()).replace('\\', "/");
    host_widget->setFont(instruments::mainFont());
	/////////////////////////////
 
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
	process_tree->setFont(instruments::mainFont());
	process_tree->setSelectionMode(QAbstractItemView::ExtendedSelection);
	process_tree->setToolTip("Список ИОК с результатами их выполнения.\nДля обновления нажмите специально предназначенную для этого кнопку.");

	recent_list_model = new QStandardItemModel;
	recent_list = new QListView();
	recent_list->setModel(recent_list_model);
    recent_list->setFont(instruments::mainFont());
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
    chosen_table = new RowDDTableView();
    chosen_table->setObjectName(QString::fromUtf8("chosen_table"));
    chosen_table->setModel(chosen_model);
    chosen_table->setMinimumSize(QSize(300, 180));
    chosen_table->setFont(instruments::mainFont());
	chosen_table->setSelectionMode(QAbstractItemView::ExtendedSelection);
	chosen_table->setToolTip("Очередь на выполнение. \nВремя до выполнения задается в левом столбце в соотвествующем формате.");
	set_chosen_header();
	chosen_table->makeHeaderCheckable();

	exec_process_tree_model = new QStandardItemModel();
	exec_process_tree = new QTreeView(host_widget);
	exec_process_tree->setModel(exec_process_tree_model);
	exec_process_tree->setHeaderHidden(true);
	exec_process_tree->setFont(instruments::mainFont());
	exec_process_tree->setMinimumSize(QSize(175, 180));
	exec_process_tree->setToolTip("Имя процесса [кол-во запусков]");
	exec_process_tree->setSelectionMode(QAbstractItemView::NoSelection);
	exec_process_tree->hide();

	clearEPTree();

	horizontalLayout_3->addWidget(chosen_table);
	horizontalLayout_3->addWidget(exec_process_tree);

	pageLayout->addLayout(horizontalLayout);
	pageLayout->addLayout(horizontalLayout_3);
	
	chosen_table->setItemDelegateForColumn(1,new TimeEditDelegate(host_widget));
	in_dial = new InDialog();

	multipleChoceMsg = new ChooseDialog();
	multipleChoceMsg->setFont(instruments::journalFont());
	multipleChoceMsg->setModal(false);

	QObject::connect(chosen_table,			SIGNAL(shiftRows(int,int)),				 host_widget, SLOT(shiftCommands(int,int)));
	QObject::connect(process_tree,			SIGNAL(clicked(QModelIndex)),			 host_widget, SLOT(tree_item_clicked(QModelIndex)));
	QObject::connect(process_tree,			SIGNAL(doubleClicked(QModelIndex)),		 host_widget, SLOT(tree_item_doubleclicked(QModelIndex)));
	QObject::connect(recent_list,			SIGNAL(clicked(QModelIndex)),			 host_widget, SLOT(recent_list_item_clicked(QModelIndex)));
	//QObject::connect(multipleChoceMsg,		SIGNAL(buttonClicked(QAbstractButton*)), host_widget, SLOT(finishChoiceDlg(QAbstractButton*)));
}
 
void AutoPage_ui::set_chosen_header()
{
	try
	{
		//Trace T("AutoPage_ui::set_chosen_header");
		chosen_model->setHorizontalHeaderLabels(QStringList() << "" << "Время" << "Статус" << "Процесс");
		chosen_table->setColumnWidth(0, 30);
		chosen_table->setColumnWidth(1, 120);
		chosen_table->setColumnWidth(2, 100);
	}
	CATCH_EXCEPTION("AutoPage_ui::set_chosen_header()");
}

Process* AutoPage_ui::findProcessByPath(QString processPath)
{
	try
	{
		//Trace T(QString("AutoPage_ui::findProcessByPath(%1)").arg(processPath).toStdString());
		for(int i = 0, end = processes.count(); i < end; i++)
			if(processes[i]->path == processPath)
				return processes[i].get();

		LOGSMODEL::Instance().addProtocol(QString("Ошибка: ИОК %1 не найден.").arg(processPath));
	}
	CATCH_EXCEPTION("AutoPage_ui::findProcessByPath()");
	return NULL;

}
void AutoPage_ui::makeProtocol(QStandardItem* parentItem, QString text)
{
	try
	{
		//Trace T(QString("AutoPage_ui::makeProtocol(%1, %2)").arg(parentItem ? parentItem->text() : "").arg(text).toStdString());
		QStandardItem* tmp_item = new QStandardItem(text);
		tmp_item->setData(LOG,Qt::UserRole);
		tmp_item->setIcon(QIcon(":/images/journal.gif"));
		tmp_item->setFlags(Qt::ItemIsEnabled);
		parentItem->appendRow(tmp_item);
	}
	CATCH_EXCEPTION("AutoPage_ui::makeProtocol()");
}
//Составление дерева команд
void AutoPage_ui::load_logs_auto()
{
	try
	{
		//Trace T("AutoPage_ui::load_logs_auto");
		QString cur_path = instruments::fullPath(op->get(ClientOptions::PROCESSES).toString()).replace('\\', "/");
		
		rli_list.clear();
		(processpath != cur_path) ?	recent_list_model->clear() : load_recent_list();
		processpath = cur_path;
		process_tree_model->clear();
		updateItem = new QStandardItem(QIcon(":images/refresh.PNG"), "Обновить список");
		updateItem->setData(-1, Qt::UserRole);
		updateItem->setFlags(Qt::ItemIsEnabled);
		process_tree_model->invisibleRootItem()->appendRow(updateItem);

		QMap<QString, QStringList> recent_files;
		QSqlQuery squery = LOGSMODEL::Instance().queryToDB(ClientDB::OPTIONS, QString("SELECT * FROM %1").arg(LOGSMODEL::Instance().getDbTableName(ClientDB::OP_RECENT_FILES)));
		QSqlRecord rec =  squery.record();
		while(squery.next())
		{
			QString text = squery.value(rec.indexOf("fpath")).toString();
			QString prot_item_text = text.left(text.lastIndexOf('/'));
			QString name = text.remove(0, text.lastIndexOf('/') + 1);

			QStringList tmp_list = recent_files.contains(name) ? recent_files.value(name) : QStringList();
			tmp_list.push_back(prot_item_text);
			recent_files.insert(name, tmp_list);
		}
		readDirWithFiles(processpath, process_tree_model->invisibleRootItem(), recent_files);
	}
	CATCH_EXCEPTION("AutoPage_ui::load_logs_auto()");
}

void AutoPage_ui::readDirWithFiles(QString path,QStandardItem* parent, const QMap<QString, QStringList>& recent_files)
{
	try
	{
		//Trace T(QString("AutoPage_ui::readDirWithFiles(%1, %2)").arg(path).arg(parent ? parent->text() : "").toStdString());
		QDir parentDir(path);
		QStringList dirslist = parentDir.entryList(QDir::NoDotAndDotDot | QDir::Dirs);
		foreach(QString dirName, dirslist)
		{
			QStandardItem* dir_item = new QStandardItem(QIcon(":/images/archive.PNG"), dirName);
			dir_item->setFlags(Qt::ItemIsEnabled);
			dir_item->setData(DIR, Qt::UserRole);
			parent->appendRow(dir_item);
			readDirWithFiles(path+"/"+dirName, dir_item, recent_files);
		}

		QStringList filters;
		filters.append("*.js");
		QStringList fileslist = parentDir.entryList(filters,QDir::NoDotAndDotDot|QDir::Files);
		foreach(QString fileName,fileslist)
		{
			std::shared_ptr<Process> process(new Process);
			process->path = path.replace("\\", "/") + "/" + fileName;
			fileName.chop(3);
			process->name = fileName;
			if(path!=processpath)
			{
				process->internalPath = path;
				process->internalPath.remove(processpath+"/");
			}
			QStandardItem* tmp_item = new QStandardItem(QIcon(":/images/jsfile.png"),fileName);
			tmp_item->setData(JSFILE, Qt::UserRole);
			QString in_path = QString("%1%2").arg(process->internalPath.isEmpty() ? "" : process->internalPath + "/").arg(process->name);

			tmp_item->setData(in_path, InPathRole);
			tmp_item->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
			tmp_item->setToolTip(tmp_item->text());
			parent->appendRow(tmp_item);	

			if(recent_files.contains(tmp_item->text()))
			{
				QStringList protocols = recent_files.value(tmp_item->text());
				foreach(QString prot, protocols)
					makeProtocol(tmp_item, prot.left(prot.indexOf('/')));
			}
			processes.push_back(process);
		}
	}
	CATCH_EXCEPTION("AutoPage_ui::readDirWithFiles()");
}

void AutoPage_ui::load_recent_list()
{
	try
	{
		//Trace T("AutoPage_ui::load_recent_list");
		recent_list_model->clear();

		QSqlQuery squery = LOGSMODEL::Instance().queryToDB(ClientDB::OPTIONS, QString("SELECT * FROM %1").arg(LOGSMODEL::Instance().getDbTableName(ClientDB::OP_RECENT_FILES)));
		QSqlRecord rec =  squery.record();
		while(squery.next())
		{
			QString str = squery.value(rec.indexOf("fpath")).toString();
			int i = str.indexOf("/");
			QString group = str.right(str.count() - i - 1);
			QString val = str.left(i);
			if(QFile::exists(QString("%1/%2_%3.log").arg(instruments::fullPath(op->get(ClientOptions::PROTOCOLS).toString())).arg(group).arg(val)))
			{
				QStandardItem* tmp_item = new QStandardItem(str);
				tmp_item->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
				tmp_item->setData(val, Qt::UserRole);
				tmp_item->setData(group, InPathRole);
				recent_list_model->appendRow(tmp_item);
			}
			
		}
		recent_list_model->sort(0, Qt::DescendingOrder);
	}
	CATCH_EXCEPTION("AutoPage_ui::load_recent_list()");
}

void AutoPage_ui::recent_list_item_clicked(const QModelIndex &index)
{
	try
	{
		//Trace T(QString("AutoPage_ui::recent_list_item_clicked(%1)").arg(index.row()).toStdString());
		QString internalPath = index.data(InPathRole).toString();
		QStandardItem* std_item = getItemByProcessInternalPath(QStringList() << internalPath.split("/") << index.data(Qt::UserRole).toString(), 
															process_tree_model->invisibleRootItem(), LOG);

		if(!std_item)
			return;

		QModelIndex tree_ind = std_item->index();

		process_tree->setCurrentIndex(tree_ind);
		process_tree->selectionModel()->select(tree_ind.parent(),QItemSelectionModel::Select);
		current_process = findProcessByPath(QString("%1/%2.js").arg(processpath).arg(internalPath));
	}
	CATCH_EXCEPTION("AutoPage_ui::recent_list_item_clicked()");
}

void AutoPage_ui::tree_item_clicked(const QModelIndex &index)
{	
	try
	{
		//Trace T(QString("AutoPage_ui::tree_item_clicked(%1)").arg(index.row()).toStdString());
		if(updateItem == process_tree_model->itemFromIndex(index))
			load_logs_auto();

		if(JSFILE == index.data(Qt::UserRole).toInt())
			current_process = findProcessByPath(QString("%1/%2.js").arg(processpath).arg(index.data(InPathRole).toString()));
		else if(LOG == index.data(Qt::UserRole).toInt())
			current_process = findProcessByPath(QString("%1/%2.js").arg(processpath).arg(index.parent().data(InPathRole).toString()));
	}
	CATCH_EXCEPTION("AutoPage_ui::tree_item_clicked()");
}

void AutoPage_ui::tree_item_doubleclicked(const QModelIndex &index)
{	
	try
	{
		//Trace T(QString("AutoPage_ui::tree_item_doubleclicked(%1)").arg(index.row()).toStdString());
		if(LOG == index.data(Qt::UserRole).toInt())
		{
			QStandardItem* parent_item = process_tree_model->itemFromIndex(index.parent());
	
			QStringList prot_list;
			for(int i = 0, end = parent_item->rowCount(); i < end; ++i)
				prot_list.push_back(parent_item->child(i)->text());
			
			QWidget widg;
			ProtocolDialog p_dlg(QString("%1_%2.log").arg(parent_item->text()).arg(index.data().toString()), prot_list, op);
			p_dlg.setMinimumSize(800, 800);
			widg.close();
			p_dlg.exec();
		}
	}
	CATCH_EXCEPTION("AutoPage_ui::tree_item_doubleclicked()");
}

QStringList AutoPage_ui::selectedProcessesInTree()
{
	try
	{
		//Trace T("AutoPage_ui::selectedProcessesInTree");
		QStringList processPathList;
		foreach(QModelIndex index, process_tree_selection_model->selectedIndexes())
			if(JSFILE == index.data(Qt::UserRole).toInt())
				processPathList.push_back(QString("%1/%2.js").arg(processpath).arg(index.data(InPathRole).toString()));
		return processPathList;
	}
	CATCH_EXCEPTION("AutoPage_ui::selectedProcessesInTree()");
	return QStringList();
}

QStringList AutoPage_ui::addProcessFromTree(bool force)
{
	try
	{
		//Trace T(QString("AutoPage_ui::tree_item_doubleclicked(%1)").arg(force).toStdString());
		QStringList processList;
		if(process_tree->isActiveWindow() || force)
		{
			foreach(QModelIndex index, process_tree_selection_model->selectedIndexes())
			{
				int type = index.data(Qt::UserRole).toInt();
				if(type == JSFILE)
				{
					QString internalPath = index.data(InPathRole).toString();

					Process* tmp_proc = findProcessByPath(QString("%1%2.js").arg(processpath).arg(internalPath.isEmpty() ? "" : "/" + internalPath));
					if(tmp_proc)
					{
						processList << tmp_proc->name << tmp_proc->path;
						addProcessToQueue(tmp_proc);
					}
				}
			}
		}
		return processList;
	}
	CATCH_EXCEPTION("AutoPage_ui::addProcessFromTree()");
	return QStringList();
}

bool AutoPage_ui::addProcessToQueue(Process* proc, QString filePath, int time)
{
	try
	{	
		//Trace T(QString("AutoPage_ui::addProcessToQueue(%1, %2, %3)").arg(proc ? proc->name : "").arg(filePath).arg(time).toStdString());
		Process* tmp_proc = (proc) ? proc : findProcessByPath(filePath);
		if(tmp_proc != NULL)
		{
			QList<QStandardItem*> chosen_list;

			QStandardItem *check_item = new QStandardItem();
			check_item->setCheckable(true);
			check_item->setCheckState(Qt::Checked);
			check_item->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled|Qt::ItemIsUserCheckable);
			chosen_list.push_back(check_item);

			chosen_list.push_back(new QStandardItem(QTime(0, 0, 0, 0).addSecs(time).toString("hh:mm:ss:zzz")));

			QStandardItem *tmpStatus = new QStandardItem("В очереди");
			tmpStatus->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
			chosen_list.push_back(tmpStatus);

			QStandardItem *tmpProcess = new QStandardItem(tmp_proc->name);
			tmpProcess->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
			chosen_list.push_back(tmpProcess);

			chosen_model->invisibleRootItem()->appendRow(chosen_list);
			chosen_table->updateCheckBox();
			return true;
		}
	}
	CATCH_EXCEPTION("AutoPage_ui::addProcessToQueue()");
	return false;
}

void AutoPage_ui::deleteProcessFromChosenModel(int row)
{
	try
	{
		//Trace T(QString("AutoPage_ui::deleteProcessFromChosenModel(%1)").arg(row).toStdString());
		chosen_model->removeRow(row);
	}
	CATCH_EXCEPTION("AutoPage_ui::deleteProcessFromChosenModel()");
}

void AutoPage_ui::clearChosenModel()
{
	try
	{
		//Trace T("AutoPage_ui::clearChosenModel");
		setVisibleEPTree(false);
		clearEPTree();
		chosen_model->clear();
		set_chosen_header();
	}
	CATCH_EXCEPTION("AutoPage_ui::clearChosenModel()");
}

void AutoPage_ui::enableChosenModel()
{
	try
	{
		//Trace T("AutoPage_ui::enableChosenModel");
		for(int i = 0, end = chosen_model->rowCount(); i < end; ++i)
			for(int j = 0, end = chosen_model->columnCount(); j < end; ++j)
				chosen_model->item(i, j)->setEnabled(true);
	}
	CATCH_EXCEPTION("AutoPage_ui::enableChosenModel()");
}
void AutoPage_ui::updateTime(int row)
{
	try
	{
		//Trace T(QString("AutoPage_ui::updateTime(%1)").arg(row).toStdString());
		QTime time = chosen_model->data(chosen_model->index(row, 1), Qt::DisplayRole).toTime();
		if(QTime(0, 0, 0, 0).secsTo(time) > 0)
			time = time.addSecs(-1);
		chosen_model->setData(chosen_model->index(row, 1) ,time.toString("hh:mm:ss:zzz"));
	}
	CATCH_EXCEPTION("AutoPage_ui::updateTime()");
}

void AutoPage_ui::disableProcessTimeDelay(int row)
{
	try
	{
		//Trace T(QString("AutoPage_ui::disableProcessTimeDelay(%1)").arg(row).toStdString());
		int table_rows = chosen_model->rowCount();
		if((table_rows > 0) && (row <= (table_rows - 1)))
		{
			for(int i = 0, end = chosen_model->columnCount(); i < end; ++i)
				chosen_model->item(row, i)->setEnabled(false);
		}
	}
	CATCH_EXCEPTION("AutoPage_ui::disableProcessTimeDelay()");
}
void AutoPage_ui::addProtocolToTree(const QString& processPath,  QString startTime, QString prot_res)
{
	try
	{
		//Trace T(QString("AutoPage_ui::addProtocolToTree(%1, %2, %3)").arg(processPath).arg(startTime).arg(prot_res).toStdString());
		Process* proc = findProcessByPath(processPath);
		QString in_path = QString("%1%2").arg(proc->internalPath.isEmpty() ? "" : proc->internalPath +"/").arg(proc->name);
	
		QStandardItem* item = getItemByProcessInternalPath(in_path.split("/"), process_tree_model->invisibleRootItem(), JSFILE);

		QString name = QString("%1_%2").arg(startTime).arg(prot_res);
		QString full_name = QString("%1/%2").arg(name).arg(in_path);

		QStandardItem* tmp_item = new QStandardItem(full_name);
		tmp_item->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
		tmp_item->setData(name, Qt::UserRole);
		tmp_item->setData(in_path, InPathRole);
	
		int n = recent_list_model->rowCount();
		if(n >= op->get(ClientOptions::LN_RECENT_LIST_MAX).toInt())
			recent_list_model->removeRow(n-1);

		recent_list_model->appendRow(tmp_item);
		recent_list_model->sort(0, Qt::DescendingOrder);
		makeProtocol(item, name);
	}
	CATCH_EXCEPTION("AutoPage_ui::addProtocolToTree()");
}

void AutoPage_ui::serverErrorDialogInAutoMode(QString error, int btns)
{
	try
	{
		//Trace T(QString("AutoPage_ui::serverErrorDialogInAutoMode(%1, %2)").arg(error).arg(btns).toStdString());
		chosen_model->setData(chosen_model->index(0, 0), "00:00:00:000");
		QPushButton* repeat_but = new QPushButton("Повторное выполнение оператора");
		QPushButton* resume_but = new QPushButton("Продолжить процесс управления");
		QPushButton* to_dm_but = new QPushButton("Выйти в ДИАЛОГ");
		QPushButton* abort_but = new QPushButton("Прекратить контроль");
		QPushButton* em_but = new QPushButton("Аварийный останов");

		QPalette palette;
		palette.setColor(QPalette::ButtonText, Qt::red);
		em_but->setPalette(palette);

		QDialog* controlDialog = new QDialog;
		controlDialog->setFont(instruments::mainFont());
		controlDialog->setWindowFlags(Qt::SubWindow);
		controlDialog->setWindowTitle("Выберите действие");
		QVBoxLayout* v_layout = new QVBoxLayout(controlDialog);
		QTextBrowser* text_br = new QTextBrowser;
		text_br->setFont(instruments::mainFont());
		text_br->setFixedHeight(100);
		text_br->setText(error);
		v_layout->addWidget(text_br);
		
		QHBoxLayout* h_layout = new QHBoxLayout;
		typedef DataStructure DS;
		if(btns & DS::DIALOG_BTN)
			h_layout->addWidget(to_dm_but);
		if(btns & DS::STOP_BTN)
			h_layout->addWidget(abort_but);
		if(btns & DS::RESTART_BTN)
			v_layout->addWidget(repeat_but);
		if(btns & DS::RESUME_BTN)
			v_layout->addWidget(resume_but);
		//if(btns & DS::EMERG_BTN)
		v_layout->addWidget(em_but);

		v_layout->addLayout(h_layout);

		QObject::connect(to_dm_but,  SIGNAL(clicked()),	controlDialog, SLOT(accept()));
		QObject::connect(resume_but, SIGNAL(clicked()),	controlDialog, SLOT(accept()));
		QObject::connect(abort_but,  SIGNAL(clicked()),	controlDialog, SLOT(accept()));
		QObject::connect(repeat_but, SIGNAL(clicked()),	controlDialog, SLOT(accept()));
		QObject::connect(em_but,	 SIGNAL(clicked()),	controlDialog, SLOT(accept()));

		QObject::connect(to_dm_but,  SIGNAL(clicked()), &ITCObject::Instance().getAutoExecThread(), SLOT(toDM()));
		QObject::connect(resume_but, SIGNAL(clicked()), &ITCObject::Instance().getAutoExecThread(), SLOT(resume()));
		QObject::connect(abort_but,  SIGNAL(clicked()), &ITCObject::Instance().getAutoExecThread(), SLOT(stopEvaluateAlt()));
		QObject::connect(repeat_but, SIGNAL(clicked()), &ITCObject::Instance().getAutoExecThread(), SLOT(restartLC()));
		QObject::connect(em_but,	 SIGNAL(clicked()), &ITCObject::Instance().getAutoExecThread(), SLOT(stopEvaluateAlt()));
		QObject::connect(em_but,	 SIGNAL(clicked()),	&ITCObject::Instance(), SIGNAL(emergencyStop()));

		controlDialog->exec();
	}
	CATCH_EXCEPTION("AutoPage_ui::serverErrorDialogInAutoMode()");
}

QTime AutoPage_ui::getTimeDelay(int row)
{
	try
	{
		//Trace T(QString("AutoPage_ui::getTimeDelay(%1)").arg(row).toStdString());
		if((row >= 0) && (row < chosen_model->rowCount()))
			return chosen_model->data(chosen_model->index(row, 1), Qt::DisplayRole).toTime();
	}
	CATCH_EXCEPTION("AutoPage_ui::getTimeDelay()");
	return QTime(0, 0, 0, 0);
}
void AutoPage_ui::changeCommandstatus(int row, QString status, int time_delay)
{
	try
	{
		//Trace T(QString("AutoPage_ui::changeCommandstatus(%1, %2, %3)").arg(row).arg(status).arg(time_delay).toStdString());
		if((row >= 0) && (row < chosen_model->rowCount()))
		{
			chosen_model->setData(chosen_model->index(row, 1), QTime(0, 0, 0, 0).addMSecs(time_delay).toString("hh:mm:ss:zzz"));
			chosen_model->setData(chosen_model->index(row, 2), status);
		}
	}
	CATCH_EXCEPTION("AutoPage_ui::changeCommandstatus()");
}
QList<int> AutoPage_ui::getIndexFocusCommandFromChosenModel()
{
	try
	{
		//Trace T("AutoPage_ui::getIndexFocusCommandFromChosenModel");
		QList<int> list;
		foreach(QModelIndex index, chosen_table->selectionModel()->selectedIndexes())
			if(!list.contains(index.row()))
				list << index.row();

		qStableSort(list.begin(), list.end(), qGreater<int>());

		return list;
	}
	CATCH_EXCEPTION("AutoPage_ui::getIndexFocusCommandFromChosenModel()");
	return QList<int>();
}
QStandardItem* AutoPage_ui::getItemByProcessInternalPath(QStringList internalPath, QStandardItem *parentItem, DataTypes f_type)
{
	try
	{
		//Trace T(QString("AutoPage_ui::getItemByProcessInternalPath(%1, %2)").arg(internalPath.join(", ")).arg(parentItem ? parentItem->text() : "").toStdString());
		QString itemName = internalPath.takeFirst();
		for(int i = 0, end = parentItem->rowCount(); i < end; ++i)
		{
			QStandardItem* item = parentItem->child(i, 0);
			if(item->text() == itemName)
			{
				if(!internalPath.count())
				{
					if(item->data(Qt::UserRole).toInt() == f_type)
						return item;
				}
				else
				{
					QStandardItem* tmp_item = getItemByProcessInternalPath(internalPath, item, f_type);
					if(tmp_item && (tmp_item->data(Qt::UserRole).toInt() == f_type))
						return  tmp_item;
				}
			}
		}
	}
	CATCH_EXCEPTION("AutoPage_ui::getItemByProcessInternalPath()");
	return 0;
}
void AutoPage_ui::setProcessEnable(int row)
{
	try
	{
		//Trace T(QString("AutoPage_ui::setProcessEnable(%1)").arg(row).toStdString());
		if(chosen_model->item(row, 2)->text() != "Завершено")
			for(int i = 0, end = chosen_model->columnCount(); i < end; ++i)
				chosen_model->item(row, i)->setEnabled(true);
	}
	CATCH_EXCEPTION("AutoPage_ui::setProcessEnable()");
}

void AutoPage_ui::resetProcessStatus(int row, int time)
{
	try
	{
		//Trace T(QString("AutoPage_ui::resetProcessStatus(%1, %2)").arg(row).arg(time).toStdString());
		chosen_model->setData(chosen_model->index(row, 1),QTime(0, 0, 0, 0).addMSecs(time).toString("hh:mm:ss:zzz"));
		chosen_model->item(row, 2)->setText("В очереди");
	}
	CATCH_EXCEPTION("AutoPage_ui::resetProcessStatus()");
}

QList<int> AutoPage_ui::getCheckedRows()
{
	try
	{
		//Trace T("AutoPage_ui::getCheckedRows");
		QList<int> ret_list;
		QStandardItem* root_item = chosen_model->invisibleRootItem();
		for(int i = 0, end = root_item->rowCount(); i < end; ++i)
			if(root_item->child(i, 0)->checkState() == Qt::Checked)
				ret_list.push_back(i);

		return ret_list;
	}
	CATCH_EXCEPTION("AutoPage_ui::getCheckedRows()");
	return QList<int>();
}

void AutoPage_ui::processIsMissed(int row)
{
	try
	{
		//Trace T(QString("AutoPage_ui::processIsMissed(%1)").arg(row).toStdString());
		if((row < chosen_model->rowCount()) && (row >= 0))
			chosen_model->setData(chosen_model->index(row, 2), "Пропущено");
	}
	CATCH_EXCEPTION("AutoPage_ui::processIsMissed()");
}

int AutoPage_ui::makeChoiceDlg(QString text, QStringList vals, int wait_time, int default_val, QVariantList cb_states)
{
	try
	{
		//Trace T(QString("AutoPage_ui::processIsMissed(%1, %2, %3, %4)").arg(text).arg(vals.join(", ")).arg(wait_time).arg(default_val).toStdString());
		if(multipleChoceMsg)
			delete multipleChoceMsg;

		multipleChoceMsg = new ChooseDialog();
		multipleChoceMsg->setFont(instruments::journalFont());
		multipleChoceMsg->setModal(false);
		

		int ret = multipleChoceMsg->start(text, vals, wait_time, cb_states);
		if(ret != -1)
			ITCObject::Instance().writeRes(QVariantList() << ret << QVariant(multipleChoceMsg->getCheckStates()));
		else if(wait_time > 0)
		{
			ret = ((default_val < vals.count()) && (default_val > 0)) ? default_val : 0;
			ITCObject::Instance().writeRes(QVariantList() << ret << QVariant(multipleChoceMsg->getCheckStates()));
		}

		/*(ITCObject::Instance().getEvalParam(Evaluator::DEBUG).toBool()) ? */ITCObject::Instance().userReady()/* : SetEvent(ITCObject::Instance().inputDataEvent)*/;
		return ret;
	}
	CATCH_EXCEPTION("AutoPage_ui::makeChoiceDlg()");
	return 0;
}

void AutoPage_ui::closeUserDialogs()
{
	try
	{
		//Trace T("AutoPage_ui::closeUserDialogs");
		if(in_dial->isVisible())
			in_dial->finish();

		if(multipleChoceMsg->isVisible())
			multipleChoceMsg->reject();
	}
	CATCH_EXCEPTION("AutoPage_ui::closeUserDialogs()");
}

void AutoPage_ui::returnToPreviousEP()
{
	try
	{
		//Trace T("AutoPage_ui::returnToPreviousEP");
		if(curEPparent != rootItemEPTree)
		{
			curEPparent->setBackground(QBrush(QColor(Qt::white)));
			curEPparent = curEPparent->parent();
			if(curEPparent != rootItemEPTree)
				curEPparent->setBackground(QBrush(QColor(Qt::green)));
		}
		exec_process_tree->expandAll();
	}
	CATCH_EXCEPTION("AutoPage_ui::returnToPreviousEP()");
}

void AutoPage_ui::addProcessToEPTree(QString name)
{
	try
	{
		//Trace T(QString("AutoPage_ui::addProcessToEPTree(%1)").arg(name).toStdString());
		QStandardItem* item = findInEPTree(name);
		if(curEPparent != rootItemEPTree)
			curEPparent->setBackground(QBrush(QColor(Qt::white)));
		if(item == NULL)
		{
			item = new QStandardItem(name + " [1]");
			item->setData(1, Qt::UserRole);
			item->setData(name, InPathRole);
			item->setFlags(Qt::ItemIsEnabled);
			curEPparent->appendRow(item);
		}
		else
		{
			int cur_count = item->data(Qt::UserRole).toInt() + 1;
			item->setText(QString("%1 [%2]").arg(item->data(InPathRole).toString()).arg(cur_count));
			item->setData(cur_count, Qt::UserRole);
		}
		curEPparent = item;
		curEPparent->setBackground(QBrush(QColor(Qt::green)));
		exec_process_tree->expandAll();
	}
	CATCH_EXCEPTION("AutoPage_ui::addProcessToEPTree()");
}

void AutoPage_ui::setVisibleEPTree(bool visible)
{
	//Trace T(QString("AutoPage_ui::setVisibleEPTree(%1)").arg(visible).toStdString());
	chosen_table->setFocus();
	exec_process_tree->setVisible(visible);
}

void AutoPage_ui::clearEPTree()
{
	//Trace T("AutoPage_ui::setVisibleEPTree");
	exec_process_tree_model->clear();

	rootItemEPTree = new QStandardItem("Процессы");
	exec_process_tree_model->invisibleRootItem()->setChild(0, rootItemEPTree);
	curEPparent = rootItemEPTree;
}

QStandardItem* AutoPage_ui::findInEPTree(const QString& text)
{
	try
	{
		//Trace T(QString("AutoPage_ui::findInEPTree(%1)").arg(text).toStdString());
		for(int i = 0, end = curEPparent->rowCount(); i < end; ++i)
		{
			QStandardItem* child_item = curEPparent->child(i,0);
			if(!child_item->data(InPathRole).toString().compare(text))
				return child_item;
		}
	}
	CATCH_EXCEPTION("AutoPage_ui::findInEPTree()");
	return NULL;
}

 void AutoPage_ui::getProcessPathList(QStringList& p_list)
{
	for(auto itr(processes.begin()), end(processes.end()); itr != end; ++itr)
		p_list.push_back(itr->get()->path);
}