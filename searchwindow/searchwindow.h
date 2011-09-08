#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QtGui>
#include <QtCore>

class SearchBox : public QWidget
{
    Q_OBJECT

public:
    SearchBox(QLineEdit *parent = 0);
    void setListData(const QStringList& processes);
protected:
    bool eventFilter(QObject *obj, QEvent *ev);

public slots:

    void doneCompletion();
    void renewSearchList();
    void showOptions();
private:
    QCheckBox *chb_reg;
    QCheckBox *chb_full;
    QCheckBox *chb_start;
    QTimer *timer;
    QStandardItemModel* search_model;
    QSortFilterProxyModel* sfp_model;
    QLineEdit *editor;
    QListView *popup;
    QPushButton *option_but;
    QWidget* searchOptions;
signals:
    void finishSearch(QString text);
};


#endif
