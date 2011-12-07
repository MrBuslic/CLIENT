#ifndef LOGWIDGET_UI_H
#define LOGWIDGET_UI_H
#ifndef LOGWIDGET_H
#define LOGWIDGET_H
#include <QtCore>
#include <QtGui>
#include "logs_model.h"

/**
 *!\class LogView
 *	\brief Средство отображения списка сообщений
 *	
 *	
 */
class LogView: public QListView
{
	Q_OBJECT
public:
	///Конструктор класса LogView
	LogView(QWidget *_parent=0);
private:
	///Флаг прокрутки списка
	bool scrolling;
	///Модель фильтрации списка сообщений
	MSortFilterProxyModel* proxyModel;
public slots:
	/**
	*	\brief Автоматическая прокрутка вниз списка
	*/
	void scrollListToBot();
	/**
	*	\brief Выставление состояния флага прокрутки списка
	*	\param _scroll - флаг состояния
	*/
	void setScroll(bool _scroll){scrolling = _scroll;}
};

/**
 *!\class LogWindow
 *	\brief Окно упраления списком сообщений
 *	Предоставляет следующие функции управления:
 *	- Отключение/Включение автоматической прокрутки сообщений
 *	- Сохранение сообщений в файл
 *	- Очистка окна сообщений
 *
 */
class LogWindow: public QGroupBox
{
	Q_OBJECT
public:
	///Конструктор класса LogWindow
	LogWindow(LogView* _logview,QWidget *_parent=0);
private:
	///Закладки режимов вывода сообщений
	QTabBar* tb;
	///Флаг автоматической прокрутки сообщений
	bool scrolling;
	///Кнопка отключения/включение автоматической прокрутки сообщений
	QPushButton* pause_btn;
	///Кнопка сохранения сообщений в файл
	QPushButton* save_btn;
	///Кнопка очистки окна сообщений
	QPushButton* clear_btn;
	///Средство отображения списка сообщений
	LogView* logview;
public slots:
	/**
	*	\brief Смена режима автоматической прокрутки сообщений
	*/
	void changeScrollMode();
	/**
	*	\brief Смена режима вывода сообщений
	*	\param i - номер закладки
	*/
	void changeProtocolType(int i);
	/**
	*	\brief Сохранение сообщений в файл
	*/
	void saveLogs();
	/**
	*	\brief Обновление режима вывода сообщений 
	*	Также при смене режима переключает закладку
	*	Вызывается при переключении режимов работы программы(авт.,диал.).
	*/
	void updateTB();
};


/**
 *!\class Log_Widget
 *	\brief Реализация интерфейса фильтров
 *	
 *	
 */
class Log_Widget : public QGroupBox
{
	Q_OBJECT
public:
	///Конструктор класса Log_Widget
	Log_Widget(QWidget *_parent,QListView *_logsList);
private:
	///Комбинированный управляющий элемент выбора состояния фильтра
	QComboBox* combo;
	///Файл настроек фильтров(список включенных пользователем фильтров)
	QSettings* chn_filter_settings;
	///Модель элементов списка модулей
	QItemSelectionModel* filter_tree_selection_model;
	///Дерево фильтров
	QTreeWidget *filter_tree;
	///Корневой элемент для всех фильтров
	QTreeWidgetItem* rootItem;
	///Окно ручного ввода фильтра
	QLineEdit *filter_edit;
	///Кнопка добавления фильтра
	QPushButton *addfilter_btn;
	///Кнопка удаления фильтра
	QPushButton *removefilter_btn;
	///Кнопка сравнения
	QPushButton *compare_btn;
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
	*	\param state - состояние фильтра(включающий/исключающий)
	*	\return Указатель на созданный элемент
	*/
	QTreeWidgetItem* makeFilterTreeBranch(QTreeWidgetItem* parent,QString text,bool state);
	/**
	*	\brief Функция создания нового раздела дерева фильтров
	*	\param parent - указатель на корневой раздел дерева фильтров
	*	\param str_list - список строк имен фильтров раздела
	*	\param status_list - список состояний фильтров
	*/
	void makelistbranch(QTreeWidgetItem* parent,QStringList str_list,QVariantList status_list);
	/**
	*	\brief Функция поиска элемента в дереве фильтров
	*	\param item - указатель на раздела поиска
	*	\param text - имя искомого элемента
	*	\return Указатель на элемент дерева фильтров
	*/
	QTreeWidgetItem* findItem(QTreeWidgetItem* item, QString text);
	/**
	*	\brief Сбор данных по фильтрам из дерева для записи в файл настроек
	*	\param item - начальный элемент сбора данных
	*	\param path - текущий внутренний путь фильтра в дереве
	*	\param filtersPath - таблица соотношений путей фильтров и их наборов состояний
	*	\param statusList - текущий набор состояний фильтра и всех вложенных фильтров
	*/
	void makeFiltersForSettings(QTreeWidgetItem* item,QString path,QVariantMap& filtersPath,QVariantList statusList);
	/**
	*	\brief Создание внутреннего пути фильтра в дереве и его набора состояний по индексу
	*	\param item - элемент в дереве
	*	\param statusList - текущий набор состояний фильтра и всех вложенных фильтров
	*	\return Внутренний путь фильтра в дереве
	*/
	QString makeFilterPath(QTreeWidgetItem* item,QVariantList& statusList);
	/**
	*	\brief Раскрытие дерева до текущего элемента
	*	\param item - элемент в дереве
	*/
	void expandeFilterTree(QTreeWidgetItem* item);
	/**
	*	\brief Удаление фильтра
	*	 Фильтр удаляется из дерева, а следовательно из файла настроек
	*	\param parentItem - элемент в дереве
	*/
	void removeFilterWithChildren(QTreeWidgetItem* parentItem);
	/**
	*	\brief Синхронизация дерева фильтров и файла настроек
	*	 Файл настроек очищается и заполняется новыми данными из дерева
	*/
	void saveFilters();
signals:
	/**
	*	\brief Сигнал добавления фильтра
	*	\param new_filter - имя фильтра
	*	\param state - состояние фильтра
	*/
	void addFilter(QString new_filter,bool state);
	/**
	*	\brief Сигнал добавления фильтра в файл настроек
	*	\param new_filter - имя фильтра
	*	\param state - состояние фильтра
	*/
	void addFilterToSettings(QString new_filter,bool state);
	/**
	*	\brief Сигнал удаления фильтра
	*	\param del_filter - имя фильтра
	*/
	void removeFilter(QString del_filter);
	/**
	*	\brief Сигнал удаления фильтра из файла настроек
	*	\param del_filter - имя фильтра
	*/
	void removeFilterFromSettings(QString del_filter);
	/**
	*	\brief Высталения режима автоматической прокрутки сообщений
	*	\param _scroll - флаг состояния
	*/
	void changeScroll(bool scroll);
public slots: 
	/**
	*	\brief Изменение состогяния текущего фильтра на включающий
	*/
	void includeItem();
	/**
	*	\brief Изменение состогяния текущего фильтра на исключающий
	*/
	void excludeItem();
	/**
	*	\brief Обновление дерева фильтров
	*	Вызывается при переключении режимов работы программы(авт.,диал.).
	*/
	void updateFilters();
	/**
	*	\brief Функция добавления введенного в поле фильтра напрямую
	*	Вызывается по изменению введенных данных и не добавляется в дерево и файл настроек
	*	\param text - имя фильтра
	*/
	void addUserFilter(QString text);
	/**
	*	\brief Обновление списка по нажатию чекбокса 
	*	\param item - указатель на раздела поиска
	*	\param column - номер раздела дерева фильтров
	*/
	void filter_tree_itemChanged(QTreeWidgetItem * item, int column);
	/**
	*	\brief Вызов меню изменения состояния фильтра по двойному нажатию на элемент дерева
	*/
	void filter_tree_item_dblClicked();
	/**
	*	\brief Обработка нажатия клавиши добавления фильтра в дерево
	*/
	void addfilter_btn_clicked();
	/**
	*	\brief Обработка нажатия клавиши удаления фильтра из дерева
	*/
	void removefilter_btn_clicked();
	/**
	*	\brief Обновление поля ввода фильтра при изменении состояния фильтра
	*	Добавляет фильтр напрямую, если поле не пустое
	*	\param index - текущий комбинированного управляющего элемента выбора состояния фильтра 
	*/
	void updateUserFilter(int index);
};

#endif


#endif