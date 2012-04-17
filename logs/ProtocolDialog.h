#ifndef PROTOCOLDIALOG_H
#define PROTOCOLDIALOG_H

#include <QtGui>
#include <QtCore>
#include "../common_widgets/status_group.h"
#include "../logs/logs_model.h"

class ComparePartWidget : public QWidget
{
public:
	ComparePartWidget(QWidget* parent = 0);
	enum log_type {LOGS, PROTOCOLS};
	void setStatusMap(QMap<QString,QStringList> st_map)
	{
		status_map = st_map;
	}
	void setModelData(log_type l_type, QList<QStandardItem*> data_list);
	void setVScrollBar(log_type l_type, QScrollBar* scroll_bar, bool visible = true);
	void setTab(int tab_num);
	QMap<QString, QString> getStatusValues(QString cur_time);
	void setRow(int row);
	QModelIndex getCurrentIndex()
	{
		return static_cast<QListView*>(tab_w->currentWidget())->currentIndex();
	}
	void createDeviceStatus(QStandardItem *parent, QStringList keys_list, QString status, bool st_flag = false, bool dev_flag = false);
	QStandardItem* getStatusRootItem()
	{
		return status_model->invisibleRootItem();
	}

private:
	QTabWidget* tab_w;
	QListView* log_view;
	QListView* prot_view;
	QStandardItemModel* log_model;
	QStandardItemModel* prot_model;
	Status_Group* status;
	QStandardItemModel* status_model;
	QMap<QString,QStringList> status_map;

};

class AdvancedCompareProtDialog: public QDialog
{
	Q_OBJECT
public:
	AdvancedCompareProtDialog(DBFileInfo l_info, DBFileInfo r_info, QWidget* parent=0);
	static void compareData(QList<QStandardItem*>& l_data, QList<QStandardItem*>& r_data);
private:
	QScrollBar* v_log_sb;
	QScrollBar* v_prot_sb;
	QScrollBar* v_stat_sb;
	QList<QStandardItem*> loadLogData(QString fileName, QString start_time, QString end_time);
	ComparePartWidget* left_side;
	ComparePartWidget* right_side;
	static void compareStrings(QString& l_str, QString& r_str);
	int prev_tb_num;
	QHBoxLayout* h_layout;
public slots:
	void changeTab(int tab_num);
	void changeStatus(const QModelIndex& index);
};

class CompareDialog : public QDialog
{
	Q_OBJECT
public:
	CompareDialog(QString fileName, QString com_name, const ClientOptions* options, QWidget *parent=0);
	void setDataList(QStringList protList);
	void setFileName(QString _fileName);
	DBFileInfo makeFilePaths(QString f_name);
private:
	QString dv_path;
	QString log_path;
	QString prot_path;
	AdvancedCompareProtDialog* advCompDial;
	QString common_name;
	QPushButton* canсel_btn;
	QPushButton* start_comp_btn;
	QStandardItemModel* model;
	QListView* view;
	DBFileInfo f_info;
public slots:
	void startCompare();
};

class ProtocolDialog: public QDialog
{
	Q_OBJECT
public:
	ProtocolDialog(QString fileName, QStringList prot_list, const ClientOptions* options, QWidget* parent=0);
	~ProtocolDialog(){}
	static QMap<QString,QStringList> makeTimeMap(QString fileName, QString start_time, QString end_time);
	static QList<QStandardItem*> loadProtocolData(QString fileName, QString& start_time, QString& end_time);
private:
	DBFileInfo f_info;
	QSortFilterProxyModel* sfp_model;
	QString f_name;
	QMap<QString,QStringList> m_data;
	Status_Group* status;
	QListView* list;
	QStandardItemModel* list_model;
	QStandardItemModel* status_model;
	QLineEdit* search_field;
	QString common_name;
	CompareDialog* compare_dialog;
	void createStatusItem(QStandardItem *parent, QStringList keys_list, QString status);
	QStandardItem* findTreeItemChild(QStandardItem *parent, QString text);
	void setTreeHeader();
public slots:	
	void changeStatus(const QModelIndex& index);
	void renewList(QString str);
};



#endif