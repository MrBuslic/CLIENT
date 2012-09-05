#include "../logs/proxy.h"
#include "ArchivePage_ui.h"
#include "../common_functions/instruments.h"
#include "../logs/ProtocolDialog.h"


bool ArchiveMainSFPModel::lessThan(const QModelIndex &left, const QModelIndex &right ) const
{
	bool left_is_dir = left.data(Qt::UserRole).toInt() == ArchivePage_ui::DIR;
	bool right_is_dir = right.data(Qt::UserRole).toInt() == ArchivePage_ui::DIR;
	if(left_is_dir && right_is_dir || (!left_is_dir && !right_is_dir))
		return (left.data(Qt::DisplayRole).toString().compare(right.data(Qt::DisplayRole).toString(), Qt::CaseInsensitive) > 0);
	else
		return (!left_is_dir && right_is_dir);
}

void ProtocolView::keyPressEvent(QKeyEvent* ev)
{
	if(ev->key() == Qt::Key_Delete)
		emit removeProtocol();

	QListView::keyPressEvent(ev);
}

ArchivePage_ui::ArchivePage_ui(QWidget* host) : host_widget(host)
{

}

ArchivePage_ui::~ArchivePage_ui(void)
{
}
void ArchivePage_ui::setUpDialog()
{
	//Главная "схема страницы"
	QVBoxLayout *pageLayout = new QVBoxLayout(host_widget);

	main_tree_model = new QStandardItemModel;
	ArchiveMainSFPModel* main_sort_model = new ArchiveMainSFPModel;
	main_sort_model->setSourceModel(main_tree_model);
	main_tree = new QTreeView(host_widget);
	main_tree->setModel(main_sort_model);
	main_tree->setHeaderHidden(true);
	main_tree->setFont(instruments::mainFont());

	prot_list_model = new QStandardItemModel;
	sfp_prot_list_model = new ProtSortFilterProxyModel();
	sfp_prot_list_model->setSourceModel(prot_list_model);
	sfp_prot_list_model->setFilterKeyColumn(0);
    sfp_prot_list_model->setFilterRegExp(".*");

	prot_list = new ProtocolView(host_widget);
	prot_list->setModel(sfp_prot_list_model);
	prot_list->setFont(instruments::mainFont());

	QMainWindow* main = new QMainWindow;
	main->setCentralWidget(prot_list);
	QGroupBox* cwidget = new QGroupBox();
	QVBoxLayout* c_layout = new QVBoxLayout(cwidget);
	c_layout->addWidget(main_tree);
	c_layout->setMargin(0);

	QDockWidget* dock = new QDockWidget(main);
	dock->setWidget(cwidget);
	dock->setFeatures(QDockWidget::NoDockWidgetFeatures);
	dock->setMinimumWidth(300);

	dock->setTitleBarWidget(new QWidget());
	dock->titleBarWidget()->hide();

	main->addDockWidget(Qt::LeftDockWidgetArea,dock);
	pageLayout->addWidget(main);
	QObject::connect(main_tree, SIGNAL(clicked(QModelIndex)), host_widget, SLOT(tree_item_clicked(QModelIndex)));
	QObject::connect(prot_list, SIGNAL(doubleClicked(QModelIndex)), host_widget, SLOT(list_item_dbl_clicked(QModelIndex)));
	QObject::connect(prot_list, SIGNAL(removeProtocol()), host_widget, SLOT(removeFile()));
}
void ArchivePage_ui::updateFilesTree()
{
	try
	{
		QString in_path = main_tree->currentIndex().data(InPathRole).toString();
		QString name = main_tree->currentIndex().data(Qt::DisplayRole).toString();

		main_tree_model->clear();
		QList<DBFileInfo > dbfiles_list = LOGSMODEL::Instance().getDBFiles();
		foreach(DBFileInfo f_info, dbfiles_list)
		{
			QStringList path_list;
			if(!f_info.internalPath.isEmpty())
				path_list = f_info.internalPath.split('/');
			
			in_path = path_list.join("/");
			appendPathToTree(path_list << f_info.fileName.left(QRegExp("_\\d+\\.\\d+\\.\\d+\\_\\d+\\.\\d+\\.\\d+").lastIndexIn(f_info.fileName)), in_path);
		}
		if(!name.isEmpty())
		{
			QStandardItem* item = findProtocolInTree(main_tree_model->invisibleRootItem(), in_path, name);
			if(item == NULL)
				prot_list_model->clear();
			else
			{
				main_tree->setCurrentIndex(item->index());
				updateFilesList(item->text(), in_path);
			}
		}
		main_tree->sortByColumn(0);
	}
	CATCH_EXCEPTION("ArchivePage_ui::updateFilesTree()");
}
void ArchivePage_ui::appendPathToTree(QStringList path_list, QString in_path)
{
	createTreeProcessInternalPath(path_list, main_tree_model->invisibleRootItem(), in_path);
}
void ArchivePage_ui::appendFileToList(QString in_path, QString fileName)
{
	try
	{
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
	sfp_prot_list_model->setDT(startDT,endDT);
}

void ArchivePage_ui::addItemToProtocolList(QString protocolFile)
{
	try
	{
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
	sfp_prot_list_model->setFilterRegExp(QString("%1.*").arg(name));
//	sfp_prot_list_model->invalidate();
}

QStringList ArchivePage_ui::getCurrentProtocols()
{
	try
	{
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
		if(item->data(InPathRole).toString() == in_path && item->text() == name)
			return item;
		for(int i = 0, end = item->rowCount(); i < item->rowCount(); ++i)
		{
			QStandardItem* tmp_item = findProtocolInTree(item->child(i,0), in_path, name);
			if(tmp_item != NULL)
				return tmp_item;
		}
	}
	CATCH_EXCEPTION("ArchivePage_ui::findProtocolInTree()");
	return NULL;
}

QModelIndexList ArchivePage_ui::getSelectedProtocolIndex()
{
	try
	{
		return prot_list->selectionModel()->selectedIndexes();
	}
	CATCH_EXCEPTION("ArchivePage_ui::getCurrentProtocolIndex()");
	return QModelIndexList();
}