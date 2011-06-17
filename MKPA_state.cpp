#include "MKPA_state.h"

int MKPA_state::rowCount(const QModelIndex& parent) const
{
	return modules.count();
}

int MKPA_state::columnCount(const QModelIndex& parent) const
{
	return 3;
}

QVariant MKPA_state::data(const QModelIndex& index, int role) const
{
	if(!index.isValid())
		return QVariant();

	switch(role)
	{
		case Qt::DisplayRole :
		{
			DEV_MAP::const_iterator itr = modules.begin();
			itr += index.row();

			switch(index.column())
			{
				case 0:
					return Loki::Field<0>(*itr);
				case 1:
					return Loki::Field<1>(*itr);
				case 2:
					return Loki::Field<2>(*itr);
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

	static const char* header[] = {"Модуль", " Устройство", "Сосотояние"};

	return header[section];
}
