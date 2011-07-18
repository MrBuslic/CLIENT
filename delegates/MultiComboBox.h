#ifndef MULTICOMBOBOX_H
#define MULTICOMBOBOX_H

#include <QtGui/QComboBox>
#include <QItemSelectionModel>

class MultiComboBox: public QComboBox
{
        Q_OBJECT
public:

    MultiComboBox(QWidget* parent=0);
    ~MultiComboBox(){}
	int getSelectedItemsCount();
	QString getSplitter();
	void setSplitter(QString _splitter);
protected:
    bool eventFilter(QObject *object, QEvent *event);
    void hidePopup();
    void showPopup();
private:
    QItemSelectionModel* selectModel;
    QModelIndexList mi_list;
    bool skipNextHide;
    int defaultItemsCount;
    QString splitter;
    void updateSelection();
    void setCurrentText();
};
#endif // MULTICOMBOBOX_H
