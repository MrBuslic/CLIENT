#ifndef DIALOGPAGE_H
#define DIALOGPAGE_H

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
	QTime tmp_time;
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
	/**
	*	\brief Функция создания пустой команды
	*	Параметры команды доступны для редактирования в таблице.
	*	Если очередь пуста команда, добавляется в очередь
	*/
	bool makeEmptyCommand();
signals:
	void changeButtonsStatus(bool status);
	void updateRadioState();
	void retBtnStatus(bool status);
public slots:
	void showTable(com_param* param,QVariant value);
	void finishComExec();
	void updateLogsMode(QString text);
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
	*	\brief Функция исполнения директивы
	*/
	void executionCommand();
	/**
	*	\brief Функция сохранения очереди директив
	*/
	void save_btn_clicked();
	/**
	*	\brief Функция загрузки очереди директив
	*/
	void load_btn_clicked();
	/**
	*	\brief Функция поиска директивы
	*/
	void search_btn_clicked();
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
	*/
	void commandDataChange();
	void search_list_item_clicked(const QModelIndex &index);
};

#endif