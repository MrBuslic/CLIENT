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
	QStringList chosenFiltersList;
	LogView* logsList;
	///Модель элементов списка модулей
	QItemSelectionModel* filter_tree_selection_model;
	///Дерево фильтров
	QTreeWidget *filter_tree;
	QTreeWidgetItem* rootItem;
	///Переключатель сообщений в режим протокол
	QRadioButton *prot_radio;
	///Переключатель сообщений в режим журнал
	QRadioButton *log_radio;
	///Окно ручного ввода фильтра
	QLineEdit *filter_edit;
	QCheckBox *contain_box;

	QLabel *filter_lab;


	QPushButton *addfilter_btn;
	QPushButton *removefilter_btn;
	///Кнопка сохранения сообщений
	QPushButton *savelog_btn;
	///Кнопка отчистки окна сообщений
	QPushButton *clearlog_btn;
	///Кнопка включения/отключения выдачи сообщений
	QPushButton *run_stop_logging_btn;
	///Кнопка сравнения
	QPushButton *compare_btn;
	
    QGroupBox *filter_group;

	///Признак работы сообщений
	bool scrolling;
	///Предыдущее значение окна ввода фильтра
	QString previousText;
	/**
	*	\brief Функция обновления списка сообщений
	*/
	void renew_log();
	/**
	*	\brief Функция создания дерева фильтров
	*/
	void makeFilterTree();
	/**
	*	\brief Функция создания элемента в разделе дерева фильтров
	*	\param parent - указатель на раздел дерева фильтров
	*	\param text - имя будущего элемента
	*/
	QTreeWidgetItem* makeFilterTreeBranch(QTreeWidgetItem* parent, QString text,Qt::CheckState checkstate);
	/**
	*	\brief Функция создания нового раздела дерева фильтров
	*	\param parent - указатель на корневой раздел дерева фильтров
	*	\param str - строка с именем будущего раздела и именами его эелментов (разделитель "/") из файла настроек
	*/
	void makelistbranch(QTreeWidgetItem* parent,QStringList str_list,Qt::CheckState checkstate);
	/**
	*	\brief Функция поиска элемента в дереве фильтров
	*	\param item - указатель на раздела поиска
	*	\param str - имя искомого элемента
	*/
	QTreeWidgetItem* findItem(QTreeWidgetItem* item, QString text);
	void makeFilterPath(QTreeWidgetItem* item,QString path,QStringList& filtersPath);
	void expandeFilterTree(QTreeWidgetItem* item);
	void saveFilters();
	/*QCheckBox *from_box;
	QCheckBox *until_box;
	QDateTimeEdit *from_edit;
	QDateTimeEdit *until_edit;*/
signals:
	void updateRadioState();
	void addFilter(QString new_filter);
	void removeFilter(QString del_filter);
	void changeScroll(bool scroll);
public slots:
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
	/**
	*	\brief Функция очистки окна вывода сообщений
	*/
	void clearlog_btn_clicked();
	/**
	*	\brief Функция обработки смены типа выводимых сообщений: журнал,протокол
	*/
    void radio_clicked();
	/**
	*	\brief Функция отключения журнала и протокола
	*/
    void run_stop_logging();
	/**
	*	\brief функция сохранения протокола
	*/
    void savelog_btn_clicked();
	void addfilter_btn_clicked();
	void removefilter_btn_clicked();
};

#endif


#endif