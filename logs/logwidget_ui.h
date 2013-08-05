#ifndef LOGWIDGET_UI_H
#define LOGWIDGET_UI_H
#ifndef LOGWIDGET_H
#define LOGWIDGET_H
#include <QtCore>
#include <QtGui>
#include "logs_model.h"

class MSortFilterProxyModel;

/**
 *!\class MyDockWidget
 *	\brief Открепляемый графический элемент.
 *	 Окно списка сообщений.
 */
class MyDockWidget : public QDockWidget
{
	Q_OBJECT
public:
	/*
	*	\brief Конструктор класса MyDockWidget
	*	\param input_widget - внутренний графический элемент
	*	\param parent - родительский графический элемент
	*/
	MyDockWidget(QWidget* input_widget, QString title = "Окно сообщений", QWidget* parent = 0) : QDockWidget(title, parent), firstUndock(true), tb(NULL)
	{
		setWidget(input_widget);
		setAllowedAreas(Qt::AllDockWidgetAreas);
		setFeatures(QDockWidget::DockWidgetFloatable |QDockWidget::DockWidgetMovable);
		connect(this, SIGNAL(topLevelChanged(bool)), this, SLOT(maximizeHeight()));
	}
	/**
	*	\brief Задание панели вкладок
	*	\param tabBar - панель вкладок
	*/
	void setTabBar(QTabBar* tabBar)
	{
		tb = tabBar;
	}
private:
	QTabBar* tb;
	///Флаг закрепления окна списка сообщений на главном окне
	bool firstUndock;
	///Предыдущие геометрические размеры и положение окна 
	QRect prev_geometry;
	void correctGeometry()
	{
		if(prev_geometry.x() < 0)
			prev_geometry.setX(0);

		if(prev_geometry.y() < 30)
			prev_geometry.setY(30);

		int tmp_height =  QApplication::desktop()->height() - 75;
		if(prev_geometry.height() > tmp_height)
			prev_geometry.setHeight(tmp_height);
	}
public slots:
	/**
	*	\brief Обработка перемещения окна
	*	Сохряняются предыдущие размеры и положение окна
	*	\param ev - событие
	*/
	void moveEvent(QMoveEvent* ev)
	{
		if(isWindow())
			prev_geometry = frameGeometry();
		
		correctGeometry();
		QDockWidget::moveEvent(ev);
	}
	/**
	*	\brief Обработка изменения размера окна
	*	Сохряняются предыдущие размеры и положение окна
	*	\param ev - событие
	*/
	void resizeEvent(QResizeEvent* ev)
	{
		if(isWindow())
			prev_geometry = frameGeometry();

		correctGeometry();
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
				setGeometry(x(), QApplication::desktop()->y()  + 30, width(), QApplication::desktop()->height() - 75);
			}
			else
				setGeometry(prev_geometry);
		}
		else if(tb)
		{
			int index_in_tb = 0;
			for(int i = 0, end = tb->count(); i <end; ++i)
			{
				if(windowTitle() == tb->tabText(i))
					index_in_tb = i;
			}
			tb->setCurrentIndex(index_in_tb);
		}

	}
};
/**
 *!\class LogView
 *	\brief Средство отображения списка сообщений
 *	
 */
class LogView: public QListView
{
	Q_OBJECT
public:
	/**
	*	\brief Конструктор класса LogView
	*	\param options - настройки программы
	*	\param model - модель со списком сообщений
	*	\param _parent - родительский графический объект
	*/
	LogView(const ClientOptions* options, LogListModel* model, QWidget* _parent = 0);
	~LogView();
	///Настройки программы
	const ClientOptions* op;
	/**
	*	\brief Очистка сообщений
	*/
	void clearModel();
	/**
	*	\brief Установка и снятие паузы вывода новых сообщений на экран
	*	\param _pause - флаг паузы(true - установить паузу, false - снять паузу)
	*/
	void setPause(bool _pause);
	/**
	*	\brief Скрывает/отображение сообщений
	*	Скрывает когда вкладка не активна.
	*	\param hide_logs - флаг отображения сообщений(true - сообщения не отображаются, false - отображаются)
	*/
	void hideLogs(bool hide_logs = true);
	/**
	*	\brief Задание панели вкладок
	*	\param tabBar - панель вкладок
	*/
	void setTabBar(QTabBar* tabBar);
private:
	QTimer updateTimer;
	bool hide_model;
	bool scrolling;
	///Панель со вкладками журнала, протокола и списка устройств БКУПИ
	QTabBar* tb;
	///Модель со списком сообщений
	LogListModel* sourceModel;
	///Флаг текущего состояния отображдения сообщений
	bool pause;
	///Модель фильтрации списка сообщений
	//MSortFilterProxyModel* proxyModel;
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
	/**
	*	\brief Обработчик события измененния состояния открепления окна от главной
	*	\param toplvl - флаг состояния открепления окна(true - окно откреплено от главной формы, false - закреплено)
	*/
	void topLvlChange(bool toplvl);
	void scrollList();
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
	/**
	*	\brief Конструктор класса Log_Widget
	*	\param parent - родительский графический объект
	*/
	Log_Widget(QWidget* parent = 0);
	/**
	*	\brief Функция создания дерева фильтров
	*/
	void makeFilterTree();
private:
	///Родительский графический элемент
	QWidget* main_widget;
	///Связь с окном управления списком сообщений
	friend class LogWindow;
	///Свойства элементов модели фильтров(IncludeRole - внутренний путь, PrevCheckStateRole - предыдущее состояние: влючающий, исключающий)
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
	QTreeWidgetItem* makeFilterTreeBranch(QTreeWidgetItem* parent, QString text, bool state);
	/**
	*	\brief Функция создания нового раздела дерева фильтров
	*	\param parent - указатель на корневой раздел дерева фильтров
	*	\param str_list - список строк имен фильтров раздела
	*	\param status_list - список состояний фильтров
	*/
	void makelistbranch(QTreeWidgetItem* parent, QStringList str_list, QVariantList status_list);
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
	QString makeFilterPath(QTreeWidgetItem* item, QVariantList& statusList);
	/**
	*	\brief Раскрытие дерева до текущего элемента
	*	\param item - элемент в дереве
	*/
	void expandFilterTree(QTreeWidgetItem* item);
	/**
	*	\brief Удаление фильтра
	*	 Фильтр удаляется из дерева, а следовательно из файла настроек
	*	\param parentItem - элемент в дереве
	*	\param removeFromSettings - удаление из файла со списком фильтров(по умолчанию включено)
	*/
	void removeFilterWithChildren(QTreeWidgetItem* parentItem, bool removeFromSettings = true,  bool emit_signal = false);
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
	void addFilter(QString new_filter, bool state);
	/**
	*	\brief Сигнал удаления фильтра
	*	\param del_filter - имя фильтра
	*	\param state - состояние фильтра
	*/
	void removeFilter(QString del_filter, bool state);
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
	*	\brief Функция добавления введенного оператором фильтра
	*	Вызывается по изменению введенных данных и не добавляется в дерево и файл настроек
	*	\param text - имя фильтра
	*/
	//void addUserFilter(QString text);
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
	/**
	*	\brief Конструктор класса LogWindow
	*	\param options - настройки программы
	*	\param _parent - родительский графический объект
	*/
	LogWindow(const ClientOptions* options, QWidget *_parent = 0);
	/**
	*	\brief Синхронизация фильтров моделей сообщений
	*	Подключение всех моделей сообщений на вкладках окна управления списком сообщений к общим сигналам удаления и добавления фильтров.
	*	\param l_widget - графический элемент синхронизации
	*/
	void makeInteraction(Log_Widget* l_widget);
	/**
	*	\brief Установление области действия клавиш быстрого вызова 
	*	\param context - область действия клавиш быстрого вызова
	*/
	void setShortcutContext(Qt::ShortcutContext context);
private:
	int blocked_tab;
	///Поле отображения списка сообщений журнала
	LogView* log_lw;
	///Поле отображения списка сообщений протокола
	LogView* prot_lw;
	///Открепляемый графический элемент-закладка с сообщениями журнала
	MyDockWidget* log_dw;
	///Открепляемый графический элемент-закладка с сообщениями протокола
	MyDockWidget* prot_dw;
	///Открепляемый графический элемент-закладка с состояниями устройств БКУПИ
	MyDockWidget* devices_dw;
	///Дерево отображения состояний устройств БКУПИ
	QTreeView* device_tree;
	///Список типов закладок
	enum tab_types {PROTOCOL = 0, LOGS, DEVICE_STATUS};
	///Таблица связи названий закладок с их типом
	QMap<tab_types, QString> tabs_names;
	///Предыдущий индекс графического элемента с вкладками списков сообщений
	int prev_tb_ind;
	///Флаг текущего состояния отображения сообщений
	bool pause;
	///Настройки программы
	const ClientOptions* op;
	///Кнопка отключения/включения автоматической прокрутки сообщений
	QPushButton* pause_btn;
	///Кнопка сохранения сообщений в файл
	QPushButton* save_btn;
	///Кнопка очистки окна сообщений
	QPushButton* clear_btn;
	///Клавиша быстрой смены типа сообщений
	QShortcut* sc_change_log_type;
	///Панель со вкладками журнала, протокола и списка устройств БКУПИ
	QTabBar *tabBar;
public slots:
	/**
	*	\brief Выставляет параметр элемента дерева состояний устройств БКУПИ о необходимости отображения вложенных элементов
	*	\param index - индекс в модели состояний устройств БКУПИ
	*/
	void ItemIsExpanded(const QModelIndex& index);
	/**
	*	\brief Выставляет параметр элемента дерева состояний устройств БКУПИ о необходимости скрытия вложенных элементов
	*	\param index - индекс в модели состояний устройств БКУПИ
	*/
	void ItemIsCollapsed(const QModelIndex& index);
	/**
	*	\brief Задание текущей вкладки графического элемента с вкладками списков сообщений
	*	\param tb_ind - номер вкладки
	*/
	void changeLogsHide(int tb_ind);
	/**
	*	\brief Обновление состояния отображения текущей вкладки режимов вывода сообщений
	*	\param show_logs - флаг вывода сообщений
	*/
	void updateTab(bool show_logs);
	/**
	*	\brief Смена текущей вкладки графического элемента с вкладками списков сообщений
	*	Смена типа отображаемых сообщений(журнал/протокол)
	*/
	void changeTab();
	/**
	*	\brief Сохранение текущих сообщений в файл
	*/
	void save();
	/**
	*	\brief Очистка списка сообщений
	*/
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