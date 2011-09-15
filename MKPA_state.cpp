#include "MKPA_state.h"

int MKPA_state::rowCount(const QModelIndex& parent) const
{
	return modules.count();
}

int MKPA_state::columnCount(const QModelIndex& parent) const
{
	return 2;
}
void MKPA_state::defaultData()
{
	modules["айсох"] = "ме нопедекемн";
	modules["лйн-0"] = "ме нопедекемн";
	modules["лйн-1"] = "ме нопедекемн";
	modules["юям-е"] = "янед. пюгнпбюмн";
	modules["йопд"] = "ме нопедекемн";
	modules["йопл"] = "ме нопедекемн";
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
					throw std::exception("нАПЮЫЕМХЕ Й МЕХГБЕЯРМНЛС ОНКЧ");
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

	static const char* header[] = {" сЯРПНИЯРБН", "яНЯРНЪМХЕ"};

	return header[section];
}
