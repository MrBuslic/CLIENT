#ifndef AUTOPAGE_H
#define AUTOPAGE_H
#include "AutoPage_ui.h"
#include "base_page.h"
#include <QScriptEngine>
#include <QScriptEngineDebugger>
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
	///Конструктор класса AutoPage
	AutoPage(QWidget* parent=0);
	~AutoPage()
	{
		if(debugger != NULL)
			delete debugger;
		if(engine != NULL)
			delete engine;
	}
private:
	///Подтверждение выполнения команды
	bool noNotification;
	///Указатель на главное окно
	QObject* parentPtr;
	///Флаг исполнения
	bool executed;
	///Флаг ошибок при исполнении
	bool isNormal;
	///Текущий индекс ИКФ
	int ec_ind;
	///Список сообщений протокола за время исполнения одного командного файла
	QStringList dataListForProtocol;
	///Отладчик МИИП
	QScriptEngineDebugger* debugger;
	///МИИП
	QScriptEngine* engine;
	///Очередь процессов требущих отладки
	QList<boost::shared_ptr<CProcess> > debugQueue;
	///Очередь процессов на исполнение
	QList<boost::shared_ptr<CProcess> > processQueue;
	///Настройка графического интерфейса страницы
	AutoPage_ui ui;
	///Таймер запуска исполнения процессов
	QTimer* exe_timer;
	///Таймер с интервалом в 1 секунду (для обновления времени задержки)
	QTimer* update_timer;
	/**
	 *	\brief Создание файла протокола командного файла
	 *	\param processPathe - полное имя командного файла
	 */
	void makeAutoProtocolFile(const QString& processPathe);
	/**
	 *	\brief Настройка и подключение отладчика к МИИП
	 *	\param eng - МИИП
	 */
	void createDebugger(QScriptEngine* eng);
signals:
	/**
	*	\brief Сигнал вкл/выкл кнопки проверки на ошибки
	*	\param status - флаг включения
	*/
	void changeCheckBtnStatus(bool status);
	/**
	*	\brief Сигнал вкл/выкл кнопки "Отладить"
	*	\param status - флаг включения
	*/
	void specialButtonsStatusChanged(bool status);
	/**
	*	\brief Сигнал смены режима работы кнопки запуска(запустить/остановить исполнение)
	*/
	void changeExeBtnStatus();
public slots:
	/**
	*	\brief Запуск отладчика занова
	*/
	void restartDebugger();
	/**
	*	\brief Блокировка/Разблокировки отлдачика
	*	\param block - флаг блокировки
	*/
	void setDebuggerBlock(bool block);
	/**
	*	\brief Обработка изменения времени ожидания исполнения оператором
	*	\param row - номер строки в таблице очереди
	*/
	void exeTimeChanged(int row);
	/**
	*	\brief Завершение исполнения командного файла
	*	Формирует файл протокол командного файла.
	*	Запускает на исполнение следующий командный файл, если осталишь еще не исполненные
	*	\param stopped - флаг принудительного завершения исполнения
	*/
	void finishComExec(bool stopped);
	/**
	*	\brief Функция обновления времени задержки командного файла 
	*/
	void updateCommandDelayTime();
	/**
	*	\brief Обработка сигнла об ошибке исполнения на сервере. Появляется по команде выбора альтернативы
	*	Выдает меню со списком альтернатив.
	*	\param error - сообщение об ошибке
	*/
	void serverError(const QString& error);
	/**
	*	\brief Обработка сигнал необходимости ввода данных,задание значения переменной(параметру), оператором (Автоматический режим)
	*	Выдает диалоговое окно для ввода данных
	*	\param text - информация о вводимом параметре
	*	\param name - имя параметра
	*	\param reg_limit - ограничения для параметра (задается в виде мини программы понятной МИИПу)
	*/
	void inputValue(const QString& text, const QString& name, const QString& reg_lim);
	/**
	*	\brief Создает объект процесса и добавляет его в очередь процессов
	*	\param name - сокращенное имя командного файла(без расширения)
	*	\param path - полное имя командного файла
	*/
	void makeProcess(QString name,QString path);
	/**
	*	\brief Запуск процесса(командного файла) на исполнение
	*/
	void startExeProcess();
	/*
	* \brief Исполнение процесса(командного файла)
	*	Проверка на наличие ошибок:
	*	- при отсутствии передача данных для исполнения в поток ИКФ
	*	- вывод сообщений об ошибках в протокол
	*/
	void executionFile();
	/*
	* \brief Обновление списка ИОК(командных файлов)
	*/
	void updateTree();
	/**
	*	\brief Вызов сигнала вкл/выкл кнопки "Отладить"
	*	Если исполнение начало выключить кнопку, 
	*	иначе, при наличие хотя бы одной выделенной команды из очереди, включить
	*/
	void setDebugStatus();
	/**
	*	\brief Открытие отлаживаемого командного файла в редакторе
	*	\param fileName - имя файла
	*/
	void debuggerFileToEditor(const QString& fileName);
	/**
	*	\brief Функция обработки нажатия кнопки "Выполнить"
	*/
	void exe_btn_clicked();
	/**
	*	\brief Функция постановки директивы в очередь
	*/
	void add_btn_clicked();
	/**
	*	\brief Функция очистки очереди
	*/
	void del_btn_clicked();
	/**
	*	\brief Функция удаления всех директив из очереди
	*/
	void clear_btn_clicked();
	/**
	*	\brief Функция проверки скриптов
	*	Передает список файлов редактору и переходит на страницу с ним
	*/
	void check_btn_clicked();
	/**
	*	\brief Функция удаления директивы из очереди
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
	*	\brief Добавление сообщения протокола в список сообщений протокола за время исполнения одного командного файла
	*	\param line - сообщение протокола
	*/
	void addLineToProtocolList(QString line);
};



#endif