#pragma once

#include <QStringList>
#include <QSortFilterProxyModel>

class MSortFilterProxyModel : public QSortFilterProxyModel
{
	Q_OBJECT

public:
	MSortFilterProxyModel(QObject* parent = NULL) : QSortFilterProxyModel(parent){}
public slots:
	void AddFilter(const QString& fl);
	void RemoveFilter(const QString& fl);
protected:
     bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const;
private:
	//Список фильтров
	QStringList filters;
};
