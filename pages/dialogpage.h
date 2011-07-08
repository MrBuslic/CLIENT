#ifndef DIALOGPAGE_H
#define DIALOGPAGE_H
#ifdef _WIN32
/**********/
#include <windows.h>
#define START_TIME(x) LARGE_INTEGER t_A##x,t_B##x,t_C##x; double t_d##x;QueryPerformanceFrequency(&t_C##x); QueryPerformanceCounter(&t_A##x);
#define END_TIME(x) QueryPerformanceCounter(&t_B##x);t_d##x = (double)(t_B##x.QuadPart - t_A##x.QuadPart);t_d##x /= t_C##x.QuadPart;
/**********/
#else
#include <time.h>
#define START_TIME(x) timeval st_##x,en_##x;gettimeofday(&st_##x,NULL);
#define END_TIME(x) double t_d##x;gettimeofday(&en_##x,NULL);t_d##x = (en_##x.tv_sec - st_##x.tv_sec) + (en_##x.tv_usec - st_##x.tv_usec)/1000000.0;
#endif


#include "base_page.h"
#include "DialogPage_ui.h"

/**
 *	\brief Страница диалогового режима работы СПО МКПА
 */
class DialogPage : public base_page
{
	Q_OBJECT
public:
    DialogPage(QWidget *parent = 0);
private:
	int currentEditCommandFromQueue;
	//CProcess* singleCommand;
	bool editQueueCommand;
	///Очередь директив на исполнение
	QList<CProcess*> commandQueue;
	///Настройка графического интерфейса страницы
	DialogPage_ui ui;
	///Таймер запуска исполнения директив
	QTimer* exe_timer;
	///Таймер с интервалом в 1 секунду (для обновления времени задержки)
	QTimer* update_timer;
	void makeEmptyCommand();
signals:
	void changeButtonsStatus();
public slots:
	/**
	*	\brief Функция обновления времени задержки директивы 
	*/
	void updateCommandDelayTime();
	/**
	*	\brief Функция обработки нажатия кнопки "Выполнить"
	*/
	void exec_btn_clicked();
	/**
	*	\brief Функция постановки директивы в очередь
	*/
	void add_btn_clicked();
	/**
	*	\brief Функция очистки очереди
	*/
	void clear_btn_clicked();
	/**
	*	\brief Функция удаления директивы из очереди
	*/
	void del_btn_clicked();
	/**
	*	\brief Функция обработки двойного нажатия на элемент списка модулей
	*	\param index - ссылка на индекс в модели средства отображения
	*/
	//TEST
	void save_btn_clicked();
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
	void table_item_doubleclicked(const QModelIndex& index);
	void commandDataChange();
	/**
	*	\brief Функция исполнения директивы
	*/
	void executionCommand();
};

#endif