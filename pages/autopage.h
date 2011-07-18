#ifndef AUTOPAGE_H
#define AUTOPAGE_H

#include "AutoPage_ui.h"
#include "base_page.h"
#include <QScriptEngine>
class AutoPage: public base_page
{
	Q_OBJECT
public:
	AutoPage(QWidget* parent=0);
private:
	QScriptEngine* engine;
	///Очередь процессов на исполнение
	QList<Process*> processQueue;
	///Настройка графического интерфейса страницы
	AutoPage_ui ui;
	///Таймер запуска исполнения процессов
	QTimer* exe_timer;
signals:
	void changeButtonsStatus();
public slots:
	/**
	*	\brief Функция исполнения директивы
	*/
	void executionProcess();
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
	void debug_btn_clicked();
	/**
	*	\brief Функция обработки двойного нажатия на элемент списка модулей
	*	\param index - ссылка на индекс в модели средства отображения
	*/
	void modules_list_item_doubleclicked(const QModelIndex &index);
	/**
	*	\brief Функция обработки двойного нажатия на элемент дерева модулей
	*	\param index - ссылка на индекс в модели средства отображения
	*/
	void tree_item_doubleclicked(const QModelIndex &index);
	void tree_item_clicked(const QModelIndex &index);
};



#endif