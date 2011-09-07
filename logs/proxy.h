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
	void AddFilter(const QString& fl);
	void RemoveFilter(const QString& fl);
protected:
     bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const;
private:
	QSettings* chf_settings;
	//Список фильтров
	QStringList filters;
};
