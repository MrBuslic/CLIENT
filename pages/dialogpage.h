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
	///Настройка графического интерфейса страницы
	DialogPage_ui ui;
public slots:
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
};

#endif