#ifndef DIALOGPAGE_H
#define DIALOGPAGE_H

#include "base_page.h"
#include "DialogPage_ui.h"

/**
 *!\class DialogPage
 *	\brief Страница диалогового режима работы СПО МКПА
 */
class DialogPage : public base_page
{
	Q_OBJECT
public:
	/**
	*	\brief Конструктор класса DialogPage
	*	\param options - настройки программы
	*	\param parent - родительский графический объект
	*/
    DialogPage(const ClientOptions* options, QWidget *parent = 0);
protected:
	/**
	 *	\brief Фильтр событий
	 *	\param obj - источник события
	 *	\param ev - событие
	 *	\return Флаг обработки события
	 */
	bool eventFilter(QObject *obj, QEvent *ev);
private:
	///Панель управления
	control_group* cg;
	///Флаг перехода из автоматического режима
	bool from_am;
	///Указатель на главное окно приложения
	QWidget* mainWidget;
	///Настройки программы
	const ClientOptions* op;
	///Флаг выполнения одиночной директивы
	bool alone_command;
	///Подтверждение выполнения команды
	bool confirm_msg;
	///Флаг исполнения
	bool executed;
	///Текущий индекс исполняемой директивы
	int ec_ind;
	///Индекс инкрементирования директив, подлежащих выполению 
	int increment;
	///Текущий индекс редактируемой комманды(из очереди)
	int currentEditCommandFromQueue;
	///Очередь директив на исполнение
	QList<CCommand*> commandQueue;
	///Настройка графического интерфейса страницы
	DialogPage_ui ui;
	///Таймер запуска исполнения директив
	QTimer* exe_timer;
	///Таймер с интервалом в 1 секунду (для обновления времени задержки)
	QTimer* update_timer;
	/**
	*	\brief Функция создания пустой директивы
	*	Параметры директивы доступны для редактирования в таблице.
	*/
	bool makeEmptyCommand(CCommand& command);
	/**
	*	\brief Выдает текущий индекс директивы, подлежащей выполнению(выделенной в очереди)
	*	\param ind_list - список всех подлежащих выполнению джиректив
	*	\return Текущей номер директивы в очереди
	*/
	int getCurrentCommandIndex(QList<int>& ind_list = QList<int>());
signals:
	/**
	*	\brief Сигнал вкл/выкл кнопок "Сохранить", "Загрузить"
	*	\param status - флаг включения
	*/
	void changeButtonsStatus(bool status);
	/**
	*	\brief Сигнал вкл/выкл кнопки "Возврат к процессу"
	*	\param status - флаг включения
	*/
	void retBtnStatus(bool status);
	/**
	*	\brief Сигнал смены режима работы кнопки запуска(запустить/остановить исполнение)
	*	\param status - флаг включения
	*/
	void changeExeBtnStatus(bool status);
public slots:
	/**
	*	\brief Отображение/блокирование вывода сообщений
	*	Основная задача блокировать вывод сообщений неактивной вкладки окна вывода сообщений и отобажать сообщения если вклалдка 
	*	\param show - флаг отображения сообщений
	*/
	void showLogs(bool show);
	/**
	*	\brief Блокирование запуска исполнения
	*	\param enabled - флаг блокировки исполнения
	*/
	void blockExe(bool enabled);
	/**
	*	\brief Установка флага перехода из автоматического режима
	*/
	void setAmMModeFlag()
	{
		from_am = true;
	}
	/**
	*	\brief Снятие подсветки команды из очереди
	*/
	void clearCommandHighlighting();
	/**
	*	\brief Смена позиций директив в очереди
	*	\param old_ind - индекс предыдущей позиции
	*	\param new_ind - индекс новой позиции
	*/
	void shiftCommands(int old_ind, int new_ind);
	/**
	*	\brief Переключение активного состояния страницы на дерево модулей
	*/
	void focusToTree(){ui.setFocusToTree();}
	/**
	*	\brief Обаботка сигнала необходимости вывода на экран окна для ввода матрицы
	*	\param param - параметр, для которого вводится матрица
	*	\param value - предыдущее значение параметра
	*	\param control_val - управляющее значение
	*/
	void showTable(com_param* param, QVariant value, QString control_val);
	/**
	*	\brief Обработка редактирования времени выполнения диретивы из таблицы
	*	\param row - номер строки в таблице очереди
	*/
	void exeTimeChanged(int row);
	/**
	*	\brief Завершение выполнения директив
	*	Запускает выполнение следующей директивы, если осталишь еще не исполненные
	*/
	void finishComExec();
	/**
	*	\brief Функция обновления времени задержки директивы 
	*/
	void updateCommandDelayTime();
	/**
	*	\brief Функция обработки нажатия кнопки "Выполнить"
	*/
	void exe_btn_clicked();
	/**
	*	\brief Функция постановки директивы в очередь
	*/
	void add_btn_clicked();
	/**
	*	\brief Функция удаления директивы из очереди
	*/
	void del_btn_clicked();
	/**
	*	\brief Функция удаления всех директив из очереди
	*/
	void clear_btn_clicked();
	/**
	*	\brief Функция исполнения директивы
	*	\param command - директива
	*/
	void executionCommand(CCommand* command = NULL);
	/**
	*	\brief Функция сохранения очереди директив
	*/
	void save_btn_clicked();
	/**
	*	\brief Функция загрузки очереди директив
	*/
	void load_btn_clicked();
	/**
	*	\brief Возврат к процессу автоматического режима
	*/
	void return_btn_clicked();
	/**
	*	\brief Функция обработки двойного нажатия на элемент списка модулей
	*	\param index - ссылка на индекс в модели средства отображения
	*/
	void modules_list_item_doubleclicked(const QModelIndex &index);
	/**
	*	\brief Функция обработки одинарного нажатия на элемент списка модулей
	*	\param index - ссылка на индекс в модели средства отображения
	*/
	void modules_list_item_clicked(const QModelIndex &index);
	/**
	*	\brief Функция обработки одинарного нажатия на элемент дерева модулей
	*	\param index - ссылка на индекс в модели средства отображения
	*/
	void tree_item_clicked(const QModelIndex &index);
	/**
	*	\brief Функция обработки двойного нажатия на элемент дерева модулей
	*	\param index - ссылка на индекс в модели средства отображения
	*/
	void table_item_doubleclicked(const QModelIndex &index);
	/*
	*	\brief Функция обработки изменений таблицы редактирования параметров
	*	\param model - модель элементов
	*	\param index - ссылка на индекс в модели средства отображения
	*/
	void commandDataChange(QAbstractItemModel* model, const QModelIndex& index);
	/*
	*	\brief Обработка выбора директивы из меню поиска
	*	\param com_name - имя выбранной директиы
	*/
	void finishSearh(QString com_name);
};

#endif