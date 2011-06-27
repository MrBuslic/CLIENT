#pragma once

#include <QtCore>
#include <QtGui>
#include "../tmp/modcompar.h"
#include "../delegates/multi_delegate.h"
#include "../logs/logs_model.h"

/**
 *	\brief Реализация интерфейса пользователя страницы диалового режима
 *	
 *	
 */
class DialogPage_ui
{
public:
	DialogPage_ui(QWidget* host);
	~DialogPage_ui();

	/**
	 *	\brief Настройка графического интерфейса
	 *
	 *	Создаются все графические элементы управления. Производится настройка размеров и поведения.
	 */
	void setUpDialog();
	 /**
	 *	\brief Функция выдачи указателя на список модулей графического интерфейса
	 */
	QWidget* getListPointer();
	 /**
	 *	\brief Функция выдачи указателя на дерево модулей графического интерфейса
	 */
	QWidget* getTreePointer();
	 /**
	 *	\brief Функция выдачи директивы с введенными знаечниями параметров
	 */
	Command* getCommandWithParamsValues();
	 /**
	 *	\brief Функция добавления директивы в таблицу очереди
	 */
	void addCommandToQueue();
	 /**
	 *	\brief Функция удаления команды из таблицы очереди
	 */
	void deleteCommandFromChosenModel(int n);
	 /**
	 *	\brief Функция очистки таблицы очереди
	 */
	void clearChosenModel();
	 /**
	 *	\brief Функция возвращает индекс выделенной команды в таблице очереди
	 */
	int getIndexFocusCommandFromChosenModel();
	 /**
	 *	\brief Функция возвращает время задержки директивы
	 *	Также делает запрет на изменение времени задержки во время выполнения команд
	 */
	QTime getTimeDelay(int i);
	 /**
	 *	\brief Функция изменения статуса директивы
	 */
	void changeCommandstatus();
	 /**
	 *	\brief Функция обновления времени задержки
	 */
	void updateTime();
	 /**
	 *	\brief Функция делает запрет на изменение времени задержки во время исполнения директив
	 */
	void disableCommandTimeDelay();
private:
	Logs_Model* tttt;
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
    
	MSortFilterProxyModel* proxyModel;

	QHBoxLayout *commands_layout;
	QVBoxLayout *pageLayout;
    QVBoxLayout *verticalLayout;
	QHBoxLayout *horizontalLayout;
    QHBoxLayout *horizontalLayout_2;
    QHBoxLayout *horizontalLayout_3;
	QHBoxLayout *horizontalLayout_4;
	///Путь к модулю
    QLabel *path_lab;
	///Указатель на текущую команда
	Command* current_command;
	///Вектор указателей на модули
	QVector<Module*> modules;
	///Указатель на текущий выбранный модуль в списке модулей
	Module* current_list_module;
	///Индекс текущего модуля в дереве модулей
	QModelIndex current_tree_index;
	
	///Таблица отображения параметров директивы
    QTableView *param_table;
	///Таблица отображения выбранных директив
    QTableView *chosen_table;
	///Перемещаемое окно для списка сообщений
	QDockWidget *dock;
	///Список сообщений
	QListView *log_view;
	///Главное окно
	QWidget* host_widget;
private:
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
	*	\param index - на индекс в модели средства отображения 
	*	\return Указатель на требуемый модуль
	*/
	Module* find_module(const QModelIndex &index);
	/**
	*	\brief Функция обновления списка модулей
	*	\param module - указатель на модуль 
	*/
	void renew_list(Module* module);
	///Список модулей
	QListView* modules_list;
	///Дерево модулей
    QTreeView* modules_tree;
public slots:
	/**
	*	\brief Функция обработки одинарного нажатия на элемент дерева модулей
	*	Обновляет список модулей
	*	\param index - ссылка на индекс в модели средства отображения
	*/
	void tree_item_clicked(const QModelIndex &index);
	/**
	*	\brief Функция обработки одинарного нажатия на элемент списка модулей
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
};	
