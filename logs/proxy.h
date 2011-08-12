#pragma once

#include <QStringList>
#include <QSortFilterProxyModel>

class MSortFilterProxyModel : public QSortFilterProxyModel
{
	Q_OBJECT

public:
	MSortFilterProxyModel(QObject* parent = NULL) : QSortFilterProxyModel(parent), block(false), filtrate(false){}
public slots:
	void AddFilter(const QString& fl);
	void RemoveFilter(const QString& fl);
	void EnableFilter(bool enable);
protected:
     bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const;
private:
	//Список фильтров
	QStringList filters;
	bool filtrate;
	bool block;

};
