#include "dialogpage.h"
#include "../logs/logwidget_ui.h"

DialogPage::DialogPage(QWidget *parent) : base_page(parent), ui(this)
{
	ui.setUpDialog();
	
	connect(ui.getTreePointer(), SIGNAL(clicked(QModelIndex)),this,SLOT(tree_item_clicked(QModelIndex)));
	connect(ui.getListPointer(), SIGNAL(clicked(QModelIndex)),this,SLOT(modules_list_item_clicked(QModelIndex)));
    connect(ui.getListPointer(), SIGNAL(doubleClicked(QModelIndex)),this,SLOT(modules_list_item_doubleclicked(QModelIndex)));
	w_list.push_back(WIDGETS_POS());

	Loki::Field<0>(w_list.back()) = new control_group(this);
	Loki::Field<1>(w_list.back()) = 1;

	w_list.push_back(WIDGETS_POS());

	Loki::Field<0>(w_list.back()) = new Log_Widget(this);
	Loki::Field<1>(w_list.back()) = 2;

}
void DialogPage::tree_item_clicked(const QModelIndex &index)
{
	ui.tree_item_clicked(index);
}

void DialogPage::modules_list_item_clicked(const QModelIndex &index)
{
	ui.modules_list_item_clicked(index);
}

void DialogPage::modules_list_item_doubleclicked(const QModelIndex &index)
{
	ui.modules_list_item_doubleclicked(index);
}
