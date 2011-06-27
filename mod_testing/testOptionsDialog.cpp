#include "testOptionsDialog.h"
#include "../AppServer.h"

int QMapToQVariantList(const QMap<QString, QStringList>& m_map, QVariantList& v_list)
{
	int count = 0;
	v_list.clear();
	for(QMap<QString, QStringList>::iterator itr = m_map.begin(); itr != m_map.end(); itr++)
	{
		QVariantList m_list;
		m_list.append(itr.key());

		count += itr.value().count();
		m_list.append(itr.value());

		v_list.push_back(m_list);
	}
	return count;
}

testOptionsDialog::testOptionsDialog(QWidget *parent) : QDialog(parent), ui(this)
{
	ui.setUpDialog();
	buildTree();
}
void testOptionsDialog::buildTree()
{
	//AppServer& srv = TheServer::Instance();

	ui.makeTree(TheServer::Instance().Modules());
}

void testOptionsDialog::checkItem( QTreeWidgetItem * item, int column )
{
	QTreeWidgetItem *root = item->parent();

	if(root)//Если девайс
	{
		if(item->checkState(0) == Qt::Unchecked)
			cur_modules[root->text(0)].removeOne(item->text(0));
		else
			cur_modules[root->text(0)].append(item->text(0));
	}
	else
	{
		if(item->checkState(0) == Qt::Unchecked)
			cur_modules.remove(item->text(0));
	}
}

void testOptionsDialog::setTreeStates()
{
	QTreeWidgetItem* root = ui.tests_tree->invisibleRootItem();

	for(int i = 0; i < root->childCount(); i++)
	{
		QTreeWidgetItem* item = root->child(i);
		if(cur_modules.find(item->text(0)) != cur_modules.end())
		{
			for(int j = 0; j < item->childCount(); j++)
			{
				if(cur_modules[item->text(0)].contains(item->child(j)->text(0)))
					item->child(j)->setCheckState(0, Qt::Checked);
				else
					item->child(j)->setCheckState(0, Qt::Unchecked);
			}
		}
		else
			item->setCheckState(0, Qt::Unchecked);
	}
}