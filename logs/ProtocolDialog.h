#ifndef PROTOCOLDIALOG_H
#define PROTOCOLDIALOG_H

#include <QtGui>
#include <QtCore>
#include "../common_widgets/status_group.h"

class ProtocolDialog: public QDialog
{
	Q_OBJECT
public:
	ProtocolDialog(QWidget* parent=0);
	~ProtocolDialog(){}
	void setDate(const QString& date);
	void loadData(const QString& fileName);
private:
	void setTableHeader();
	QVariantMap m_data;
	Status_Group* status;
	QListView* list;
	QStandardItemModel* list_model;
	QStandardItemModel* status_model;
	void makeTimeMap(QString date);
public slots:	
	void changeStatus(const QModelIndex& index);
};

#endif
