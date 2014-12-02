#include "testOptionsDialog.h"
#include "../AppServer.h"
#include "../additional_thread/itc_object.h"
int QHashToQVariantList(const QHash<QString, QStringList>& m_map, QVariantList& v_list)
{
	try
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
	CATCH_EXCEPTION("QHashToQVariantList()");
	return 0;
}

testOptionsDialog::testOptionsDialog(QWidget *parent, bool _full) 
	: QDialog(parent), ui(this), full(_full),
	et_settings(QApplication::applicationDirPath() + QString("/et_modules.ini"), QSettings::IniFormat),
	dep_settings(QApplication::applicationDirPath() + QString("/dep_modules.ini"), QSettings::IniFormat),
	et_key_name("et")
{
	ui.setUpDialog();
	setStyleSheet("background-image: url();");
	ui.makeTree(ITCObject::Instance().getModulesAsVariantList(), full);
	ui.tests_tree->setItemDelegateForColumn(1, new ComboDelegate(NULL, modules_list, this));
	ui.tests_tree->setItemDelegateForColumn(0, new DevDelegate(this));

	connect(&ITCObject::Instance(), SIGNAL(saveEtalons()),	this, SLOT(saveDevEtalons()));
	connect(ui.uncheckButton,		SIGNAL(clicked()),		this, SLOT(uncheckStates()));
	connect(ui.checkButton,			SIGNAL(clicked()),		this, SLOT(checkStates()));
	connect(ui.cancelButton,		SIGNAL(clicked()),		this, SLOT(RestoreModules()));

	loadDepModules();
	checkStates();

	if(et_settings.allKeys().isEmpty() && 
		instruments::showSimpleMsg("Отсутствие эталонов", "Отсутствет эталон для \
			списка устройств.\nСохранить текущий список как эталонный?")
	  )
		saveDevEtalons();
	else
	{
		QString res = "";
		QVariantList all_modules_list = ITCObject::Instance().getModulesAsVariantList();
		if(!compareDevicesListWithEtalon(all_modules_list, et_settings.value(et_key_name).toList(), res))
		{
			QMessageBox msg(this);
			msg.setIcon(QMessageBox::Information);
			msg.setWindowTitle("Результат сравнения с эталоном"); 
			msg.setText(res);
			msg.addButton("Продолжить", QMessageBox::AcceptRole);
			msg.addButton("Сохранить как новый эталон", QMessageBox::ResetRole);
			msg.addButton("Выход", QMessageBox::RejectRole);
			msg.setFont(instruments::mainFont());

			msg.exec();

			int btn_clicked = msg.buttonRole(msg.clickedButton());

			if(btn_clicked == QMessageBox::ResetRole)
				saveDevEtalons();

			if((btn_clicked == QMessageBox::RejectRole))
				qApp->quit();
		}	
	}
}

void testOptionsDialog::checkItem( QTreeWidgetItem * item, int column )
{
	try
	{
		Trace T(QString("testOptionsDialog::makeNewTable item %1 column %2")
			.arg(item->text(column))
			.arg(column).toStdString());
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
					cur_opt_modules[root->text(0)].removeAll(item->text(0));
				else
					if(!cur_opt_modules[root->text(0)].contains(item->text(0)))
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
	CATCH_EXCEPTION("testOptionsDialog::checkItem()");
}

void testOptionsDialog::depChanged(QString _module, QString _device, QString _option, bool added)
{
	try
	{
		Trace T(QString("testOptionsDialog::depChanged _module %1 _device %2 _option %3 added %4")
			.arg(_module).arg(_device).arg(_option).arg(added).toStdString());
		QTreeWidgetItem* root = ui.tests_tree->invisibleRootItem();
		QStringList option_items = _option.split(",", QString::SkipEmptyParts);
		for (QStringList::iterator option_itr = option_items.begin(); option_itr != option_items.end();++option_itr)
		{
			for(int i = 0; i < root->childCount(); i++)
			{
				QTreeWidgetItem* item = root->child(i);
				bool mod_flag = (item->text(0) == *option_itr);
				int active_items = item->childCount();
				for(int j = 0; j < item->childCount(); ++j)
				{
					QTreeWidgetItem* child_item = item->child(j);
					if (mod_flag||(child_item->text(0) == *option_itr))
					{
						DEVICE_LIST::iterator dev_itr = modules_list[item->text(0)].device_list.find(child_item->text(0));
						if (added)
						{
							dev_itr->still_wanted_list.removeOne(_module);
							if(dev_itr->still_wanted_list.isEmpty())
							{
								item->setDisabled(false);
								child_item->setDisabled(false);
							}
						}
						else
						{
							if(dev_itr->wanted_list.contains(_module))
							{
								if(dev_itr->still_wanted_list.isEmpty())
								{
									child_item->setDisabled(true);
									--active_items;
									if (full)
										child_item->setCheckState(0, Qt::Unchecked);
								}
								dev_itr->still_wanted_list.push_back(_module);
							}
						}
					}
					else
						if(item->child(j)->isDisabled())
							--active_items;
				}
				if(!active_items)
					item->setDisabled(true);
			}
		}
		if (added)
			modules_list[_module].assigned_modules[_device] = _option;
		else
			modules_list[_module].assigned_modules.remove(_device);
	}
	CATCH_EXCEPTION("testOptionsDialog::depChanged()");
}

void testOptionsDialog::loadDepModules()
{
	try
	{
		Trace T("testOptionsDialog::loadDepModules");
		QStringList keys_list = dep_settings.allKeys();

		for (MODULE_LIST::iterator itr = modules_list.begin(); itr!= modules_list.end(); itr++)
		{
			if(keys_list.contains(itr.key()))
			{
				QHash <QString, QString> tmp_hash;
				QVariantListToQHash(dep_settings.value(itr.key()).toList(), tmp_hash);
				itr.value().tmp_assigned_modules = QHash<QString, QString>();
				for (DEVICE_LIST::iterator dev_itr = itr.value().device_list.begin(); dev_itr != itr.value().device_list.end(); dev_itr++)
					if(tmp_hash.keys().contains(dev_itr->dev_name)&&itr.value().ini_dep_list.contains(tmp_hash[dev_itr->dev_name]))
						itr.value().tmp_assigned_modules[dev_itr->dev_name] = tmp_hash[dev_itr->dev_name];


				itr.value().assigned_modules = itr.value().tmp_assigned_modules;
			}
		}
		setTreeStates();
	}
	CATCH_EXCEPTION("testOptionsDialog::loadDepModules()");
/*
	QTreeWidgetItem* root = ui.tests_tree->invisibleRootItem();
	for(int i = 0; i < root->childCount(); i++)
	{
		QTreeWidgetItem* item = root->child(i);
		if(keys_list.contains(item->text(0)))
		{
			QHash <QString, QString> tmp_hash;
			QVariantListToQHash(dep_settings.value(item->text(0)).toList(), tmp_hash);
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
	*/
}

void testOptionsDialog::setTreeStates()
{
	try
	{
		Trace T("testOptionsDialog::setTreeStates");
		QTreeWidgetItem* root = ui.tests_tree->invisibleRootItem();
		for(int i = 0; i < root->childCount(); i++)
		{
			QTreeWidgetItem* item = root->child(i);
			if(modules_list.find(item->text(0)) != modules_list.end())
				for(int j = 0; j < item->childCount(); j++)
				{
					if(modules_list[item->text(0)].assigned_modules.find(item->child(j)->text(0)) != modules_list[item->text(0)].assigned_modules.end())
					{
						item->child(j)->setText(1, modules_list[item->text(0)].assigned_modules[item->child(j)->text(0)]);
						modules_list[item->text(0)].dep_list.removeOne(modules_list[item->text(0)].assigned_modules[item->child(j)->text(0)]);
						depChanged(item->text(0), item->child(j)->text(0), modules_list[item->text(0)].assigned_modules[item->child(j)->text(0)], true);
					}
					else
						if(!modules_list[item->text(0)].ini_dep_list.isEmpty())
						{
							item->child(j)->setText(1, "Не задано");
						}
				}
			if(full)
			{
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
	}
	CATCH_EXCEPTION("testOptionsDialog::setTreeStates()");
}

void testOptionsDialog::uncheckStates()
{
	try
	{
		Trace T("testOptionsDialog::uncheckStates");
		if (full)
		{
			QTreeWidgetItem* root = ui.tests_tree->invisibleRootItem();
			if(cur_opt_modules.count())
			{
				cur_opt_modules.clear();
				for(int i = 0; i < root->childCount(); ++i)
				{
					QTreeWidgetItem* item = root->child(i);
					for(int j = 0; j < item->childCount(); ++j)
						item->setCheckState(0, Qt::Unchecked);
				}
			}
		}
	}
	CATCH_EXCEPTION("testOptionsDialog::uncheckStates()");
}
void testOptionsDialog::checkStates()
{
	try
	{
		Trace T("testOptionsDialog::checkStates");
		if (full)
		{
			cur_opt_modules.clear();
			QTreeWidgetItem* root = ui.tests_tree->invisibleRootItem();
			for(int i = 0; i < root->childCount(); ++i)
			{
				QTreeWidgetItem* item = root->child(i);
				if (!item->isDisabled())
				{
					for(int j = 0; j < item->childCount(); ++j)
						if(!cur_opt_modules[item->text(0)].contains(item->child(j)->text(0)))
							cur_opt_modules[item->text(0)].push_back(item->child(j)->text(0));

					item->setCheckState(0, Qt::Checked);
				}
			}
		}
	}
	CATCH_EXCEPTION("testOptionsDialog::checkStates()");
}


bool testOptionsDialog::compareDevicesListWithEtalon(QVariantList vals, QVariantList etalons, QString& result)
{
	QStringList v_mod_list;
	foreach(const QVariant& val, vals)
		v_mod_list << val.toList().first().toString();

	foreach(const QVariant& et_val, etalons)
	{
		QVariantList& et_m_list = et_val.toList();
		QString mod_name = et_m_list.first().toString();
		
		int ind = v_mod_list.indexOf(mod_name);
		if(ind == -1)
		{
			result += QString("\nОтсутcтвует модуль %1").arg(mod_name);
			continue;
		}
		v_mod_list.removeAt(ind);

		QVariantList& v_m_list = vals.takeAt(ind).toList();

		if(et_m_list.count() <= 1)
			continue;
		
		QVariantList& et_devices_list = et_m_list.at(1).toList();

		if(v_m_list.count() <= 1)
		{
			result += QString("\nОтсутcтвуют устройства для модуля %1").arg(mod_name);
			continue;
		}

		QStringList v_dev_list;
		foreach(const QVariant& val, v_m_list.at(1).toList())
			v_dev_list << val.toList().first().toString();

		foreach(const QVariant& et_dev_val, et_devices_list)
		{
			
			QString dev_name = et_dev_val.toList().first().toString();
			
			int ind = v_dev_list.indexOf(dev_name);
			if(ind == -1)
			{
				result += QString("\nОтсутcтвует устройство %1 в модуле %2").arg(dev_name).arg(mod_name);
				continue;
			}
			v_dev_list.removeAt(ind);
		}
		
		foreach(const QString& tmp_val, v_dev_list)
			result += QString("\nНовое устройство %1 в модуле %2").arg(tmp_val).arg(mod_name);
	}
	
	foreach(const QString& tmp_val, v_mod_list)
			result += QString("\nНовый модуль %1").arg(tmp_val);
	
	return result.isEmpty();
}


void testOptionsDialog::saveDevEtalons()
{
	et_settings.clear();
	et_settings.setValue(et_key_name, ITCObject::Instance().getModulesAsVariantList());
	et_settings.sync();
}