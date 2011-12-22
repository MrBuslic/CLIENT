#include "ArchivePage_ui.h"
#include "../common_functions/instruments.h"

ArchivePage_ui::ArchivePage_ui(QWidget* host) : host_widget(host),protocolpath(QCoreApplication::applicationDirPath()+"/"+instruments::protocolsPath())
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

	prot_list_model = new QStandardItemModel;
	prot_list = new QListView(host_widget);
	prot_list->setModel(prot_list_model);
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
}

void ArchivePage_ui::updateFilesList()
{
	prot_list_model->clear();
	foreach(QString fileName,LOGSMODEL::Instance().db->getFilesName("{"+query+"}"))
	{
		QStandardItem* tmp_item = new QStandardItem(fileName.remove(protocolpath+"\\"));
		
		tmp_item->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
		prot_list_model->appendRow(tmp_item);
	}
}

void ArchivePage_ui::appendFileToList(QString fileName)
{
	QStandardItem* tmp_item = new QStandardItem(fileName);
		
	tmp_item->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
	prot_list_model->appendRow(tmp_item);
	prot_list_model->sort(0,Qt::SortOrder::DescendingOrder);
}