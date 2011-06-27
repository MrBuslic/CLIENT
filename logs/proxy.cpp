#include "proxy.h"

bool MSortFilterProxyModel::filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const
{
	if(block)
		return false;

	if(!filtrate)
		return true;

	foreach(QString filter, filters)
		if((sourceModel()->data(sourceModel()->index(sourceRow, 0, sourceParent)).toString().contains(filter)))
			return false;
	
	return true;
}

void MSortFilterProxyModel::AddFilter(const QString& fl)
{
	filters.push_back(fl);
	invalidateFilter();
}
void MSortFilterProxyModel::RemoveFilter(const QString& fl)
{
	filters.removeOne(fl);
	invalidateFilter();
}
void MSortFilterProxyModel::EnableFilter(bool enable)
{
	filtrate = enable;
}
void MSortFilterProxyModel::Permit(bool permit)
{
	block = permit;
}
