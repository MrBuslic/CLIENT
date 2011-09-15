#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QtGui>
#include <QtCore>

class SearchBox : public QWidget
{
    Q_OBJECT

public:
    SearchBox(QWidget *parent = 0);
    void setListData(const QStringList& processes);
protected:
    bool eventFilter(QObject *obj, QEvent *ev);

public slots:
    void doneCompletion();
    void renewSearchList();
private:
	QMenu* makeMenu();
	QMenu* menu;
	QAction* reg_act;
	QAction* full_act;
	QAction* start_act;
    QTimer *timer;
    QStandardItemModel* search_model;
    QSortFilterProxyModel* sfp_model;
    QLineEdit *editor;
    QListView *popup;
    QToolButton *option_but;
signals:
    void finishSearch(QString text);
};


#endif
