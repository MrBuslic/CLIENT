#pragma once

#include <QStringList>
#include <QSortFilterProxyModel>

class MSortFilterProxyModel : public QSortFilterProxyModel
{
	Q_OBJECT

public:
	MSortFilterProxyModel(QObject* parent = NULL) : QSortFilterProxyModel(parent), block(false){}
public slots:
	void AddFilter(const QString& fl);
	void RemoveFilter(const QString& fl);
	void blockAll(bool enable);
protected:
     bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const;
private:
	//Список фильтров
	QStringList filters;
	//Флаг блокировки сообщений
	bool block;

};
