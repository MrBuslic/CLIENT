#ifndef PROTOCOLDIALOG_H
#define PROTOCOLDIALOG_H

#include <QtGui>
#include <QtCore>
#include "../common_widgets/status_group.h"


class CompareDialog : public QDialog
{
	Q_OBJECT
public:
	CompareDialog(QWidget* parent=0);
	void setDataList(QStringList protList);
	void setFileName(QString _fileName);
private:
	QString common_name;
	QPushButton* canñel_btn;
	QPushButton* start_comp_btn;
	QString fileName;
	QStandardItemModel* model;
	QListView* view;
public slots:
	void startCompare();
};

class ProtocolDialog: public QDialog
{
	Q_OBJECT
public:
	ProtocolDialog(QWidget* parent=0);
	~ProtocolDialog(){}
	void loadData(const QString& procPath,const QString& fileName);
	void makeTimeMap(QString date);
private:
	QSortFilterProxyModel* sfp_model;
	QString prot_common_name;
	CompareDialog* compare_dialog;
	void setTableHeader();
	QVariantMap m_data;
	Status_Group* status;
	QListView* list;
	QStandardItemModel* list_model;
	QStandardItemModel* status_model;
	QLineEdit* search_field;
public slots:	
	void changeStatus(const QModelIndex& index);
	void makeCompareDialog();
	void renewList(QString str);

};
#endif
