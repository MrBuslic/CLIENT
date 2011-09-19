#pragma once

#include <QStringList>
#include <QSortFilterProxyModel>
#include <QtCore>

class MSortFilterProxyModel : public QSortFilterProxyModel
{
	Q_OBJECT

public:
	MSortFilterProxyModel(QObject* parent = NULL) : QSortFilterProxyModel(parent)
	{
		QString fileName = QCoreApplication::applicationDirPath()+"/chosen_filters.ini";
		chf_settings = new QSettings(fileName,QSettings::IniFormat,this);
		chf_settings->setIniCodec("cp1251");
	}
public slots:
	bool addFilter(const QString& fl,bool state);
	bool removeFilter(const QString& fl);
	void addFilterToSettings(const QString& fl,bool state);
	void removeFilterFromSettings(const QString& fl);
protected:
     bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const;
private:
	QSettings* chf_settings;
	//Список фильтров
	QStringList inc_filters;
	QStringList exc_filters;
};
