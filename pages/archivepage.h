#ifndef ARCHIVEPAGE_H
#define ARCHIVEPAGE_H
#include "ArchivePage_ui.h"
#include "base_page.h"
#include "../delegates/time_edit_delegate.h"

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
	void makeRetStr();
signals: 
	void updated(QString ret_str);
};

class ArchivePage: public base_page
{
	Q_OBJECT
public:
	ArchivePage(QWidget* parent=0);
private:
	ArchivePage_ui ui;
public slots:
	void appendFileToList(QString path,QString fileName);
	void setQuery(QString query);
	void updateList();
	void list_item_clicked(const QModelIndex &index);
	void tree_item_clicked(const QModelIndex &index);
};

#endif