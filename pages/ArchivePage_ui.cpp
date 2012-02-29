#include "ArchivePage_ui.h"
#include "../common_functions/instruments.h"

ArchivePage_ui::ArchivePage_ui(QWidget* host) : host_widget(host),protocolpath(instruments::protocolsFullPath())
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
	main_tree = new QTreeView(host_widget);
	main_tree->setModel(main_tree_model);
	main_tree->setHeaderHidden(true);
	main_tree->setFont(instruments::firstFont());

	prot_list_model = new QStandardItemModel;
	sfp_prot_list_model = new ProtSortFilterProxyModel();
	sfp_prot_list_model->setSourceModel(prot_list_model);
	sfp_prot_list_model->setFilterKeyColumn(0);
    sfp_prot_list_model->setFilterRegExp(".*");

	prot_list = new QListView(host_widget);
	prot_list->setModel(sfp_prot_list_model);
	prot_list->setFont(instruments::firstFont());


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

	QWidget* lTitleBar  = dock->titleBarWidget();
	dock->setTitleBarWidget(new QWidget());
	delete lTitleBar;

	main->addDockWidget(Qt::LeftDockWidgetArea,dock);
	pageLayout->addWidget(main);
	QObject::connect(main_tree,SIGNAL(clicked(QModelIndex)),host_widget,SLOT(tree_item_clicked(QModelIndex)));
	QObject::connect(prot_list,SIGNAL(clicked(QModelIndex)),host_widget,SLOT(list_item_clicked(QModelIndex)));
}
void ArchivePage_ui::updateFilesTree()
{
	main_tree_model->clear();

	QStringList files = LOGSMODEL::Instance().getDBFilesCommonName("{}");
	for(int i = 0; i < files.count(); ++i)
		appendPathToTree(files[i]);
}
void ArchivePage_ui::appendPathToTree(QString cut_fname)
{
	createTreeProcessInternalPath(cut_fname.split("+"), main_tree_model->invisibleRootItem(), cut_fname);
}
void ArchivePage_ui::appendFileToList(QString in_path, QString fileName, QString log_file,QString dv_file)
{
	QString tree_path = main_tree->currentIndex().data(InPathRole).toString();
	if(tree_path != in_path)
		return;
	addItemToProtocolList(fileName, log_file, dv_file);
}

void ArchivePage_ui::updateFilesList(QString generality, QString in_path)
{
	prot_list_model->clear();
	in_path = in_path.contains('+') ? in_path.left(in_path.lastIndexOf('+')) : "";
	QStringList files = LOGSMODEL::Instance().getDBFiles(QString("{fileName: {$regex : \"%1\"}, in_path:\"%2\"}").arg(generality).arg(in_path));
	for(int i = 0; i < files.count(); i+=3)
		addItemToProtocolList(files[i], files[i+1], files[i+2]);
}


QStandardItem* ArchivePage_ui::createTreeProcessInternalPath(QStringList internalPath, QStandardItem *parentItem, const QString& in_path)
{
	QString itemName = internalPath.takeFirst();
	for(int i=0;i<parentItem->rowCount();i++)
	{
		QStandardItem* item = parentItem->child(i,0);
		if(item->text() == itemName)
		{
			if(internalPath.count()==0)
				return item;
			return createTreeProcessInternalPath(internalPath, item, in_path);
		}
	}

	QStandardItem* item = new QStandardItem(itemName);
	item->setFlags(Qt::ItemIsEnabled|Qt::ItemIsSelectable);
	parentItem->appendRow(item);
	if(internalPath.isEmpty())
	{
		item->setData("js", Qt::UserRole);
		item->setIcon(QIcon(":/images/jsfile.png"));
		item->setData(in_path, InPathRole);
		return item;
	}
	else
	{
		item->setData("dir", Qt::UserRole);
		item->setIcon(QIcon(":/images/archive.PNG"));
		return createTreeProcessInternalPath(internalPath, item, in_path);
	}

}
void ArchivePage_ui::filterProtList(QDateTime startDT,QDateTime endDT)
{
	sfp_prot_list_model->setDT(startDT,endDT);
}

void ArchivePage_ui::addItemToProtocolList(QString protocolFile, QString logFile, QString dvStatusFile)
{
	protocolFile.chop(4);
	int pos = QRegExp("\\d+\\.\\d+\\.\\d+\\_\\d+\\.\\d+\\.\\d+").indexIn(protocolFile);
	
	QStandardItem* tmp_item = new QStandardItem();
	tmp_item->setData(protocolFile.mid(pos),Qt::DisplayRole);
	tmp_item->setData("log",Qt::UserRole);
	tmp_item->setData(logFile, LogRole);
	tmp_item->setData(dvStatusFile, DvStatusRole);
	tmp_item->setIcon(QIcon(":/images/journal.gif"));
	
	tmp_item->setFlags(Qt::ItemIsEnabled|Qt::ItemIsSelectable);

	prot_list_model->appendRow(tmp_item);
}

void ArchivePage_ui::renewProtListWithName(QString name)
{
	sfp_prot_list_model->setFilterRegExp(QString("%1.*").arg(name));
//	sfp_prot_list_model->invalidate();
}