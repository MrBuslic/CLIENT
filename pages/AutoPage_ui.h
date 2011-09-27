#pragma once

#include <QtCore>
#include <QtGui>
#include "../tmp/modcompar.h"
#include "../logs/logs_model.h"
#include "../logs/ProtocolDialog.h"
#include "../additional_thread/execThread.h"
#include "../logs/logwidget_ui.h"
#include "../delegates/time_edit_delegate.h"
/**
 *	\brief Реализация интерфейса пользователя страницы диалового режима
 *	
 *	
 */
typedef QMultiMap<int,QString> int_map;

class InDialog : public QDialog
{
	Q_OBJECT
public:
	InDialog(QString text,QString _val_name,QString _reg_limit,QWidget* parent=0);
	QString getValue();
private:
	QPalette pal;
	QLabel* label;
	QPushButton* confirm_btn;
	QLineEdit* value_field;
	QString name;
	QString reg_limit;
public slots:
	void checkValue();
	void returnTextColor();
};

class AutoPage_ui
{
public:
	AutoPage_ui(QWidget* host);
	~AutoPage_ui();
	void setProcessEnable(int row);
	void resetProcessStatus(int row,int time);
	void enableChosenModel();
	QString getProtocolsDirPath(){return protocolpath;}
	/**
	 *	\brief Настройка графического интерфейса
	 *
	 *	Создаются все графические элементы управления. Производится настройка размеров и поведения.
	 */
	void setUpDialog();
	 /**
	 *	\brief Функция добавления директивы в очередь
	 */
	QList<Process*> addProcessToQueue();
	QList<Process*> selectedProcessesInTree();
	 /**
	 *	\brief Функция удаления команды из таблицы очереди
	 */
	void deleteProcessFromChosenModel(int i);
	 /**
	 *	\brief Функция очистки таблицы очереди
	 */
	void clearChosenModel();
	/**
	 *	\brief Функция возвращает индекс выделенной команды в таблице очереди
	 */
	QList<int> getIndexFocusCommandFromChosenModel();
	 /**
	 *	\brief Функция возвращает индекс выделенной команды в таблице очереди
	 */
	QString getNameFocusProcess();
	 /**
	 *	\brief Функция изменения статуса директивы
	 */
	void changeProcessStatus();
	 /**
	 *	\brief Функция обновления времени задержки
	 */
	void updateTime(int index);
	 /**
	 *	\brief Функция делает запрет на изменение времени задержки во время исполнения директив
	 */
	void disableProcessTimeDelay(int index);
	void serverErrorDialogInAutoMode(QString error);
	void inputValueDialog(const QString& text, const QString& name, const QString& reg_lim);
	void renew_list();
	void addProtocolToTree(const QString& processPath, const QString& protocolName);
	/**
	*	\brief Возвращает количество строк таблицы очереди директив
	*	return Количество строк таблицы
	*/
	int getChosenModelCount()
	{
		return chosen_model->rowCount();
	}
	QObject* getChosenTableModel()
	{
		return static_cast<QObject*>(chosen_model);
	}
	QItemSelectionModel* getChosenSelectionModel()
	{
		return chosen_table->selectionModel();
	}
	void tree_item_clicked(const QModelIndex &index);
	/**
	*	\brief Функция обработки одинарного нажатия на элемент дерева модулей
	*	Обновляет список модулей
	*	\param index - ссылка на индекс в модели средства отображения
	*/
	void tree_item_doubleclicked(const QModelIndex &index);
	/**
	*	\brief Функция обработки двойного нажатия на элемент списка недавних ..
	*	Обновляет дерево и список модулей
	*	\param index - ссылка на индекс в модели средства отображения
	*/
	void recent_list_item_doubleclicked(const QModelIndex &index);
	void recent_list_item_clicked(const QModelIndex &index);
	/**
	*	\brief Функция загрузки ИОК
	*/
	void load_logs_auto();
	QListView* getLogsList(){return log_view;}
		 /**
	 *	\brief Функция возвращает время задержки директивы
	 *	Также делает запрет на изменение времени задержки во время выполнения команд
	 */
	QTime getTimeDelay(int i);
	/**
	 *	\brief Функция изменения статуса директивы
	 */
	void changeCommandstatus(int index,bool status,int time_delay);
private:
	TimeEditDelegate* timedelegate;
	///Обновление дерева
	QStandardItem* updateItem;
	int_map rli_list;
	ProtocolDialog* process_dialog;
    ///Модель элементов списка модулей
	QStandardItemModel* recent_list_model;
	///Модель элементов дерева модулей
    QStandardItemModel* modules_tree_model;
	///Модель элементов таблицы очереди директив
    QStandardItemModel *chosen_model;
	///Модель выделения элементов дерева модулей
	QItemSelectionModel* modules_tree_selection_model;
	QHBoxLayout *commands_layout;
	QVBoxLayout *pageLayout;
	Process* current_process;
	///Вектор указателей на модули
	QVector<Module*> modules;
	QVector<Process*> processes;
	///Указатель на текущий выбранный модуль в списке модулей
	Module* current_list_module;
	///Индекс текущего модуля в дереве модулей
	QModelIndex current_tree_index;
	///Таблица отображения выбранных директив
    QTableView *chosen_table;
	///Перемещаемое окно для списка сообщений
	QDockWidget *dock;
	///Список сообщений
	LogView *log_view;
	LogWindow* log_w;
	///Главное окно
	QWidget* host_widget;
	QString protocolpath;
	QString processpath;
	void makeProtocol(QStandardItem* parentItem, Process* process,QString protocolName);
	Process* findProcessByPath(QString processPath);
	QStandardItem* getItemByProcessInternalPath(QStringList internalPath,QStandardItem* parentItem);
	QString makeInternalPathByModelIndex(const QModelIndex& index);
	void readDirWithFiles(QString path,QStandardItem* parent);
	void load_recent_list();
	/**
	*	\brief Функция создания заголовка таблицы отображения выбранных директив
	*/
    void set_chosen_header();
	///Список модулей
	QListView* recent_list;
	///Дерево модулей
    QTreeView* modules_tree;
};	
