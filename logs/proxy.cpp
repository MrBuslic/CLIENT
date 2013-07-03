#include "FilterText.hpp"
#include "proxy.h"
#include "../logs/logs_model.h"

FilterObj::FilterObj(QObject* parent) : QObject(parent)
{

}

bool FilterObj::checkText(const QString& text)
{
	Trace T(QString("FilterObj::checkText text %1").arg(text).toStdString());
	int inc_count = inc_filters.count(), exc_count = exc_filters.count();

	if(!inc_count && !exc_count)
		return true;
	
	bool inc_filter_result = !inc_count;

	foreach(const QString& filter, inc_filters)
		if(text.contains(filter, Qt::CaseInsensitive))
		{
			inc_filter_result = true;
			break;
		}

	bool exc_filter_result = true;
	foreach(const QString& filter, exc_filters)
		if(text.contains(filter, Qt::CaseInsensitive))
		{
			inc_filter_result = false;
			break;
		}
	return (inc_filter_result && exc_filter_result);
}

bool FilterObj::addFilter(const QString& fl, bool state)
{
	try
	{
		Trace T(QString("FilterObj::addFilter fl %1 state %2").arg(fl).arg(state).toStdString());
		bool is_contains = state ? inc_filters.contains(fl) : exc_filters.contains(fl);
		if(is_contains)
			return false;
		T << "Start with " << fl.toStdString() << " " << (state ? "true" : "false") << std::endl;
		state ? inc_filters.push_back(fl) : exc_filters.push_back(fl);
		emit filtersChanged();
		return true;
	}
	CATCH_EXCEPTION("MSortFilterProxyModel::addFilter()");
	return false;
}

bool FilterObj::removeFilter(const QString& fl, bool state)
{
	try
	{
		Trace T(QString("FilterObj::removeFilter fl %1 state %2").arg(fl).arg(state).toStdString());
		T << "Start with " << fl.toStdString() << " " << (state ? "true" : "false") << std::endl;
		if(!fl.isEmpty())
		{
			state ? inc_filters.removeOne(fl) : exc_filters.removeOne(fl);
			emit filtersChanged();
			return true;
		}
	}
	CATCH_EXCEPTION("MSortFilterProxyModel::removeFilter()");
	return false;
}

bool ProtSortFilterProxyModel::filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const
{
	try
	{
		Trace T(QString("ProtSortFilterProxyModel::filterAcceptsRow sourceRow %1 sourceParent_row %2")
			.arg(sourceRow).arg(sourceParent.row()).toStdString());
		T << "Start with " << sourceRow << std::endl;
		QVariant val = sourceModel()->data(sourceModel()->index(sourceRow, 0, sourceParent));
		QDateTime itemDT = val.toDateTime();
		return ((startDT < itemDT) && (itemDT < endDT) && filterRegExp().exactMatch(val.toString()));
	}
	CATCH_EXCEPTION("ProtSortFilterProxyModel::filterAcceptsRow()");
	return false;
}

void ProtSortFilterProxyModel::setDT(QDateTime startDateTime,QDateTime endDateTime)
{
	try
	{
		Trace T("ProtSortFilterProxyModel::setDT");
		startDT = startDateTime;
		endDT = endDateTime;
		invalidateFilter();
	}
	CATCH_EXCEPTION("ProtSortFilterProxyModel::setDT()");
}