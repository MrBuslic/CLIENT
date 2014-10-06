#include "MKPA_state.h"
#include "logs/logs_model.h"
#include "additional_thread/itc_object.h"
void MKPA_state::defaultData()
{
	try
	{
		Trace T("MKPA_state::defaultData");
		bkupi_devices_model.setColumnCount(2);
		/*SetMKPAModuleState("ТБВ",		"00:00:00");
		SetMKPAModuleState("UTC", "0000.00.00 00:00:00");*/
		SetMKPAModuleState("БКУПИ",		"НЕ ОПРЕДЕЛЕНО");
		SetMKPAModuleState("МКО/МКО-0", "НЕ ОПРЕДЕЛЕНО");
		SetMKPAModuleState("МКО/МКО-1", "НЕ ОПРЕДЕЛЕНО");
		SetMKPAModuleState("КПА2 АСН-Е", "СОЕД. РАЗОРВАНО");
		SetMKPAModuleState("КПРД",		"НЕ ОПРЕДЕЛЕНО");
	}
	CATCH_EXCEPTION("MKPA_state::defaultData()");
}

QStandardItem* MKPA_state::findChild(QStandardItem *parent, QString text)
{
	try
	{
		Trace T(QString("MKPA_state::findChild parent %1 text %2").arg(parent->text()).arg(text).toStdString());
		T << "Start with " << text.toStdString() << std::endl;
		for(int i = 0, end = parent->rowCount(); i < end; ++i)
		{
			if(parent->child(i, 0)->text() == text)
				return parent->child(i, 0);
		}
	}
	CATCH_EXCEPTION("MKPA_state::findChild()");
    return NULL;
}

void MKPA_state::addDevice(QStandardItem *parent, QStringList keys_list, QString status, QString state_code)
{
	try
	{
		Trace T(QString("MKPA_state::addDevice parent %1 keys_list %2 status %3 state_code %4")
			.arg(parent->text()).arg(keys_list.join(", ")).arg(status).arg(state_code).toStdString());
		T << "Start with " << keys_list.join(",").toStdString() << " " << status.toStdString() << std::endl;
		QString tmp_str = keys_list.takeFirst();
		QStandardItem* tmp_item = findChild(parent,tmp_str);
		int rows = parent->rowCount();
		T << "children" << rows << std::endl;
		if (status.contains("БКУПИ"))
			ITCObject::Instance().set_bkupi_on(state_code.contains("ВКЛЮЧЕНО"));
		if((keys_list.count() == 0) && (tmp_item != NULL))
		{
			parent->child(tmp_item->row(), 1)->setText(status);
			parent->child(tmp_item->row(), 1)->setToolTip(status);
			parent->setData(state_code, Qt::UserRole + 1);
			return;
		}

		if(tmp_item == NULL)
		{
			T << "new child" << std::endl;
			tmp_item = new QStandardItem(tmp_str);
			tmp_item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
			tmp_item->setData(false, Qt::UserRole);
			parent->setChild(rows, 0, tmp_item);
			if (!keys_list.isEmpty())
			{
				QStandardItem* tmp_right_item = new QStandardItem();
				tmp_right_item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
				tmp_right_item->setData(false, Qt::UserRole);
				parent->setChild(rows, 1, tmp_right_item);
			}
			if(keys_list.count() == 0)
				tmp_item->setData(state_code, Qt::UserRole + 1);
		}

		if(!keys_list.count())
		{
			T << "create item" << std::endl;
			QStandardItem* status_item = new QStandardItem(status);
			status_item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
			status_item->setToolTip(status);
			status_item->setData(false, Qt::UserRole);
			parent->setChild(rows, 1, status_item);
		}
		else
			addDevice(tmp_item, keys_list, status, state_code);
	}
	CATCH_EXCEPTION("MKPA_state::addDevice()");
}
void MKPA_state::clearDevice(QStandardItem *parent, QStringList keys_list)
{
	try
	{
		Trace T(QString("MKPA_state::clearDevice parent %1 keys_list %2").arg(parent->text()).arg(keys_list.join(", ")).toStdString());
		T << "Start with " << keys_list.join(",").toStdString() << std::endl;
		QString tmp_str = keys_list.takeFirst();
		QStandardItem* tmp_item = findChild(parent,tmp_str);

		if((keys_list.count() == 0) && (tmp_item != NULL))
		{
			int rows = parent->child(tmp_item->row(), 0)->rowCount();
			return parent->child(tmp_item->row(), 0)->removeRows(0, rows);
		}

		if(tmp_item == NULL)
			return;

		if(!keys_list.isEmpty())
			clearDevice(tmp_item, keys_list);
	}
	CATCH_EXCEPTION("MKPA_state::clearDevice()");
}

QString MKPA_state::getStates()
{
	try
	{
		Trace T("MKPA_state::getStates");
		T << "Start" << std::endl;
		QString ret_str = getModuleStatesStr(mkpa_devices_model.invisibleRootItem(), "");
		ret_str.chop(1);
		//ret_str += getModuleStatesStr(bkupi_devices_model.invisibleRootItem(), "", true);
		ret_str += "+";
		for(int i = 0, end = bkupi_devices_model.rowCount(); i < end; ++i)
		{
			QStandardItem* item = bkupi_devices_model.item(i, 0);
			ret_str +=  QString("%1|").arg(item->data(Qt::UserRole + 1).toString());
		}
		ret_str.chop(1);
		return ret_str;
	}
	CATCH_EXCEPTION("MKPA_state::getStates()");
	return "";
}

QString MKPA_state::getModuleStatesStr(QStandardItem* item, QString text)
{
	try
	{
		Trace T(QString("MKPA_state::getModuleStatesStr item %1 text %2").arg(item->text()).arg(text).toStdString());
		T << "Start with " << text.toStdString() << std::endl;
		QString ret_str = "";
		for(int i = 0, end = item->rowCount(); i < end; ++i)
		{
			QStandardItem* tmp_item = item->child(i, 0);

			QString tmp_str = tmp_item->text();
			QString child_text = text.isEmpty() ? tmp_str : QString("%1/%2").arg(text).arg(tmp_str);

			ret_str += (!tmp_item->hasChildren()) ? QString("%1=%2|").arg(child_text).arg(item->child(i, 1)->text())
												  : getModuleStatesStr(tmp_item, child_text);
		}
		return ret_str;
	}
	CATCH_EXCEPTION("MKPA_state::getModuleStatesStr()");
	return "";
}

void MKPA_state::SetBKUPIModuleState(const QString& device, const QString& state, QString state_code)
{
	try
	{
		if(dev_state_map.contains(device) && (dev_state_map.value(device) == state))
			return;

		dev_state_map.insert(device, state);
		Trace T(QString("MKPA_state::SetBKUPIModuleState device %1 state %2 state_code %3").arg(device).arg(state).arg(state_code).toStdString());
		T << "Start with " << device.toStdString() << " " << state.toStdString() << std::endl;
		QStringList devices_arr = device.split("/");

		QMetaObject::invokeMethod(&bkupi_devices_model, "layoutAboutToBeChanged");
		addDevice(bkupi_devices_model.invisibleRootItem(), devices_arr, state, state_code);
		QMetaObject::invokeMethod(&bkupi_devices_model, "layoutChanged");
		QStandardItem* item = findChild(bkupi_devices_model.invisibleRootItem(), devices_arr.first());
		if(item)
			emit needExpand(item->index());
	}
	CATCH_EXCEPTION("MKPA_state::SetModuleState()");
}

bool MKPA_state::SetMKPAModuleState(const QString& device, const QString& state)
{
	try
	{
		if(dev_state_map.contains(device) && (dev_state_map.value(device) == state))
			return false;//состояние устройства не изменилось

		dev_state_map.insert(device, state);
		Trace T(QString("MKPA_state::SetMKPAModuleState device %1 state %2").arg(device).arg(state).toStdString());
		T << "Start with " << device.toStdString() << " " << state.toStdString() << std::endl;
		QStringList devices = device.split(";");
		foreach(QString dev, devices)
			addDevice(mkpa_devices_model.invisibleRootItem(), dev.split("/"), state);

		return true;
	}
	CATCH_EXCEPTION("MKPA_state::SetMKPAModuleState()");
	return false;
}

void MKPA_state::ClearBKUPIDevicesModuleState(const QString& device)
{
	try
	{
		Trace T(QString("MKPA_state::ClearBKUPIDevicesModuleState device %1").arg(device).toStdString());
		T << "Start with " << device.toStdString() << std::endl;
		QMetaObject::invokeMethod(&bkupi_devices_model, "layoutAboutToBeChanged");
		clearDevice(bkupi_devices_model.invisibleRootItem(), device.split("/"));
		QMetaObject::invokeMethod(&bkupi_devices_model, "layoutChanged");
	}
	CATCH_EXCEPTION("MKPA_state::ClearModuleState()");
}

QStandardItemModel* MKPA_state::getMKPADevicesModel()
{
	Trace T("MKPA_state::getMKPADevicesModel");
	T << "Start " << std::endl;
	return &mkpa_devices_model;
}

QStandardItemModel* MKPA_state::getBKUPIDevicesModel()
{
	Trace T("MKPA_state::getBKUPIDevicesModel");
	T << "Start " << std::endl;
	return &bkupi_devices_model;
}

void MKPA_state::setIbepState(const double& U, const double& I, const double& P, const int& Rmin, const int& Rmax)
{

	ibep_state = QString("U - %1;I - %2;P - %3;Rmin - %4;Rmax - %5").arg(U).arg(I).arg(P).arg(Rmin).arg(Rmax);
}

QString MKPA_state::getIbepState()
{
	return ibep_state;
}

