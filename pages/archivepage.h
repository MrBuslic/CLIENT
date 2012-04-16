#ifndef ARCHIVEPAGE_H
#define ARCHIVEPAGE_H
#include "ArchivePage_ui.h"
#include "base_page.h"
#include "../delegates/time_edit_delegate.h"
#include "../client_options.h"

class DateTimeFilterPanel: public QGroupBox
{
	Q_OBJECT
public:
	DateTimeFilterPanel(QWidget* _parent=0);
private:
	QCheckBox *from_box;
	QCheckBox *until_box;
	QCheckBox *include_box;
	QDateTimeEdit *from_edit;
	QDateTimeEdit *until_edit;
	QLineEdit* search_field;
public slots:
	void updateSearchDT();
	void updateSearchName();
signals: 
	void dateTimeChanged(QDateTime startDT, QDateTime endDT);
	void nameChanged(QString name);
};

class ArchivePage: public base_page
{
	Q_OBJECT
public:
	ArchivePage(const ClientOptions* options, QWidget* parent=0);
private:
	ArchivePage_ui ui;
	const ClientOptions* op;
public slots:
	void renewProtListWithName(QString name);
	void updateDT(QDateTime startDT, QDateTime endDT);
	void appendFileToList(QString path,QString fileName/*,QString log_file,QString dv_file*/);
	void updateFilesTree();
	void list_item_clicked(const QModelIndex &index);
	void tree_item_clicked(const QModelIndex &index);
	//void startCompare(QString text);
signals:
	void needUpdateDT();
};

#endif