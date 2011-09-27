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
	///Подтверждение выполнения команды
	bool noNotification;
	bool executed;
	int ec_ind;
	QTime tmp_time;
	int currentEditCommandFromQueue;
	bool editQueueCommand;
	///Очередь директив на исполнение
	QList<CCommand*> commandQueue;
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
	void retBtnStatus(bool status);
	void changeExeBtnStatus();
public slots:
	void showTable(com_param* param,QVariant value);
	void exeTimeChanged(int row);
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
	*	\brief Функция возврата в автоматический режим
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
	*/
	void commandDataChange();
	void finishSearh(QString str);
};

#endif