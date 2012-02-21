#pragma once

#include <QtCore>
#include <QtGui>
#include "../tmp/modcompar.h"
#include "../logs/logs_model.h"
#include "../logs/ProtocolDialog.h"
#include "../additional_thread/execThread.h"
#include "../logs/logwidget_ui.h"
#include "../delegates/time_edit_delegate.h"
#include "../rowDDTableView.h"

//ИОК - программа \"Информационное обеспечение контроля (испытаний) БКУПИ\"

///Тип таблица связи числового значения и строки
typedef QMultiMap<int,QString> int_map;
/**
 *!\class InDialog
 *	\brief Диалоговое окно ввода окно для ввода данных
 */
class InDialog : public QDialog
{
	Q_OBJECT
public:
	///Конструктор класса InDialog
	InDialog(QString text,QString _val_name,QString _reg_limit,QWidget* parent=0);
	/**
	*	\brief Возврат данных введенным пользователем
	*/
	QString getValue();
private:
	///Настройка палитры поля ввода
	QPalette pal;
	///Кнопа подтверждения введенных данных
	QPushButton* confirm_btn;
	///Поле ввода данных
	QLineEdit* value_field;
	///Имя переменной(параметра)
	QString name;
	///Строка ограничения допустимых значений для переменной(параметра),задается в виде мини программы понятной МИИПу
	QString reg_limit;
public slots:
	/**
	*	\brief Проверка данных введенным пользователем
	*/
	void checkValue();
	/**
	*	\brief Изменение цвета текста
	*/
	void returnTextColor();
};

/**
 *!\class AutoPage_ui
 *	\brief Реализация интерфейса пользователя страницы автоматического режима
 */
class AutoPage_ui
{
public:
	///Конструктор класса AutoPage_ui
	AutoPage_ui(QWidget* host);
	~AutoPage_ui();
	/**
	*	\brief Разблокирование текущего процесса, если его выполнение еще не началось
	*	\param row - номер строки в таблице очереди
	*/
	void setProcessEnable(int row);
	/**
	*	\brief Сброс статуса процесса
	*	\param row - номер строки в таблице очереди
	*	\param time - первоначальное время задержки исполнения процесса
	*/
	void resetProcessStatus(int row,int time);
	/**
	*	\brief Разблокирование всех элементов таблицы очереди
	*/
	void enableChosenModel();
	/**
	*	\brief Функция выдачи пути к директории с протоколами ИОК
	*	\return Путь к директории с протоколами ИОК
	*/
	QString getProtocolsDirPath(){return protocolpath;}
	/**
	 *	\brief Настройка графического интерфейса
	 *
	 *	Создаются все графические элементы управления. Производится настройка размеров и поведения.
	 */
	void setUpDialog();
	 /**
	 *	\brief Функция добавления выделенных в списке ИОК процессов в очередь
	 *	\return Список добавленных директив
	 */
	QStringList addProcessToQueue();
	 /**
	 *	\brief Функция возвращает список полных имен выделенных в списке ИОК процессов 
	 *	\return Список добавленных процессов
	 */
	QStringList selectedProcessesInTree();
	 /**
	 *	\brief Функция удаления команды из таблицы очереди
	 *	\param row - номер строки
	 */
	void deleteProcessFromChosenModel(int row);
	 /**
	 *	\brief Функция очистки таблицы очереди
	 */
	void clearChosenModel();
	/**
	 *	\brief Функция возвращает список номеров выделенных строк в таблице очереди
	 *	\return Список номеров выделенных строк в таблице очереди
	 */
	QList<int> getIndexFocusCommandFromChosenModel();
	 /**
	 *	\brief Функция обновления времени задержки
	 *	\param row - номер строки в таблице очереди
	 */
	void updateTime(int row);
	 /**
	 *	\brief Запрет изменения времени задержки процесса во время его исполнения
	 *	\param row - номер строки в таблице очереди
	 */
	void disableProcessTimeDelay(int row);
	/**
	*	\brief 	Создает меню со списком альтернатив.
	*		Альтернативы:
	*		- Повторить выполнение оператора
	*		- Продолжить процесса управления
	*		- Выйти в диалог (переход в диалоговый режим)
	*		- Прекратить контроль (завершение исполнения ИКФ)
	*	\param error - сообщение об ошибке
	*/
	void serverErrorDialogInAutoMode(QString error);
	/**
	*	\brief	Создает диалоговое окно для ввода данных
	*	\param text - информация о вводимом параметре
	*	\param name - имя параметра
	*	\param reg_lim - ограничения для параметра (задается в виде мини программы понятной МИИПу)
	*/
	void inputValueDialog(const QString& text, const QString& name, const QString& reg_lim);
	/**
	*	\brief Добавление протокола,последнего выполненого процесса, в список ИОК 
	*	\param processPath - полное имя процесса
	*	\param protocolName - имя протокола
	*/
	void addProtocolToTree(const QString& processPath, const QString& protocolName);
	/**
	*	\brief Возвращает количество строк таблицы очереди директив
	*	\return Количество строк таблицы
	*/
	int getChosenModelCount(){return chosen_model->rowCount();}
	/**
	*	\brief Возвращает указатель на таблицу очереди
	*	\return Указатель на таблицу очереди
	*/
	QObject* getChosenTableModel(){	return static_cast<QObject*>(chosen_model);}
	/**
	*	\brief Возвращает указатель на модель выделения элементов таблицы очереди
	*	\return Указатель на модель выделения элементов таблицы очереди
	*/
	QItemSelectionModel* getChosenSelectionModel(){return chosen_table->selectionModel();}
	/**
	*	\brief Обработка нажатия на элемент списка ИОК
	*	Обновляет список ИОК
	*	\param index - ссылка на индекс в модели средства отображения
	*/
	void tree_item_clicked(const QModelIndex &index);
	/**
	*	\brief Обработка двойного нажатия на элемент списка ИОК
	*	Обновляет список ИОК
	*	\param index - ссылка на индекс в модели средства отображения
	*/
	void tree_item_doubleclicked(const QModelIndex &index);
	/**
	*	\brief Обработка нажатия на элемент списка результатов выполнения
	*	\param index - ссылка на индекс в модели средства отображения
	*/
	void recent_list_item_clicked(const QModelIndex &index);
	/**
	*	\brief Обработка двойного нажатия на элемент списка результатов выполнения
	*	\param index - ссылка на индекс в модели средства отображения
	*/
	void recent_list_item_doubleclicked(const QModelIndex &index);
	/**
	*	\brief Создание списка ИОК
	*/
	void load_logs_auto();
	/**
	*	\brief Возвращает указатель на список сообщений
	*	\return Указатель на список сообщений
	*/
	QListView* getLogsList(){return log_view;}
	/**
	 *	\brief Возвращает время задержки директивы
	 *	\param row - номер строки в таблице очереди
	 *	\return Время задержки директивы
	 */
	QTime getTimeDelay(int row);
	/**
	 *	\brief Изменение статуса процесса
	 *	\param row - номер строки в таблице очереди
	 *	\param executing - флаг исполнения текущего процесса
	 *	\param time_delay - время задержки исполнения при следующем запуске
	 */
	void changeCommandstatus(int row,bool executing,int time_delay);
		/**
	*	\brief Поиск процесса (по пути к командному файлу) в списке процессов
	*	\param processPath - путь к командному файлу
	*	\return Процесс
	*/
	boost::shared_ptr<Process> findProcessByPath(QString processPath);
private:
	///Обновление дерева
	QStandardItem* updateItem;
	///Таблица связи времени окончания исполнения командного файла с его протоколом
	int_map rli_list;
	///Окно просмотра протоколов ИОК
	ProtocolDialog* process_dialog;
    ///Модель элементов списка модулей
	QStandardItemModel* recent_list_model;
	///Модель элементов дерева модулей
    QStandardItemModel* process_tree_model;
	///Модель элементов таблицы очереди процессов
    QStandardItemModel *chosen_model;
	///Модель выделения элементов списка ИОК
	QItemSelectionModel* process_tree_selection_model;
	///Текущий процесс
	Process current_process;
	///Список процессов
	QVector<boost::shared_ptr<Process>> processes;
	///Таблица отображения выбранных процессов
    RowDDTableView *chosen_table;
	///Перемещаемое окно для списка сообщений
	QDockWidget *dock;
	///Список сообщений
	LogView *log_view;
	///Окно упраления списком сообщений
	LogWindow* log_w;
	///Главное окно
	QWidget* host_widget;
	///Путь к директории с протоколами ИОК
	QString protocolpath;
	///Путь к директории с процессами
	QString processpath;
	/**
	*	\brief Создание протокола
	*	\param parentItem - элемент процесса в списке ИОК
	*	\param process - процесс
	*	\param protocolName - имя протокола
	*/
	void makeProtocol(QStandardItem* parentItem, Process* process,QString protocolName);
	/**
	*	\brief Поиск элемента процесса (по внутреннему пути) в списке ИОК
	*	\param internalPath - внутреннй путь
	*	\param parentItem - начальный(старший т.к. поиск сверху вниз по дереву) элемент поиска
	*	\return Элемент процесса в списке ИОК
	*/
	QStandardItem* getItemByProcessInternalPath(QStringList internalPath,QStandardItem* parentItem);
	/**
	*	\brief Функция выдачи внутреннего пути по индексу в модели
	*	\param index - ссылка на индекс в модели средства отображения
	*	\return Внутреннего путь в списке ИОК
	*/
	QString makeInternalPathByModelIndex(const QModelIndex& index);
	/**
	*	\brief Рекурсивная функция чтения командных файлов из директории и добавления их процессов в список ИОК вместе с их протоколами
	*	\param path - путь к директории
	*	\param parent - элемента процесса в списке ИОК
	*/
	void readDirWithFiles(QString path,QStandardItem* parent);
	/**
	*	\brief Создание списка результатов выполнения
	*/
	void load_recent_list();
	/**
	*	\brief Функция создания заголовка таблицы очереди процессов
	*/
    void set_chosen_header();
	///Список результатов выполнения
	QListView* recent_list;
	///Список ИОК
    QTreeView* process_tree;
};	
