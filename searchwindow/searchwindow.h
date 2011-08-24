#ifndef SEARCHWINDOW_H
#define SEARCHWINDOW_H
#include <QtGui>
#include <QtCore>
class SearchWindow: public QDialog
{
	Q_OBJECT
public:
	SearchWindow(QDialog *parent);
	void setListData(const QStringList& processes);
private:
	QLineEdit* search_field;
	QListView* search_list;
	QStandardItemModel* search_model;
	QSortFilterProxyModel* sfp_model;
public slots:
	void renewSearchList(QString str);
protected:
    bool eventFilter(QObject *object, QEvent *event);
signals:
	void enterPress(const QModelIndex& index);
};

#endif