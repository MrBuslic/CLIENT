#ifndef AUTOPAGE_H
#define AUTOPAGE_H
#include "AutoPage_ui.h"
#include "base_page.h"
#include <QScriptEngine>
#include <QScriptEngineDebugger>
#include "../client_options.h"
///Список сокращений
///МИИП - мехнизм исполнения интерпретируемой программы
///ИОК - программа \"Информационное обеспечение контроля (испытаний) БКУПИ\"

/**
 *!\class AutoPage
 *	\brief Механизм управления страницей автоматического режима
 *	
 */
class AutoPage: public base_page
{
	Q_OBJECT
public:
	/**
	*	\brief Конструктор класса AutoPage
	*	\param options - настройки программы
	*	\param parent - родительский графический объект
	*/
	AutoPage(const ClientOptions* options, QWidget* parent = 0);
	/// Деструктор класса AutoPage
	~AutoPage(){}
	/**
	*	\brief Отладка файла
	*	\param fileName - имя файла
	*	\param parent - родительский графический объект
	*	\param deb - отладчик
	*	\param op - настройки программы
	*	\param restart - флаг необходимости перезапуска
	*/
	static void debugFile(const QString& fileName, QWidget* toastMsgParent, QWidget* parent, QScriptEngineDebugger& deb, const ClientOptions* op, bool& restart);
	/**
	 *	\brief Добавление окна журнала и протокола в отладчик
	 *	\param _debugger - отладчик
	 *	\param options - настройки программы
	 */
	static void addLogWindowToDebugger(QScriptEngineDebugger* _debugger, const ClientOptions* options);
private:
	///Панель управления
	control_group_auto* cga;
	/**
	*	\brief Выдает текущий индекс процесса, подлежащей выполнению(выделенной в очереди)
	*	\param ind_list - список всех подлежащих выполнению процессов
	*	\return Текущей номер процесса в очереди
	*/
	int getCurrentCommandIndex(QList<int>& ind_list = QList<int>());
	///Дата и время начала исполнения ИОК
	QDateTime proc_start_date_time;
	///Настройки программы
	const ClientOptions* op;
	///Флаг необходимости перезапуска отладчика
	bool needRestart;
	///Подтверждение выполнения очереди ИОК
	bool confirm_msg;
	///Флаг исполнения
	bool executed;
	///Флаг ошибок при исполнении
	bool isNormal;
	///Текущий индекс ИКФ
	int ec_ind;
	///Индекс инкрементирования процессов, подлежащих выполению 
	int increment;
	///Список сообщений протокола за время исполнения ИОК
	QStringList dataListForProtocol;
	///Очередь процессов на исполнение
	QList<boost::shared_ptr<CProcess> > processQueue;
	///Настройка графического интерфейса страницы
	AutoPage_ui ui;
	///Таймер запуска исполнения ИОКа
	QTimer* exe_timer;
	///Таймер с интервалом в 1 секунду (для обновления времени задержки)
	QTimer* update_timer;
	///Указатель на главное окно приложения
	QWidget* mainWidget;
	/**
	 *	\brief Создание файла протокола ИОК
	 *	\param processPath - полное имя ИОК
	 */
	void makeAutoProtocolFile(const QString& processPath);
	/**
	 *	\brief Добавление протокола ИОК в БД
	 *	\param dt - дата и время
	 *	\param fname - имя файла
	 *	\param in_path - внутренний путь
	 */
	void makeInputQueryToDB(QString dt, QString fname, QString in_path);
signals:
	/**
	*	\brief Сигнал вкл/выкл кнопки "Отладить"
	*	\param status - флаг включения
	*/
	void debugStatusChanged(bool status);
	/**
	*	\brief Сигнал смены режима работы кнопки запуска(запустить/остановить исполнение)
	*/
	void changeExeBtnStatus(bool status);
	/**
	*	\brief Сигнал изменения статуса кнопок исполнения и отладки
	*	Во время отладки кнопки блокируются.
	*	\param status - флаг включения
	*/
	void chgQueueOptionsButtonsStatus(bool status);
public slots:
	/**
	*	\brief Отображение/блокирование вывода сообщений
	*	Основная задача блокировать вывод сообщений неактивной вкладки окна вывода сообщений и отобажать сообщения если вклалдка 
	*	\param show - флаг отображения сообщений
	*/
	void showLogs(bool show);
	/**
	*	\brief Блокирование запуска исполнения(отладки)
	*	\param enabled - флаг блокировки исполнения(отладки)
	*/
	void blockExe(bool enabled);
	/**
	*	\brief Выделение процесса как текущего в дереве отображения процессов исполнения
	*	Если процесс отсутствует, то он добавляется в дереве как подпроцесс и выделяется как текущий
	*/
	void currentExecProcess(QString name);
	/**
	*	\brief Возвращение выделения на родительский элемент текущего выделенного процесса в дереве отображения процессов исполнения
	*/
	void returnToPreviousEP();
	/**
	*	\brief Закрытие диалоговый окон
	*	 Закрывает окно множественного выбора и окно для ввода данных
	*/
	void closeUserDialogs();
	/**
	*	\brief Создание окна множественного выбора
	*	\param text - текст сообщения
	*	\param vals - список значений
	*/
	void makeChoiceDlg(QString text, QStringList vals);
	/**
	*	\brief Смена позиций ИОКов в очереди исполнения
	*	\param old_ind - индекс предыдущей позиции
	*	\param new_ind - индекс новой позиции
	*/
	void shiftCommands(int old_ind, int new_ind);
	/**
	*	\brief Запуск отладчика занова
	*/
	void restartDebugger();
	/**
	*	\brief Обработка изменения времени ожидания исполнения оператором
	*	\param row - номер строки в таблице очереди
	*/
	void exeTimeChanged(int row);
	/**
	*	\brief Завершение исполнения ИОКа
	*	Формирует файл протокол ИОКа.
	*	Запускает на исполнение следующий ИОК, если осталсь еще не исполненные
	*	\param stopped - флаг принудительного завершения исполнения
	*/
	void finishComExec(bool stopped);
	/**
	*	\brief Функция обновления времени задержки ИОКа
	*/
	void updateCommandDelayTime();
	/**
	*	\brief Обработка сигнла об ошибке исполнения на сервере. Появляется по команде выбора альтернативы
	*	Выдает меню со списком альтернатив.
	*	\param error - сообщение об ошибке
	*/
	void serverError(const QString& error);
	/**
	*	\brief Создает объект процесса и добавляет его в очередь процессов
	*	\param name - сокращенное имя ИОКа(без расширения)
	*	\param path - полное имя ИОКа
	*/
	void makeProcess(QString name, QString path);
	/**
	*	\brief Запуск процесса(ИОК) на исполнение
	*/
	void startExeProcess();
	/*
	* \brief Исполнение процесса(ИОК)
	*	Проверка на наличие ошибок:
	*	- при отсутствии передача данных для исполнения в поток ИКФ
	*	- вывод сообщений об ошибках в протокол
	*/
	void executionFile();
	/*
	* \brief Обновление списка процессов
	*/
	void updateTree();
	/**
	*	\brief Вызов сигнала вкл/выкл кнопки "Отладить"
	*	Если исполнение начало выключить кнопку, 
	*	иначе, при наличие хотя бы одной выделенного процесса из очереди, включить
	*/
	void setDebugStatus();
	/**
	*	\brief Открытие отлаживаемого процесса в редакторе
	*	\param fileName - имя файла
	*/
	void debuggerFileToEditor(const QString& fileName);
	/**
	*	\brief Функция обработки нажатия кнопки "Выполнить"
	*	Запускает на выполнение процессы из очереди. Если очередь процессов пуста,
	*	то выполняет выделенные в дереве процессов.
	*/
	void exe_btn_clicked();
	/**
	*	\brief Функция постановки процесса в очередь
	*/
	void add_btn_clicked();
	/**
	*	\brief Функция очистки очереди
	*/
	void del_btn_clicked();
	/**
	*	\brief Функция удаления всех процессов из очереди
	*/
	void clear_btn_clicked();
	/**
	*	\brief Функция проверки скриптов
	*	Передает список файлов редактору и переходит на страницу с ним
	*/
	void check_btn_clicked();
	/**
	*	\brief Функция удаления директивы в очереди
	*/
	void debug_btn_clicked();
	/**
	*	\brief Обработка двойного нажатия на элемент списка результатов выполнения
	*	\param index - ссылка на индекс в модели средства отображения
	*/
	void recent_list_item_doubleclicked(const QModelIndex &index);
	/**
	*	\brief Обработка нажатия на элемент списка результатов выполнения
	*	\param index - ссылка на индекс в модели средства отображения
	*/
	void recent_list_item_clicked(const QModelIndex &index);
	/**
	*	\brief Обработка двойного нажатия на элемент списка ИОК
	*	\param index - ссылка на индекс в модели средства отображения
	*/
	void tree_item_doubleclicked(const QModelIndex &index);
	/**
	*	\brief Обработка нажатия на элемент списка ИОК
	*	\param index - ссылка на индекс в модели средства отображения
	*/
	void tree_item_clicked(const QModelIndex &index);
	/**
	*	\brief Добавление сообщения протокола в список сообщений протокола за время исполнения одного ИОКа
	*	\param line - сообщение протокола
	*/
	void addLineToProtocolList(QString line);
	/**
	*	\brief Завершение выбора в окне множественного выбора
	*	\param btn - указатель на кнопку
	*/
	void finishChoiceDlg(QAbstractButton* btn);
};



#endif