#include "FilterText.hpp"
#include "proxy.h"
#include "../logs/logs_model.h"

MSortFilterProxyModel::MSortFilterProxyModel(QObject* parent) : QSortFilterProxyModel(parent)
{
	ft = std::auto_ptr<FilterText>(new FilterText());
}

MSortFilterProxyModel::~MSortFilterProxyModel()
{
}

bool MSortFilterProxyModel::filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const
{
	try
	{
		/*int inc_count = inc_filters.count();
		int exc_count = exc_filters.count();
		if(!inc_count && !exc_count)
			return true;

		if(sourceModel()->rowCount() < sourceRow + 1)
			return false;

		QString text = sourceModel()->data(sourceModel()->index(sourceRow, 0, sourceParent)).toString();
	
		bool inc_filter_result = !inc_count;

		foreach(const QString& filter, inc_filters)
			if(text.contains(filter))
			{
				inc_filter_result = true;
				break;
			}

		bool exc_filter_result = true;
		foreach(const QString& filter, exc_filters)
			if(text.contains(filter))
			{
				inc_filter_result = false;
				break;
			}
		return (inc_filter_result && exc_filter_result);*/
		if(sourceModel()->rowCount() < sourceRow + 1)
			return false;
		QString text = sourceModel()->data(sourceModel()->index(sourceRow, 0, sourceParent)).toString();
		static QTextCodec* codec = QTextCodec::codecForName("CP1251");
		return !ft.get()->operator()(codec->fromUnicode(text).data());
	}
	CATCH_EXCEPTION("MSortFilterProxyModel::filterAcceptsRow()");
	return false;
}
bool MSortFilterProxyModel::addFilter(const QString& fl, bool state)
{
	try
	{
		/*if(removeFilter(fl, state))
		{*/
			//state ? inc_filters.push_back(fl) : exc_filters.push_back(fl);
			static QTextCodec* codec = QTextCodec::codecForName("CP1251");
			state ? ft->addIncludeFilter(codec->fromUnicode(fl).data()) : ft->addExcludeFilter(codec->fromUnicode(fl).data());
			invalidateFilter();
			return true;
		//}
	}
	CATCH_EXCEPTION("MSortFilterProxyModel::addFilter()");
	return false;
}

bool MSortFilterProxyModel::removeFilter(const QString& fl, bool state)
{
	try
	{
		if(!fl.isEmpty())
		{
			static QTextCodec* codec = QTextCodec::codecForName("CP1251");
			state ? ft->removeIncludeFilter(codec->fromUnicode(fl).data()) : ft->removeExcludeFilter(codec->fromUnicode(fl).data());
			//state ? inc_filters.removeAll(fl) : exc_filters.removeAll(fl);
			invalidateFilter();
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
		QVariant val = sourceModel()->data(sourceModel()->index(sourceRow, 0, sourceParent));
		QDateTime itemDT = val.toDateTime();
		return ((startDT < itemDT) && (itemDT < endDT) && filterRegExp().exactMatch(val.toString()));
	}
	CATCH_EXCEPTION("ProtSortFilterProxyModel::filterAcceptsRow()");
	return false;
}
void ProtSortFilterProxyModel::setDT(QDateTime startDateTime,QDateTime endDateTime)
{
	startDT = startDateTime;
	endDT = endDateTime;
	invalidateFilter();
}