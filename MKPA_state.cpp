#include "MKPA_state.h"

/*int MKPA_state::rowCount(const QModelIndex& parent) const
{
	return modules.count();
}

int MKPA_state::columnCount(const QModelIndex& parent) const
{
	return 2;
}
void MKPA_state::defaultData()
{
	modules["БКУПИ"] = "НЕ ОПРЕДЕЛЕНО";
	modules["МКО-0"] = "НЕ ОПРЕДЕЛЕНО";
	modules["МКО-1"] = "НЕ ОПРЕДЕЛЕНО";
	modules["АСН-Е"] = "СОЕД. РАЗОРВАНО";
	modules["КПРД"] = "НЕ ОПРЕДЕЛЕНО";
	modules["КПРМ"] = "НЕ ОПРЕДЕЛЕНО";
	reset();
}

QVariant MKPA_state::data(const QModelIndex& index, int role) const
{
	if(!index.isValid())
		return QVariant();

	switch(role)
	{
		case Qt::DisplayRole :
		{
			DEV_MAP::const_iterator itr = modules.begin() + index.row();

			switch(index.column())
			{
				case 0:
					return itr.key();
				case 1:
					return itr.value();
				default:
					throw std::exception("Обращение к неизвестному полю");
			}
		}
		break;
	}
	return QVariant();
}

QVariant MKPA_state::headerData(int section, Qt::Orientation orient, int role) const
{
	if(role != Qt::DisplayRole)
		return QVariant();

	static const char* header[] = {" Устройство", "Состояние"};

	return header[section];
}*/
void MKPA_state::defaultData()
{
	SetModuleState("БКУПИ"		,"НЕ ОПРЕДЕЛЕНО"	);
	SetModuleState("МКО/МКО-0"	,"НЕ ОПРЕДЕЛЕНО"	);
	SetModuleState("МКО/МКО-1"	,"НЕ ОПРЕДЕЛЕНО"	);
	SetModuleState("АСН-Е"		,"СОЕД. РАЗОРВАНО"	);
	SetModuleState("КПРД"		,"НЕ ОПРЕДЕЛЕНО"	);
	SetModuleState("КПРМ"		,"НЕ ОПРЕДЕЛЕНО"	);
	
	reset();
}
QStandardItem* MKPA_state::findChild(QStandardItem *parent, QString text)
{
    for(int i=0;i<parent->rowCount();i++)
    {
        if(parent->child(i,0)->text() == text)
            return parent->child(i,0);
    }
    return NULL;
}

void MKPA_state::addDevice(QStandardItem *parent, QStringList keys_list, QString status)
{
    QString tmp_str = keys_list.takeFirst();
    QStandardItem* tmp_item = findChild(parent,tmp_str);
    int rows = parent->rowCount();
	if((keys_list.count() == 0) && (tmp_item != NULL))
		return parent->child(tmp_item->row(),1)->setText(status);
    if(tmp_item == NULL)
    {
        tmp_item = new QStandardItem(tmp_str);
        tmp_item->setFlags(Qt::ItemIsEnabled|Qt::ItemIsSelectable);
        parent->setChild(rows,0,tmp_item);
    }
    if(keys_list.count() == 0)
    {
        QStandardItem* status_item = new QStandardItem(status);
        status_item->setFlags(Qt::ItemIsEnabled|Qt::ItemIsSelectable);
        parent->setChild(rows,1,status_item);
    }
    else
       addDevice(tmp_item,keys_list,status);
}
QString MKPA_state::getStates()
{
	QString ret_str = getModuleStatesStr(invisibleRootItem(),"");
	ret_str.chop(1);
	return ret_str;
}
QString MKPA_state::getModuleStatesStr(QStandardItem* item,QString text)
{
	QString ret_str = "";
	for(int i=0;i<item->rowCount();i++)
    {
		QStandardItem* tmp_item = item->child(i,0);

		QString tmp_str = tmp_item->text();
		QString child_text = text.isEmpty() ? tmp_str : QString("%1/%2").arg(text).arg(tmp_str);
		if(!tmp_item->hasChildren())
			ret_str+=QString("%1=%2|").arg(child_text).arg(item->child(i,1)->text());
		else
			ret_str += getModuleStatesStr(tmp_item, child_text);
    }
	return ret_str;
}
void MKPA_state::SetModuleState(const QString& device, const QString& state)
{
    addDevice(invisibleRootItem(),device.split("/"),state);
	reset();
}