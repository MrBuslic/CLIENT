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
	QPushButton* canсel_btn;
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
	void createStatusItem(QStandardItem *parent, QStringList keys_list, QString status);
	QStandardItem* findTreeItemChild(QStandardItem *parent, QString text);
public slots:	
	void changeStatus(const QModelIndex& index);
	void makeCompareDialog();
	void renewList(QString str);

};
class ComparePartWidget : public QWidget
{
	Q_OBJECT
public:
	ComparePartWidget(QWidget* parent = 0);
	enum log_type {PROTOCOLS,LOGS};
	void setStatusMap(QMap<QString,QStringList> st_map)
	{
		status_map = st_map;
	}
	void setModelData(log_type l_type, QList<QStandardItem*> data_list);
public slots:
	void changeStatus(const QModelIndex &index);
	void setIndex(const QModelIndex& index);
signals:
	void changeRow(const QModelIndex &index);
private:
	QTabWidget* tab_w;
	QListView* log_view;
	QListView* prot_view;
	QStandardItemModel* log_model;
	QStandardItemModel* prot_model;
	QTableView* status_table;
	QStandardItemModel* status_model;
	QMap<QString,QStringList> status_map;
	QString previous_time;
};

class AdvancedProtocolDialog: public QDialog
{
	Q_OBJECT
public:
	AdvancedProtocolDialog(QWidget* parent=0);
	enum sides {LEFT,RIGHT};
	void setDataToSide(QString log_fname, QString prot_fname, QString status_file, sides side);
private:
	QList<QStandardItem*> loadLogData(QString fileName, QString start_time, QString end_time);
	ComparePartWidget* left_side;
	ComparePartWidget* right_side;
	QMap<QString,QStringList> makeTimeMap(QString fileName, QString start_time, QString end_time);
	QList<QStandardItem*> loadProtocolData(QString fileName, QString& start_time, QString& end_time);
};
#endif
