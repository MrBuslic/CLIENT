#include "proxy.h"

bool MSortFilterProxyModel::filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const
{

	if(filters.count()==0)
		return true;
	foreach(QString filter, filters)
		if(sourceModel()->data(sourceModel()->index(sourceRow, 0, sourceParent)).toString().contains(filter))
			return true;
	return false;
}

void MSortFilterProxyModel::AddFilter(const QString& fl)
{
	if(fl=="")
		return;
	filters.push_back(fl);
	chf_settings->setValue(fl, true);
	chf_settings->sync();
	invalidateFilter();
}
void MSortFilterProxyModel::RemoveFilter(const QString& fl)
{
	if(fl=="")
		return;
	filters.removeAll(fl);
	chf_settings->remove(fl);
	chf_settings->sync();
	invalidateFilter();
}
