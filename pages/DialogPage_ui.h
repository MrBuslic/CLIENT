#pragma once

#include <QtCore>
#include <QtGui>
#include "../tmp/modcompar.h"
#include "../delegates/multi_delegate.h"
#include "../delegates/time_edit_delegate.h"
#include "../logs/logs_model.h"
#include "../common_functions/instruments.h"
#include "../logs/logwidget_ui.h"
#include "../searchwindow/searchwindow.h"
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
	void resetCommandStatus(int row)
	{
		chosen_model->item(row,1)->setText("В очереди");
	}
	bool setCommandEnable(int row);
	bool informationAboutExecMsg();
	void fillParamTable(const QVariantList& values);
	 /**
	 *	\brief Вывод окна с сообщением о подтверждении выполнения директивы
	 *
	 */
	bool messageBox(bool tested);
	/**
	 *	\brief Настройка графического интерфейса
	 *
	 *	Создаются все графические элементы управления. Производится настройка размеров и поведения.
	 */
	void setUpDialog();
	 /**
	 *	\brief Функция выдачи текущей директивы 
	 */
	Command* getCommand();
	/**
	 *	\brief Функция выдачи отредактированных значений текущей директивы 
	 */
	QVariantList getCommandValues();
	 /**
	 *	\brief Функция добавления директивы в таблицу очереди
	 */
	void addCommandToQueue(QString name);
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
	QList<int> getIndexFocusCommandFromChosenModel();
	 /**
	 *	\brief Функция возвращает время задержки директивы
	 *	Также делает запрет на изменение времени задержки во время выполнения команд
	 */
	QTime getTimeDelay(int i);
	 /**
	 *	\brief Функция изменения статуса директивы
	 */
	void changeCommandstatus(int index,bool status,int time_delay);
	 /**
	 *	\brief Функция обновления времени задержки
	 */
	void updateTime(int index);
	 /**
	 *	\brief Функция делает запрет на изменение времени задержки во время исполнения директив
	 */
	void disableCommandTimeDelay(int index);
	 /**
	 *	\brief Функция делает запрет на изменение времени задержки во время исполнения директив
	 */
	void enableChosenModel();
	void makeSearchWindow();
	/**
	*	\brief Функция отключения подтверждения выполнения команд
	*	\param state - флаг состояния подтверждений
	*/
	void setNotification(int state);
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
	/**
	*	\brief Функция обработки одинарного нажатия на элемент списка очереди
	*	Выдает данные о параметрах директивы
	*	\param command - указатель на директиву
	*/
	void chosen_table_item_doubleclicked(CCommand* pc);
	/**
	*	\brief Возвращает количество строк таблицы очереди директив
	*	return Количество строк таблицы
	*/
	int getChosenModelCount()
	{
		return chosen_model->rowCount();
	}
	/**
	*	\brief Возвращает количество строк таблицы редактирования параметров
	*	return Количество строк таблицы
	*/
	int getParamModelCount()
	{
		return param_model->rowCount();
	}
	/**
	*	\brief Функция поиска директивы
	*	\param command_name - имя команды
	*	\param modules - список модулей
	*	\return Указатель на запрашиваемую команду
	*/
	Command* find_command(QString command_name, const QList<Module*>& modules);
	/**
	*	\brief Функция возвращает список модулей
	*	\return Список модулей
	*/
	const QList<Module*> getModules()
	{
		return modules;
	}
	void searchListItemClicked(const QString &com_name);
	QString findModuleByCommandName(const QString& com_name, const QList<Module*>& modules);
	QListView* getLogsList(){return log_view;}
	void showTable(com_param* param,QVariant value);
private:
	TimeEditDelegate* timedelegate;
	QTabWidget* tbw;
	bool editQueueCommand;
	///Подтверждение выполнения команды
	bool noNotification;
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
	QLabel *name_lab;
	///Указатель на текущую команда
	Command* current_command;
	///Вектор указателей на модули
	QList<Module*> modules;
	///Указатель на текущий выбранный модуль в списке модулей
	Module* current_list_module;
	///Индекс текущего модуля в дереве модулей
	QModelIndex current_tree_index;
	MultiDelegate* multidelegate;
	///Таблица отображения параметров директивы
    QTableView *param_table;
	///Таблица отображения выбранных директив
    QTableView *chosen_table;
	///Перемещаемое окно для списка сообщений
	QDockWidget *dock;
	///Список сообщений
	LogView *log_view;
	LogWindow* log_w;
	///Главное окно
	QWidget* host_widget;
	SearchBox* searchEdit;
	QHBoxLayout *commands_layout;
	QVBoxLayout *pageLayout;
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
	*	\return Указатель на запрашиваемый модуль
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
};	
