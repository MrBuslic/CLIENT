#include "../logs/proxy.h"
#include "ArchivePage_ui.h"
#include "../common_functions/instruments.h"
#include "../logs/ProtocolDialog.h"

FileDataWidget::FileDataWidget(QString fileName, QWidget* parent) 
	: QDialog(parent), f_name(fileName)
{
	QVBoxLayout* v_lay = new QVBoxLayout(this);
	setFont(instruments::mainFont());
	setMinimumSize(300, 400);
	setAttribute(Qt::WA_DeleteOnClose);
	setWindowFlags(Qt::Window);

	QHBoxLayout* h_lay = new QHBoxLayout(this);
	update_btn.setIcon(QIcon(":images/refresh.PNG"));
	update_btn.setIconSize(QSize(28,28));
	update_btn.setFixedSize(32,32);

	save_btn.setIcon(QIcon(":images/log_save.png"));
	save_btn.setIconSize(QSize(28,28));
	save_btn.setFixedSize(32,32);

	l_view.setModel(&model);
	updateFileData();

	log_widg.makeFilterTree();

	connect(&log_widg, SIGNAL(addFilter(QString, bool)), &filter_obj, SLOT(addFilter(QString, bool)));
	connect(&log_widg, SIGNAL(removeFilter(QString, bool)), &filter_obj, SLOT(removeFilter(QString, bool)));
	connect(&filter_obj, SIGNAL(filtersChanged()), this, SLOT(updatelogView()));
	connect(&update_btn, SIGNAL(clicked()), this, SLOT(updateFileData()));
	connect(&save_btn, SIGNAL(clicked()), this, SLOT(saveLogs()));
	connect(this, SIGNAL(closed(QString)), parent, SLOT(removeVisibleWidg(QString)));

	h_lay->addWidget(&update_btn);
	h_lay->addWidget(&save_btn);
	v_lay->addWidget(&l_view);
	v_lay->addLayout(h_lay);
	v_lay->addWidget(&log_widg);

	setWindowTitle(fileName);
}

void FileDataWidget::updateFileData()
{
	Trace T("FileDataWidget::updateFileData");
	model.clear();
	file_data.clear();
	QFile file(f_name);
	if(file.exists() && file.open(QIODevice::Text | QIODevice::ReadOnly))
	{
		QTextStream in(&file);
		while(!in.atEnd())
		{
			QString line = in.readLine();
			if(filter_obj.checkText(line))
				model.appendRow(new QStandardItem(line));
			file_data.push_back(line);
		}
		file.close();
	}
}

void FileDataWidget::updatelogView()
{
	Trace T("FileDataWidget::updatelogView");
	model.clear();
	foreach(QString line_data, file_data)
	{
		if(filter_obj.checkText(line_data))
			model.appendRow(new QStandardItem(line_data));
	}
}

QString FileDataWidget::getFileName() const
{
	Trace T("FileDataWidget::getFileName");
	return f_name;
}

void FileDataWidget::closeEvent(QCloseEvent* ev)
{
	Trace T("FileDataWidget::closeEvent");
	emit closed(f_name);
	ev->accept();
}

void FileDataWidget::saveLogs()
{
	try
	{
		Trace T("FileDataWidget::saveLogs");
		QString cur_path = QCoreApplication::applicationDirPath();
		QString fileName = QFileDialog::getSaveFileName(this, QString("%1. Сохранение сообщений").arg(windowTitle()), cur_path, "Текстовые файлы (*.txt);;Все(*.*)");
		if(fileName.isEmpty())
			fileName = cur_path;

		QFile _file(fileName);
		_file.open(QIODevice::WriteOnly);
		QTextStream in(&_file);
		in.setCodec("UTF-8");

		for (int i = 0, end = model.rowCount(); i < end; ++i)
			in << model.item(i, 0)->text() << "\r\n";

		_file.close();
	}
	CATCH_EXCEPTION("LogWindow::saveLogs()");
}

bool ArchiveMainSFPModel::lessThan(const QModelIndex &left, const QModelIndex &right ) const
{
	Trace T(QString("ArchiveMainSFPModel::closeEvent l_row %1 r_row %2").arg(left.row()).arg(right.row()).toStdString());
	bool left_is_dir = left.data(Qt::UserRole).toInt() == ArchivePage_ui::DIR;
	bool right_is_dir = right.data(Qt::UserRole).toInt() == ArchivePage_ui::DIR;
	if(left_is_dir && right_is_dir || (!left_is_dir && !right_is_dir))
		return (left.data(Qt::DisplayRole).toString().compare(right.data(Qt::DisplayRole).toString(), Qt::CaseInsensitive) > 0);
	else
		return (!left_is_dir && right_is_dir);
}

void ProtocolView::keyPressEvent(QKeyEvent* ev)
{
	Trace T("ProtocolView::keyPressEvent");
	if(ev->key() == Qt::Key_Delete)
		emit removeProtocol();

	QListView::keyPressEvent(ev);
}

ArchivePage_ui::ArchivePage_ui(QWidget* host) : host_widget(host), widgetNamePrefix("pj_widget-"), cur_widg_ind(-1)
{

}
ArchivePage_ui::~ArchivePage_ui()
{
	delete main_tree_model;
	delete prot_list_model;
	delete sfp_prot_list_model;
	delete journal_model;
	delete protocol_model;
	delete main_sort_model;
}
void ArchivePage_ui::setUpDialog()
{
	//Главная "схема страницы"
	QVBoxLayout *pageLayout = new QVBoxLayout(host_widget);

	main_tree_model = new QStandardItemModel;
	main_sort_model = new ArchiveMainSFPModel;
	main_sort_model->setSourceModel(main_tree_model);
	main_tree = new QTreeView(host_widget);
	main_tree->setModel(main_sort_model);
	main_tree->setHeaderHidden(true);
	main_tree->setFont(instruments::mainFont());
	main_tree->setMinimumWidth(200);

	prot_list_model = new QStandardItemModel;
	sfp_prot_list_model = new ProtSortFilterProxyModel();
	sfp_prot_list_model->setSourceModel(prot_list_model);
	sfp_prot_list_model->setFilterKeyColumn(0);
    sfp_prot_list_model->setFilterRegExp(".*");

	prot_list = new ProtocolView(host_widget);
	prot_list->setModel(sfp_prot_list_model);
	prot_list->setFont(instruments::mainFont());

	QGroupBox* prot_gb = new QGroupBox;
	QVBoxLayout* prot_lay = new QVBoxLayout(prot_gb);
	prot_lay->addWidget(prot_list);
	prot_lay->setMargin(0);
	
	QWidget* cwidget = new QWidget;
	QVBoxLayout* c_lay = new QVBoxLayout(cwidget);
	journal_model = new QStandardItemModel;
	journal_view = new QListView;
	journal_view->setModel(journal_model);
	journal_view->setFont(instruments::mainFont());
	journal_view->setMaximumHeight(220);

	protocol_model = new QStandardItemModel;
	protocol_view = new QListView;
	protocol_view->setModel(protocol_model);
	protocol_view->setFont(instruments::mainFont());
	protocol_view->setMaximumHeight(220);
	c_lay->addWidget(new QLabel("Список ИОК"));
	c_lay->addWidget(main_tree);
	c_lay->addWidget(new QLabel("Журналы"));
	c_lay->addWidget(journal_view);
	c_lay->addWidget(new QLabel("Протоколы"));
	c_lay->addWidget(protocol_view);
	c_lay->setMargin(0);

	QMainWindow* main = new QMainWindow;
	main->setCentralWidget(cwidget);

	QDockWidget* dock = new QDockWidget("Список протоколов ИОК", main);
	dock->setWidget(prot_gb);
	dock->setFeatures(QDockWidget::NoDockWidgetFeatures);
	dock->setMinimumWidth(200);

	main->addDockWidget(Qt::RightDockWidgetArea,dock);

	pageLayout->addWidget(main);

	foreach(QString f_name, LOGSMODEL::Instance().getFJFilesFromDB(Logs_Model::JOURNAL))
		addFileToPJ(f_name, Logs_Model::JOURNAL);
	journal_model->sort(0, Qt::DescendingOrder);

	foreach(QString f_name, LOGSMODEL::Instance().getFJFilesFromDB(Logs_Model::PROTOCOL))
		addFileToPJ(f_name, Logs_Model::PROTOCOL);
	protocol_model->sort(0, Qt::DescendingOrder);

	QObject::connect(journal_view, SIGNAL(doubleClicked(QModelIndex)), host_widget, SLOT(pjListsItemDoubleClicked(QModelIndex)));
	QObject::connect(protocol_view, SIGNAL(doubleClicked(QModelIndex)), host_widget, SLOT(pjListsItemDoubleClicked(QModelIndex)));
	QObject::connect(main_tree, SIGNAL(clicked(QModelIndex)), host_widget, SLOT(tree_item_clicked(QModelIndex)));
	QObject::connect(prot_list, SIGNAL(doubleClicked(QModelIndex)), host_widget, SLOT(list_item_dbl_clicked(QModelIndex)));
	QObject::connect(prot_list, SIGNAL(removeProtocol()), host_widget, SLOT(removeFile()));
}
void ArchivePage_ui::updateFilesTree()
{
	try
	{
		Trace T("ArchivePage_ui::updateFilesTree");
		QModelIndex ind = main_tree->currentIndex();
		QString in_path = ind.data(InPathRole).toString();
		QString name = ind.data(Qt::DisplayRole).toString();

		QList<DBFileInfo > dbfiles_list = LOGSMODEL::Instance().getDBFiles();
		foreach(DBFileInfo f_info, dbfiles_list)
		{
			QStringList path_list;
			if(!f_info.internalPath.isEmpty())
				path_list = f_info.internalPath.split('/');

			int end_ind = QRegExp("_\\d+\\.\\d+\\.\\d+\\_\\d+\\.\\d+\\.\\d+").lastIndexIn(f_info.fileName);
			QString f_name = f_info.fileName.left(end_ind);
			QStandardItem* item = findProtocolInTree(main_tree_model->invisibleRootItem(), f_info.internalPath, f_name);
			if(item == NULL)
				appendPathToTree(path_list << f_name , f_info.internalPath);
		}
		if(ind.isValid())
			QMetaObject::invokeMethod(host_widget, "tree_item_clicked", Qt::DirectConnection, Q_ARG(QModelIndex, ind));
		main_tree->sortByColumn(0);
	}
	CATCH_EXCEPTION("ArchivePage_ui::updateFilesTree()");
}
void ArchivePage_ui::appendPathToTree(QStringList path_list, QString in_path)
{
	Trace T(QString("ArchivePage_ui::appendPathToTree path_list %1 in_path %2").arg(path_list.join("/")).arg(in_path).toStdString());
	createTreeProcessInternalPath(path_list, main_tree_model->invisibleRootItem(), in_path);
}
void ArchivePage_ui::appendFileToList(QString in_path, QString fileName)
{
	try
	{
		Trace T(QString("ArchivePage_ui::appendPathToTree in_path %1 fileName %2").arg(in_path).arg(fileName).toStdString());
		QString tree_path = main_tree->currentIndex().data(InPathRole).toString();
		if(tree_path == in_path)
		{
			addItemToProtocolList(fileName);
			prot_list_model->sort(0, Qt::DescendingOrder);
		}
	}
	CATCH_EXCEPTION("ArchivePage_ui::appendFileToList()");
}

void ArchivePage_ui::updateFilesList(QString generality, QString in_path)
{
	try
	{
		Trace T(QString("ArchivePage_ui::appendPathToTree generality %1 in_path %2 ").arg(generality).arg(in_path).toStdString());
		prot_list_model->clear();
		foreach(DBFileInfo f_info, LOGSMODEL::Instance().getDBFiles(QString("{fileName: {$regex : \"%1\"}, in_path:\"%2\"}").arg(generality).arg(in_path)))
			addItemToProtocolList(f_info.fileName);
		prot_list_model->sort(0, Qt::DescendingOrder);
	}
	CATCH_EXCEPTION("ArchivePage_ui::updateFilesList()");
}


void ArchivePage_ui::createTreeProcessInternalPath(QStringList internalPath, QStandardItem *parentItem, const QString& in_path)
{
	try
	{
		Trace T(QString("ArchivePage_ui::createTreeProcessInternalPath internalPath %1 parentItem %2 in_path %3").arg(internalPath.join("/")).arg(parentItem->text()).arg(in_path).toStdString());
		QString itemName = internalPath.takeFirst();
		for(int i = 0, end = parentItem->rowCount(); i < end; ++i)
		{
			QStandardItem* item = parentItem->child(i, 0);
			if((item->text() == itemName))
				return (internalPath.count()) ?	createTreeProcessInternalPath(internalPath, item, in_path) : void(); 
		}
	
		QStandardItem* item = new QStandardItem(itemName);
		item->setFlags(Qt::ItemIsEnabled|Qt::ItemIsSelectable);
		parentItem->appendRow(item);


		if(internalPath.isEmpty())
		{
		
			item->setData(JSFILE, Qt::UserRole);
			item->setIcon(QIcon(":/images/jsfile.png"));
			item->setData(in_path, InPathRole);
		}
		else
		{
			item->setData(DIR, Qt::UserRole);
			item->setIcon(QIcon(":/images/archive.PNG"));
			createTreeProcessInternalPath(internalPath, item, in_path);
		}
	}
	CATCH_EXCEPTION("ArchivePage_ui::createTreeProcessInternalPath()");
}
void ArchivePage_ui::filterProtList(QDateTime startDT,QDateTime endDT)
{
	Trace T("ArchivePage_ui::filterProtList");
	sfp_prot_list_model->setDT(startDT,endDT);
}

void ArchivePage_ui::addItemToProtocolList(QString protocolFile)
{
	try
	{
		Trace T(QString("ArchivePage_ui::addItemToProtocolList protocolFile %1").arg(protocolFile).toStdString());
		QStandardItem* tmp_item = new QStandardItem();

		protocolFile.chop(4);

		tmp_item->setText(protocolFile.mid(QRegExp("\\d+\\.\\d+\\.\\d+\\_\\d+\\.\\d+\\.\\d+").indexIn(protocolFile)));
		tmp_item->setIcon(QIcon(":/images/journal.gif"));
		tmp_item->setFlags(Qt::ItemIsEnabled|Qt::ItemIsSelectable);

		prot_list_model->appendRow(tmp_item);
	}
	CATCH_EXCEPTION("ArchivePage_ui::addItemToProtocolList()");
}

void ArchivePage_ui::renewProtListWithName(QString name)
{
	Trace T(QString("ArchivePage_ui::renewProtListWithName protocolFile %1").arg(name).toStdString());
	sfp_prot_list_model->setFilterRegExp(QString("%1.*").arg(name));
//	sfp_prot_list_model->invalidate();
}

QStringList ArchivePage_ui::getCurrentProtocols()
{
	try
	{
		Trace T("ArchivePage_ui::getCurrentProtocols");
		QStringList ret_list;

		for(int i = 0, end = prot_list_model->rowCount(); i < end; ++i)
			ret_list.push_back(prot_list_model->index(i, 0).data().toString());
	
		return ret_list;
	}
	CATCH_EXCEPTION("ArchivePage_ui::getCurrentProtocols()");
	return QStringList();
}

QStandardItem* ArchivePage_ui::findProtocolInTree(QStandardItem* item, QString in_path, QString name)
{
	try
	{
		Trace T(QString("ArchivePage_ui::findProtocolInTree item %1 in_path %2 name %3").arg(item->text()).arg(in_path).arg(name).toStdString());
		if(item->data(InPathRole).toString() == in_path && item->text() == name)
			return item;
		for(int i = 0, end = item->rowCount(); i < end; ++i)
		{
			QStandardItem* tmp_item = findProtocolInTree(item->child(i,0), in_path, name);
			if(tmp_item != NULL)
				return tmp_item;
		}
	}
	CATCH_EXCEPTION("ArchivePage_ui::findProtocolInTree()");
	return NULL;
}

QModelIndex ArchivePage_ui::getSelectedProtocolIndex()
{
	try
	{
		Trace T("ArchivePage_ui::getSelectedProtocolIndex");
		return prot_list->selectionModel()->currentIndex();//selectedIndexes();
	}
	CATCH_EXCEPTION("ArchivePage_ui::getCurrentProtocolIndex()");
	return QModelIndex();
}


void ArchivePage_ui::addFileToPJ(QString f_name, Logs_Model::fileTypes type)
{
	Trace T(QString("ArchivePage_ui::addFileToPJ f_name %1 type %2").arg(f_name).arg(type).toStdString());
	QStandardItem* item = new QStandardItem(f_name.remove(".txt"));
	item->setEditable(false);
	(type == Logs_Model::JOURNAL) ? journal_model->appendRow(item) : protocol_model->appendRow(item);
}

void ArchivePage_ui::showFileData(QString f_name)
{
	Trace T(QString("ArchivePage_ui::showFileData f_name %1").arg(f_name).toStdString());
	if(obj_names_map.contains(f_name))
	{
		FileDataWidget* fdw = host_widget->findChild<FileDataWidget*>(obj_names_map.value(f_name));
		if(fdw)
		{
			fdw->raise();
			fdw->setFocus();
		}
	}
	else
	{
		FileDataWidget* fdw = new FileDataWidget(f_name, host_widget);
		QString obj_name = widgetNamePrefix + QString::number(++cur_widg_ind);
		fdw->setObjectName(obj_name);
		obj_names_map.insert(f_name, obj_name);
		fdw->show();
	}
}

void ArchivePage_ui::removeVisibleWidg(QString f_name)
{
	Trace T(QString("ArchivePage_ui::removeVisibleWidg f_name %1").arg(f_name).toStdString());
	obj_names_map.remove(f_name);
}
