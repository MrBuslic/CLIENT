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
private:
	QString query;
	QString protocolpath;
	QListView* prot_list;
	QTreeView* main_tree;
	QStandardItemModel* main_tree_model;
	QStandardItemModel* prot_list_model;
	///Главное окно
	QWidget* host_widget;
	void addFileToList(QStringList files);
};