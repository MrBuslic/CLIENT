#ifndef LOGWIDGET_UI_H
#define LOGWIDGET_UI_H
#ifndef LOGWIDGET_H
#define LOGWIDGET_H
#include <QtCore>
#include <QtGui>
#include "logs_model.h"

class LogView: public QListView
{
	Q_OBJECT
public:
	LogView(QWidget *_parent=0);
private:
	bool scrolling;
	MSortFilterProxyModel* proxyModel;
public slots:
	void scrollListToBot();
	void setScroll(bool _scroll)
	{
		scrolling = _scroll;
	}
};

class LogWindow: public QGroupBox
{
	Q_OBJECT
public:
	LogWindow(LogView* _logview,QWidget *_parent=0);
private:
	QSettings* chn_filter_settings;
	QTabBar* tb;
	bool scrolling;
	QPushButton* pause_btn;
	QPushButton* save_btn;
	QPushButton* clear_btn;
	LogView* logview;
public slots:
	void changeScrollMode();
	void changeProtocolType(int i);
	void saveLogs();
	void updateTB();
};


/**
 *	\brief Реализация интерфейса фильтров
 *	
 *	
 */
class Log_Widget : public QGroupBox
{
	Q_OBJECT
public:
	Log_Widget(QWidget *_parent,QListView *_logsList);
private:
	QComboBox* combo;
	QSettings* chn_filter_settings;
	LogView* logsList;
	///Модель элементов списка модулей
	QItemSelectionModel* filter_tree_selection_model;
	///Дерево фильтров
	QTreeWidget *filter_tree;
	QTreeWidgetItem* rootItem;
	///Окно ручного ввода фильтра
	QLineEdit *filter_edit;
	QCheckBox *contain_box;
	QLabel *filter_lab;

	QPushButton *addfilter_btn;
	QPushButton *removefilter_btn;
	///Кнопка сравнения
	QPushButton *compare_btn;
	
	///Признак работы сообщений
	bool scrolling;
	///Предыдущее значение окна ввода фильтра
	QString previousText;
	/**
	*	\brief Функция создания дерева фильтров
	*/
	void makeFilterTree();
	/**
	*	\brief Функция создания элемента в разделе дерева фильтров
	*	\param parent - указатель на раздел дерева фильтров
	*	\param text - имя будущего элемента
	*/
	QTreeWidgetItem* makeFilterTreeBranch(QTreeWidgetItem* parent,QString text,bool state);
	/**
	*	\brief Функция создания нового раздела дерева фильтров
	*	\param parent - указатель на корневой раздел дерева фильтров
	*	\param str - строка с именем будущего раздела и именами его эелментов (разделитель "/") из файла настроек
	*/
	void makelistbranch(QTreeWidgetItem* parent,QStringList str_list,QVariantList status_list);
	/**
	*	\brief Функция поиска элемента в дереве фильтров
	*	\param item - указатель на раздела поиска
	*	\param str - имя искомого элемента
	*/
	QTreeWidgetItem* findItem(QTreeWidgetItem* item, QString text);
	void makeFiltersForSettings(QTreeWidgetItem* item,QString path,QVariantMap& filtersPath,QVariantList statusList);
	QString makeFilterPath(QTreeWidgetItem* item,QVariantList& statusList);
	void expandeFilterTree(QTreeWidgetItem* item);
	void removeFilterWithChildren(QTreeWidgetItem* parentItem);
	void saveFilters();
	/*QCheckBox *from_box;
	QCheckBox *until_box;
	QDateTimeEdit *from_edit;
	QDateTimeEdit *until_edit;*/
signals:
	void addFilter(QString new_filter,bool state);
	void addFilterToSettings(QString new_filter,bool state);
	void removeFilter(QString del_filter);
	void removeFilterFromSettings(QString del_filter);
	void changeScroll(bool scroll);
public slots: 
	 

	void includeItem();
	void excludeItem();
	void updateFilters();
	/**
	*	\brief Функция добавления фильтра
	*	\param text - имя строкового фильтра
	*/
	void addUserFilter(QString text);
	/**
	*	\brief Изменение списка по нажатию чекбокса 
	*	\param item - указатель на раздела поиска
	*	\param column - номер раздела дерева фильтров
	*/
	void filter_tree_itemChanged(QTreeWidgetItem * item, int column);
	void filter_tree_item_dblClicked();
	void addfilter_btn_clicked();
	void removefilter_btn_clicked();
	void updateUserFilter(int index);
};

#endif


#endif