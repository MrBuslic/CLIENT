#pragma once

#include <QtCore>
#include <QtGui>
#include "../logs/logs_model.h"
class ArchivePage_ui
{
public:
	ArchivePage_ui(QWidget* host);
	~ArchivePage_ui();
	void setUpDialog();
	void updateFilesList();
	void setQuery(QString _query){query = _query;}
	void removeFromQuery(QString remove_str){query.remove(remove_str);}
	void appendFileToList(QString fileName);
private:
	QString query;
	QString protocolpath;
	QListView* prot_list;
	QTreeView* main_tree;
	QStandardItemModel* main_tree_model;
	QStandardItemModel* prot_list_model;
	///Главное окно
	QWidget* host_widget;
};