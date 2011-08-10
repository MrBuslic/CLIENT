#include "searchwindow.h"
#include "../common_functions/instruments.h"

SearchWindow::SearchWindow(QDialog *parent):QDialog(parent)
{
	setWindowFlags(Qt::Dialog|Qt::WindowCloseButtonHint);
	setWindowTitle("Поиск директив");

	QVBoxLayout* v_layout = new QVBoxLayout(this);
	
	search_field = new QLineEdit();
	search_field->setFont(instruments::firstFont());
	
	search_model = new QStandardItemModel();

	sfp_model = new QSortFilterProxyModel();
	sfp_model->setFilterKeyColumn(0);
	sfp_model->setFilterRegExp(".*");
	sfp_model->setSourceModel(search_model);
	search_list = new QListView(this);
	search_list->setModel(sfp_model);
	search_list->setFont(instruments::firstFont());
	
	v_layout->addWidget(search_field);
	v_layout->addWidget(search_list);

	connect(search_list,SIGNAL(clicked(QModelIndex)),parent,SLOT(search_list_item_clicked(QModelIndex)));
	connect(search_field,SIGNAL(textChanged(QString)),this,SLOT(renewSearchList(QString)));
}

void SearchWindow::renewSearchList(QString str)
{
	sfp_model->setFilterRegExp("^"+str.toUpper()+".*");
	sfp_model->sort(0);
}
void SearchWindow::setListData(const QStringList& processes)
{
	search_model->clear();
	foreach(QString command_name,processes)
	{
		QStandardItem* std_item = new QStandardItem(command_name);
		std_item->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
		search_model->appendRow(std_item);
	}
	sfp_model->sort(0);
}