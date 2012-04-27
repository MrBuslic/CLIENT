#pragma once

#include <QtCore>
#include <QtGui>
#include "../logs/logs_model.h"
#include "../client_options.h"

class ArchivePage_ui
{
public:
	ArchivePage_ui(QWidget* host);
	~ArchivePage_ui();
	void setUpDialog();
	void updateFilesList(QString generality, QString in_path);
	void updateFilesTree();
	void setQuery(QString _query){query = _query;}
	void removeFromQuery(QString remove_str){query.remove(remove_str);}
	void appendFileToList(QString in_path, QString fileName/*,QString log_file,QString dv_file*/);
	enum Roles {LogRole = Qt::UserRole+1, DvStatusRole, InPathRole};
	QModelIndex getCurrentTreeMI()
	{
		return main_tree->currentIndex();
	}
	void filterProtList(QDateTime startDT,QDateTime endDT);
	void renewProtListWithName(QString name);
	void clearProtList()
	{
		prot_list_model->clear();
	}
	//void makeAdvanceCompare(QString text);
	QStringList getCurrentProtocols();
private:
	QStandardItem* findProtocolInTree(QStandardItem* item, QString in_path, QString name);
	QStandardItem* createTreeProcessInternalPath(QStringList internalPath, QStandardItem *parentItem, const QString& in_path);
	QString query;
	QListView* prot_list;
	QTreeView* main_tree;
	QStandardItemModel* main_tree_model;
	ProtSortFilterProxyModel* sfp_prot_list_model;
	QStandardItemModel* prot_list_model;
	///Главное окно
	QWidget* host_widget;
	void addItemToProtocolList(QString protocolFile/*, QString logFile, QString dvStatusFile*/);
	void getFileNamesByIndex(const QModelIndex& ind, QString& prot, QString& log, QString& dv_file);
	void appendPathToTree(QStringList path_list);
};