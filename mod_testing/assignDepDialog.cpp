#include "assignDepDialog.h"
#include "../AppServer.h"
#include "../additional_thread/execThread.h"


assignDepDialog::assignDepDialog(QWidget *parent) : QDialog(parent), ui(this)
{
	ui.setUpDialog();
	ui.makeTree(ITCObject::Instance().getDepModules());
	ui.tests_tree->setItemDelegateForColumn(1, new ComboDelegate(NULL, cur_list, cur_modules));
	ui.tests_tree->setItemDelegateForColumn(0, new DevDelegate);
	SaveModules();
	connect(ui.cancelButton,SIGNAL(clicked()),this,SLOT(RestoreModules()));
}

void assignDepDialog::checkItem( QTreeWidgetItem * item, int column )
{

}

void assignDepDialog::setTreeStates()
{
	QTreeWidgetItem* root = ui.tests_tree->invisibleRootItem();
	for(int i = 0; i < root->childCount(); i++)
	{
		QTreeWidgetItem* item = root->child(i);
		for(int j = 0; j < item->childCount(); j++)
		{
			item->child(j)->setText(1, cur_modules[item->text(0)][item->child(j)->text(0)]);
		}
	}
}

void assignDepDialog::uncheckStates()
{
	//QTreeWidgetItem* root = ui.tests_tree->invisibleRootItem();
	//if(cur_modules.count()==0)
	//	return;
	//for(int i = 0; i < root->childCount(); i++)
	//{
	//	QTreeWidgetItem* item = root->child(i);
	//	cur_modules.remove(item->text(0));
	//	item->setCheckState(0,Qt::Unchecked);
	//}
}
void assignDepDialog::checkStates()
{
	//QTreeWidgetItem* root = ui.tests_tree->invisibleRootItem();
	//if(cur_modules.count()==0)
	//	return;
	//for(int i = 0; i < root->childCount(); i++)
	//{
	//	QTreeWidgetItem* item = root->child(i);
	//	QStringList tmp_list;
	//	for(int j = 0; j < item->childCount(); j++)
	//		tmp_list.append(item->child(j)->text(0));
	//	cur_modules.insert(item->text(0),tmp_list);
	//	item->setCheckState(0,Qt::Checked);
	//}
}