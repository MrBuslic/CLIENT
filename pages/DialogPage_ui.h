#ifndef DIALOGPAGE_UI_H
#define DIALOGPAGE_UI_H

#include <QtCore>
#include <QtGui>
#include "../tmp/modcompar.h"
#include "../delegates/multi_delegate.h"
#include "../delegates/time_edit_delegate.h"
#include "../logs/logs_model.h"
#include "../common_functions/instruments.h"
#include "../logs/logwidget_ui.h"
#include "../searchwindow/searchwindow.h"
#include "../common_widgets/rowDDTableView.h"
#include <Windows.h>

/**
 *!\class DialogPage_ui
 *	\brief Реализация интерфейса пользователя страницы диалового режима
 *	
 *	
 */
class DialogPage_ui
{
public:
	/**
	*	\brief Конструктор класса DialogPage_ui
	*	\param host - родительский графический объект
	*/
	DialogPage_ui(QWidget* host)  : host_widget(host)
	{}
	~DialogPage_ui();
	/**
	 *	\brief Возвращает флаг активного состояния дерева модулей
	 */
	bool isModulesTreeFocused(){return modules_tree->hasFocus();}
	/**
	 *	\brief Возвращает флаг активного состояния первого элементе списка модулей
	 */
	bool isFirstColumnElementFocused();
	/**
	 *	\brief Сброс статуса и времени директив в таблице очереди
 	 *	\param row - номер строки в таблице очереди
	 *	\param time - время до начала исполнения директивы
	 */
	void resetCommandStatus(int row, int time);
	/**
	*	\brief Разблокирование текущего диективы, если её выполнение еще не началось
	*	\param row - номер строки в таблице очереди
	*/
	void setCommandEnable(int row);
	/**
	*	\brief Формирование таблицы параметров, списком параметров текущей выбранной директивы
	*	Создается заголовок талиы а также для каждого параметра заполняются следующие поля: имя параметра, тип, описание.
	*	Поле значение для параметра автоматически заполняется при нажатии на директиву из очереди
	*	\param values - список значений
	*	\param show_values - список отображаемых значений
	*/
	void fillParamTable(const QVariantList& values, const QStringList& show_values);
	/**
	 *	\brief Настройка графического интерфейса
	 *
	 *	Создаются все графические элементы управления. Производится настройка размеров и поведения.
	 *	\param options - настройки программы
	 */
	void setUpDialog(const ClientOptions* options);
	 /**
	 *	\brief Возврат текущей директивы
	 *	\return Текущую директиву
	 */
	Command* getCommand();
	/**
	 *	\brief Возврат отредактированных значений текущей директивы 
	 *	\return Отредактированные значения текущей директивы 
	 */
	QVariantList getCommandValues();
	/**
	 *	\brief Возвращает отображаемые значения текущей директивы 
	 *	\return Отображаемые значения текущей директивы 
	 */
	QStringList getCommandShowValues();
	 /**
	 *	\brief Добавление директивы в таблицу очереди
	 *	\param name - имя директивы
	 *	\param checked - флаг контроля исполнения(Qt::Checked - исполняется, Qt::Unchecked - пропускается)
	 */
	void addCommandToQueue(QString name, Qt::CheckState checked = Qt::Checked);
	 /**
	 *	\brief Удаление команды из таблицы очереди
	 *	\param row - номер строки в таблице очереди
	 */
	void deleteCommandFromChosenModel(int row);
	 /**
	 *	\brief Очистка таблицы очереди
	 */
	void clearChosenModel();
	 /**
	 *	\brief Возврат списка индексов команд, выделенных в таблице очереди
	 *	\return список индексов команд, выделенных в таблице очереди
	 */
	QList<int> getIndexFocusCommandFromChosenModel();
	 /**
	 *	\brief Функция возвращает время задержки директивы
	 *	Также делает запрет на изменение времени задержки во время выполнения команд
	 *	\param row - номер строки в таблице очереди
	 */
	QTime getTimeDelay(int row);
	/**
	*	\brief Смена статуса для пропущенных директив на "пропущена"
	*	\param row - номер процессовы в очереди
	*/
	void commandIsMissed(int row);
	 /**
	 *	\brief Изменение статуса директивы
 	 *	\param row - номер строки в таблице очереди
	 *	\param executing - флаг исполнения текущей директивы 
	 *	\param time_delay - время задержки выполнения при следующем запуске
	 */
	void changeCommandstatus(int row, QString status, int time_delay);
	 /**
	 *	\brief Функция обновления времени задержки
	 *	\param row - номер строки в таблице очереди
	 */
	void updateTime(int row);
	 /**
	 *	\brief Запрет изменения времени задержки директивы в процессе её выполнения
	 *	\param row - номер строки в таблице очереди
	 */
	void disableCommandTimeDelay(int row);
	/**
	*	\brief Разблокирование всех элементов таблицы очереди
	*/
	void enableChosenModel();
	/**
	*	\brief Функция отключения подтверждения выполнения команд
	*	\param state - флаг состояния подтверждений
	*/
	void setNotification(int state);
	/**
	*	\brief Обработка одинарного нажатия на элемент дерева модулей
	*	Обновляет список модулей
	*	\param index - ссылка на индекс в модели средства отображения
	*/
	void tree_item_clicked(const QModelIndex &index);
	/**
	*	\brief Обработка одинарного нажатия на элемент списка модулей
	*	Обновляет список модулей и таблицу отображения параметров команды. 
	*	Если текущий выбранный элемент команда, то формируется заголовок таблицы отображения 
	*	параметров и заполняется таблица её параметрами.
	*	Если текущий элемент не команда, то поле таблицы очищается.
	*	\param index - ссылка на индекс в модели средства отображения
	*/
	void modules_list_item_clicked(const QModelIndex &index);
	/**
	*	\brief Функция обработки двойного нажатия на элемент списка модулей
	*	Обновляет дерево и список модулей
	*	\param index - ссылка на индекс в модели средства отображения
	*/
	void modules_list_item_doubleclicked(const QModelIndex &index);
	/**
	*	\brief Обработка одинарного нажатия на элемент списка очереди
	*	Выдает данные о параметрах директивы
	*	\param pc - указатель на директиву
	*/
	void chosen_table_item_doubleclicked(CCommand* pc);
	/**
	*	\brief Возвращает количество строк таблицы очереди директив
	*	return Количество строк таблицы
	*/
	int getChosenModelCount(){return chosen_model->rowCount();}
	/**
	*	\brief Возвращает количество строк таблицы редактирования параметров
	*	return Количество строк таблицы
	*/
	int getParamModelCount(){return param_model->rowCount();}
	/**
	*	\brief Поиск директивы
	*	\param command_name - имя директивы
	*	\param modules - список модулей
	*	\return Директиву
	*/
	Command* find_command(QString command_name, const QList<Module*>& modules);
	/**
	*	\brief Функция возвращает список модулей
	*	\return Список модулей
	*/
	const QList<Module*> getModules(){return modules;}
	/*
	*	\brief Подтверждение выбранной директивы из меню поиска
	*	\param com_name - имя выбранной директиы
	*/
	void searchListItemClicked(const QString &com_name);
	/*
	*	\brief Поиск имени модуля по имени директивы
	*	\param com_name - имя директиы
	*	\param modules - список модулей
	*	\return Имя модуля
	*/
	QString findModuleByCommandName(const QString& com_name, const QList<Module*>& modules);
	/**
	 *	\brief Подключение к окну управления списком сообщений сигналов обновления состояния фильтров
	 *	\param l_widget - интерфейс фильтров
	 */
	void setConnectsToLogWindow(Log_Widget* l_widget);
	/**
	*   \brief Вывод на экран окна для ввода матрицы
	*	\param param - параметр, для которого вводится матрица
	*	\param value - предыдущее значение параметра
	*	\param control_val - управляющее значение
	*/
	void showTable(com_param* param, QVariant value, QString control_val);
	/**
	*   \brief Выставление активного состояния дерева модулей
	*/
	void setFocusToTree()
	{
		modules_tree->setFocus();
	}
	/**
	*   \brief Выставление активного состояния списку модулей
	*/
	void setFocusToList()
	{
		modules_list->setFocus();
	}
	/**
	*   \brief Выставление активного состояния таблицы параметров директивы
	*/
	void setFocusToParamTable();
	/**
	*   \brief Подсветка редактируемой команды из очереди
	*	При редактировании из очереди подсвечивается текущее имя команды.
	*	При подтверждении окончания редактирования имя сбрасывается и выделение в очереди снимается.
	*	\param row - номер в очереди
	*	\param editing - флаг редактирования
	*/
	void highlightChosenEditingCommand(int row, bool editing = false);
	/**
	*	\brief Возвращает список выбранных директив
	*	\return Список выбранных директив
	*/
	QList<int> getCheckedRows();
	/**
	*	\brief Отображение/блокирование вывода сообщений
	*	Основная задача блокировать вывод сообщений неактивной вкладки окна вывода сообщений и отобажать сообщения если вклалдка 
	*	\param show - флаг отображения сообщений
	*/
	void showLogs(bool show);
	QWidget* getSearchWindow();
private:
	///Настройки программы
	const ClientOptions* op;
    ///Модель элементов списка модулей
	QStandardItemModel* modules_list_model;
	///Модель элементов дерева модулей
    QStandardItemModel* modules_tree_model;
	///Модель элементов таблицы параметров
	QStandardItemModel *param_model;
	///Модель элементов таблицы очереди директив
    QStandardItemModel *chosen_model;
	///Модель выделения элементов дерева модулей
	QItemSelectionModel* modules_tree_selection_model;
	///Имя текущей команды
	QLabel* name_lab;
	///Указатель на текущую директиву
	Command* current_command;
	///Вектор указателей на модули
	QList<Module*> modules;
	///Указатель на текущий выбранный модуль в списке модулей
	Module* current_list_module;
	///Индекс текущего модуля в дереве модулей
	QModelIndex current_tree_index;
	///Мультитиповой редактор параметров директивы
	MultiDelegate* multidelegate;
	///Таблица отображения параметров директивы
    QTableView *param_table;
	///Таблица отображения выбранных директив
	RowDDTableView *chosen_table;
	///Окно упраления списком сообщений
	LogWindow* log_w;
	///Главное окно
	QWidget* host_widget;
	///Меню поиска директив
	SearchBox* searchEdit;
	/**
	*	\brief Функция загрузки модулей из XML файла
	*/
	void load_logs_dialog();
	/**
	*	\brief Функция создания заголовка таблицы отображения параметров команды
	*/
    void set_param_header();
	/**
	*	\brief Функция создания заголовка таблицы отображения выбранных директив
	*/
    void set_chosen_header();
	/**
	*	\brief Функция построения дерева модулей
	*	\param module - указатель на модуль 
	*	\param _parent - указатель на текущий элемент дерева модулей
	*/
	void build_tree(Module* module, QStandardItem* _parent);
	/**
	*	\brief Функция поиска модуля
	*	\param index - индекс в модели средства отображения 
	*	\return Указатель на запрашиваемый модуль
	*/
	Module* find_module(const QModelIndex &index);
	/**
	*	\brief Функция обновления списка модулей
	*	\param module - указатель на модуль 
	*/
	void renew_list(Module* module);
	/**
	*	\brief Создает элемент списка модулей
	*	\param text - отображаемы текст элемента
	*	\param icon_path - путь к иконке
	*/
	void makeModulesListItem(QString text, QString icon_path);
	///Список модулей
	QListView* modules_list;
	///Дерево модулей
    QTreeView* modules_tree;
	QStringList show_commands_list;
};	

#endif//DIALOGPAGE_UI_H