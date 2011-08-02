#include "searchwindow.h"

SearchWindow::SearchWindow(QDialog *parent):QDialog(parent)
{
	QFont font;
    font.setPointSize(11);
    font.setBold(true);
    font.setFamily(QString::fromUtf8("Arial"));
	
	setWindowFlags(Qt::Dialog|Qt::WindowCloseButtonHint);
	setWindowTitle("Поиск директив");

	QVBoxLayout* v_layout = new QVBoxLayout(this);
	
	search_field = new QLineEdit();
	search_field->setFont(font);
	
	search_model = new QStandardItemModel();

	sfp_model = new QSortFilterProxyModel();
	sfp_model->setFilterKeyColumn(0);
	sfp_model->setFilterRegExp(".*");
	sfp_model->setSourceModel(search_model);
	search_list = new QListView(this);
	search_list->setModel(sfp_model);
	search_list->setFont(font);
	
	v_layout->addWidget(search_field);
	v_layout->addWidget(search_list);

	connect(search_list,SIGNAL(clicked(QModelIndex)),parent,SLOT(search_list_item_clicked(QModelIndex)));
	connect(search_field,SIGNAL(textChanged(QString)),this,SLOT(renewSearchList(QString)));
}

void SearchWindow::renewSearchList(QString str)
{
	sfp_model->setFilterRegExp("^"+str.toUpper()+".*");
}
void SearchWindow::setListData(const QStringList& processes)
{
	foreach(QString command_name,processes)
	{
		QStandardItem* std_item = new QStandardItem(command_name);
		std_item->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
		search_model->appendRow(std_item);
	}
	sfp_model->sort(0);
}