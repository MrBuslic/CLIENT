#include "testOptionsDialog.h"
#include "../AppServer.h"
#include "../additional_thread/execThread.h"
int QHashToQVariantList(const QHash<QString, QStringList>& m_map, QVariantList& v_list)
{
	int count = 0;
	v_list.clear();
	for(QHash<QString, QStringList>::const_iterator itr = m_map.begin(); itr != m_map.end(); itr++)
	{
		QVariantList m_list;
		m_list.append(itr.key());

		count += itr.value().count();
		m_list.append(itr.value());

		v_list.push_back(m_list);
	}
	return count;
}

testOptionsDialog::testOptionsDialog(QWidget *parent, int _full) : QDialog(parent), ui(this), full(_full)
{
	ui.setUpDialog();
	setStyleSheet("background-image: url();");
	ui.makeTree(ITCObject::Instance().getModules(), full);
	ComboDelegate* tmp_combo_delegate = new ComboDelegate(NULL, cur_list, cur_dep_modules, this);
	ui.tests_tree->setItemDelegateForColumn(1, tmp_combo_delegate);
	ui.tests_tree->setItemDelegateForColumn(0, new DevDelegate);
	connect(ui.uncheckButton,SIGNAL(clicked()),this,SLOT(uncheckStates()));
	connect(ui.checkButton,SIGNAL(clicked()),this,SLOT(checkStates()));
	connect(ui.cancelButton,SIGNAL(clicked()),this,SLOT(RestoreModules()));

	dep_settings = new QSettings(QApplication::applicationDirPath()+QString("/dep_modules.ini"), QSettings::IniFormat, this);

	loadDepModules();
	checkStates();
}

void testOptionsDialog::checkItem( QTreeWidgetItem * item, int column )
{
	if(full&&!column)
	{
		QTreeWidgetItem *root = item->parent();

		if(root)//Если девайс
		{
			if (item->isDisabled())
			{
				item->setCheckState(0,Qt::Unchecked);
			}
			if(item->checkState(0) == Qt::Unchecked)
				cur_opt_modules[root->text(0)].removeOne(item->text(0));
			else
				cur_opt_modules[root->text(0)].append(item->text(0));
		}
		else
		{
			if(item->checkState(0) == Qt::Unchecked)
				cur_opt_modules.remove(item->text(0));

			for(int i = 0; i < item->childCount(); i++)
			{
				QTreeWidgetItem* child_item = item->child(i);
				if (child_item->isDisabled())
				{
					child_item->setCheckState(0,Qt::Unchecked);
				}
			}
		}
	}
}

void testOptionsDialog::loadDepModules()
{
	QStringList keys_list = dep_settings->allKeys();
	QTreeWidgetItem* root = ui.tests_tree->invisibleRootItem();
	for(int i = 0; i < root->childCount(); i++)
	{
		QTreeWidgetItem* item = root->child(i);
		if(keys_list.contains(item->text(0)))
		{
			QHash <QString, QString> tmp_hash;
			QVariantListToQHash(dep_settings->value(item->text(0)).toList(), tmp_hash);
			for(int j = 0; j < item->childCount(); j++)
			{
				if((tmp_hash.find(item->child(j)->text(0)) != tmp_hash.end())&&cur_list.value(item->text(0)).contains(tmp_hash.value(item->child(j)->text(0))))
				{
					QString dep_module = tmp_hash.value(item->child(j)->text(0));
					cur_dep_modules[item->text(0)][item->child(j)->text(0)] = dep_module;
					if (dep_module.compare("Не задано"))
					{
						cur_list[item->text(0)].removeOne(dep_module);
						switchInactive(dep_module, false);
					}
//					cur_list.value(item->text(0).remove(tmp_hash.value(item->child(j)->text(0))));
					item->child(j)->setText(1, tmp_hash.value(item->child(j)->text(0)));
				}
			}
		}
	}

	tmp_dep_modules = cur_dep_modules;
	tmp_list = cur_list;
}

void testOptionsDialog::setTreeStates()
{
	QTreeWidgetItem* root = ui.tests_tree->invisibleRootItem();
	for(int i = 0; i < root->childCount(); i++)
	{
		QTreeWidgetItem* item = root->child(i);
		if(cur_dep_modules.find(item->text(0)) != cur_dep_modules.end())
			for(int j = 0; j < item->childCount(); j++)
			{
				item->child(j)->setText(1, cur_dep_modules[item->text(0)][item->child(j)->text(0)]);
				switchInactive(cur_dep_modules[item->text(0)][item->child(j)->text(0)], false);
			}
		if(full)
			if(cur_opt_modules.find(item->text(0)) != cur_opt_modules.end())
			{
				for(int j = 0; j < item->childCount(); j++)
				{
					if(cur_opt_modules[item->text(0)].contains(item->child(j)->text(0)))
						item->child(j)->setCheckState(0, Qt::Checked);
					else
						item->child(j)->setCheckState(0, Qt::Unchecked);
				}
			}
			else 
				item->setCheckState(0, Qt::Unchecked);
	}
}

void testOptionsDialog::uncheckStates()
{
	if (full)
	{
		QTreeWidgetItem* root = ui.tests_tree->invisibleRootItem();
		if(cur_opt_modules.count()==0)
			return;
		for(int i = 0; i < root->childCount(); i++)
		{
			QTreeWidgetItem* item = root->child(i);
			cur_opt_modules.remove(item->text(0));
			item->setCheckState(0,Qt::Unchecked);
		}
	}
}
void testOptionsDialog::checkStates()
{
	if (full)
	{
		QTreeWidgetItem* root = ui.tests_tree->invisibleRootItem();
		//if(cur_opt_modules.count()==0)
		//	return;
		for(int i = 0; i < root->childCount(); i++)
		{
			QTreeWidgetItem* item = root->child(i);
			if (!item->isDisabled())
			{
				//for(int j = 0; j < item->childCount(); j++)
				//	item->child(j)->setCheckState(0,Qt::Checked);
				item->setCheckState(0,Qt::Checked);
			}
		}
	}
}