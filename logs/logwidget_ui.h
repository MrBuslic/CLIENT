#ifndef LOGWIDGET_UI_H
#define LOGWIDGET_UI_H
#ifndef LOGWIDGET_H
#define LOGWIDGET_H
#include <QtCore>
#include <QtGui>
#include "logs_model.h"

class MSortFilterProxyModel;

class MyDockWidget : public QDockWidget
{
	Q_OBJECT
public:
	MyDockWidget(QWidget* input_widget, QWidget* parent = 0) : QDockWidget("Окно сообщений", parent), firstUndock(true)
	{
		setWidget(input_widget);
		setAllowedAreas(Qt::AllDockWidgetAreas);
		setFeatures(QDockWidget::DockWidgetFloatable |QDockWidget::DockWidgetMovable);
		connect(this, SIGNAL(topLevelChanged(bool)), this, SLOT(maximizeHeight()));
	}
private:
	bool firstUndock;
	QRect prev_geometry;
public slots:
	void moveEvent(QMoveEvent* ev)
	{
		if(isWindow())
			prev_geometry = frameGeometry();

		QDockWidget::moveEvent(ev);
	}
	void resizeEvent(QResizeEvent* ev)
	{
		if(isWindow())
			prev_geometry = frameGeometry();

		QDockWidget::resizeEvent(ev);
	}
	/**
	 *	\brief Увеличение длинны окна списка сообщений до максимума при откреплении от главного окна
	 */
	void maximizeHeight()
	{
		if(isWindow())
		{
			if(firstUndock)
			{
				firstUndock = false;
				setGeometry(x(), QApplication::desktop()->y(), width(), QApplication::desktop()->height() - 20);
			}
			else
				setGeometry(prev_geometry);
		}
	}
};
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
	LogView(const ClientOptions* options, LogListModel* model, QWidget *_parent=0);
	///Таймер прокрутки списка сообщений
	QTimer* scrollTimer;
	///Таймер ожидания прихода сообщений(По истечении времени выключается прокрутка списка сообщений, а при сбросе снова включается)
	QTime waitTime;
	///Настройки программы
	const ClientOptions* op;
	void clearModel();
	void setPause(bool _pause);
private:
	LogListModel* sourceModel;
	///Флаг текущего состояния отображдения сообщений
	bool pause;
	///Модель фильтрации списка сообщений
	MSortFilterProxyModel* proxyModel;
protected:
	/**
	*	\brief Обработка нажатия кнопок мыши
	*	При клике на списке сообщений останавливает их прокрутку
	*	\param ev - событие
	*/
	void mousePressEvent(QMouseEvent * ev);
	/**
	*	\brief Обработка нажатия клавиш
	*	При нажтии стрелок вверх вниз на списке сообщений останавливает их прокрутку
	*	При нажтии Ctrl+End на списке сообщений возобновляет их прокрутку
	*	\param ev - событие
	*/
	void keyPressEvent(QKeyEvent * ev); 
	/**
	*	\brief Обработка нажатия клавиш
	*	При прокрутке колеса мышки на списке сообщений останавливает их прокрутку
	*	\param ev - событие
	*/
	void wheelEvent(QWheelEvent * ev);
	/**
	*	\brief Обработка нажатия клавиш
	*	При неактивном состоянии списка сообщений возобновляет их прокрутку
	*	\param ev - событие изменения активного состояния
	*/
	void focusOutEvent(QFocusEvent * ev);
public slots:	
	void updateWaitTimer();
	void scrollText();
	/**
	*	\brief Сохранение сообщений в файл
	*/
	void saveLogs();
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
	Log_Widget(QWidget* parent =0);
	/**
	*	\brief Функция создания дерева фильтров
	*/
	void makeFilterTree();
private:
	///Связь с окном управления списком сообщений
	friend class LogWindow;
	///Состояние фильтра(включающий, исключающий)
	enum filter_properties {IncludeRole = Qt::UserRole, PrevCheckStateRole}; 
	///Комбинированный управляющий элемент выбора состояния фильтра
	QComboBox* combo;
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
	void removeFilterWithChildren(QTreeWidgetItem* parentItem, bool removeFromSettings = true);
	/**
	*	\brief Добавление фильтра
	*	 Фильтр добавляется в дерево, а следовательно и в файл настроек
	*	\param parentItem - элемент в дереве
	*/
	void addFilterWithChildren(QTreeWidgetItem* parentItem);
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
	//void addFilterToSettings(QString new_filter,bool state);
	/**
	*	\brief Сигнал удаления фильтра
	*	\param del_filter - имя фильтра
	*/
	void removeFilter(QString del_filter);
	/**
	*	\brief Сигнал удаления фильтра из файла настроек
	*	\param del_filter - имя фильтра
	*/
	//void removeFilterFromSettings(QString del_filter);
	/**
	*	\brief Высталения режима автоматической прокрутки сообщений
	*	\param _scroll - флаг состояния
	*/
	void changeScroll(bool scroll);
public slots: 
	/**
	*	\brief Изменение состояния текущего фильтра на включающий
	*/
	void includeItem();
	/**
	*	\brief Изменение состояния текущего фильтра на исключающий
	*/
	void excludeItem();
	/**
	*	\brief Изменение выбранных фильтров
	*	\param name - имя фильтра
	*	\param check_state - выбран ли фильтр
	*/
	void changeCheckState(QString name, Qt::CheckState check_state);
	/**
	 *	\brief Изменение состояния фильтра
	 *	\param name - имя фильтра
	 *	\param state - флаг состояния фильтра (true - включающий, false - исключающий)
	*/
	void changeFilterState(QString name, bool state); 
	/**
	 *	\brief Добавление нового фильтра
	 *	\param name - имя фильтра
	 *	\param parent_name - имя родительского фильтра
	 *	\param check_state - выбран ли фильтр
	 *	\param state - флаг состояния фильтра (true - включающий, false - исключающий)
	*/
	void makeNewFilter(QString name, QString parent_name, Qt::CheckState check_state, bool state);
	/**
	 *	\brief Удаление фильтра
	 *	\param name - имя фильтра
	*/
	void removeFilterItem(QString name);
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

/**
 *!\class LogWindow
 *	\brief Окно управления списком сообщений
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
	LogWindow(const ClientOptions* options, QWidget *_parent = 0);
	void makeInteraction(Log_Widget* l_widget);
private:
	///Флаг текущего состояния отображдения сообщений
	bool pause;
	///Настройки программы
	const ClientOptions* op;
	///Закладки режимов вывода сообщений
	QTabWidget* tb;
	///Кнопка отключения/включения автоматической прокрутки сообщений
	QPushButton* pause_btn;
	///Кнопка сохранения сообщений в файл
	QPushButton* save_btn;
	///Кнопка очистки окна сообщений
	QPushButton* clear_btn;
	///Клавиша быстрой смены типа сообщений
	QShortcut* sc_change_log_type;
public slots:
	void changeTab();
	void save();
	void clear();
	/**
	*	\brief Смена вида кнопки отключения/включения автоматической прокрутки сообщений
	*/
	void changePauseMode();
	/**
	*	\brief Обновление из файла настроек клавиш быстрого вызова 
	*/
	void updateHotKeys();
};

#endif


#endif