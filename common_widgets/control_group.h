#pragma once

#include <QtCore>
#include <QtGui>
#include "../client_options.h"
/**
 *!\class control_base
 * \brief Панель управления
 *
 * Содержит общие кнопки,управляющие процессом работы, для всех панелей управления
 */
class control_base : public QGroupBox
{
	Q_OBJECT
public:
	///Конструктор класса control_base
	control_base(QWidget *parent,const ClientOptions* options, QString _exe_str="",QString _stop_str="");
	~control_base(){};
protected:
	/**
	*	\brief Возвращает указатель на кнопку запуска/остановки исполнения
	*	\return Указатель на кнопку запуска/остановки исполнения
	*/
	QPushButton* get_exe_btn() const{return exe_btn;}
	/**
	*	\brief Возвращает указатель на кнопку добавления выделенных элементов в очередь
	*	\return Указатель на кнопку добавления выделенных элементов в очередь
	*/
	QPushButton* get_add_btn() const{return add_btn;}
	/**
	*	\brief Возвращает указатель на кнопку удаления выделенных элементов из очереди
	*	\return Указатель на кнопку удаления выделенных элементов из очереди
	*/
	QPushButton* get_del_btn() const{return del_btn;}
	/**
	*	\brief Возвращает указатель на кнопку очистки очереди
	*	\return Указатель на кнопку очистки очереди
	*/
	QPushButton* get_clear_btn() const{return clear_btn;}
	/**
	*	\brief Обновление комбинаций "горячих" клавиш базовых кнопок
	*/
	void updateBaseHotKeys();
private:
	///Настройки программы
	const ClientOptions* op;
	///Кнопка запуска/остановки исполнения
	QPushButton *exe_btn;
	///Кнопка добавления выделенных элементов в очередь
    QPushButton *add_btn;
	///Кнопка удаления выделенных элементов из очереди
    QPushButton *del_btn;
	///Кнопка очистки очереди
	QPushButton *clear_btn;
	///Название кнопки запуска
	QString exe_str;
	///Название кнопки остановки
	QString stop_str;

public slots:
	/**
	*	\brief Смена состояния клавиши исполнения
	*/
	void changeExeBtnStatus(bool status);
};

/**
 *!\class control_group
 * \brief Панель управления диалогового режима
 *
 * Содержит кнопки,управляющие процессом работы с директивами диалогового режима
 */
class control_group : public control_base
{
	Q_OBJECT
public:
	///Конструктор класса control_group
	control_group(QWidget *parent, const ClientOptions* options);
	~control_group(){};
private:
	const ClientOptions* op;
	///Кнопка возрата к процессу автоматического режима
    QPushButton *return_btn;
	///Кнопка сохранения таблицы очереди директив в файл
    QPushButton *save_btn;
	///Кнопка загрузки таблицы очереди директив из файла
    QPushButton *load_btn;
public slots:
	/**
	*	\brief Вкл/выкл кнопок загрузки и сохранения
	*	\param status - флаг включения
	*/
	void changeButtonsStatus(bool status);
	/**
	*	\brief Обновление комбинаций "горячих" клавиш специальных кнопок
	*/
	void updateHotKeys();
};

/**
 *!\class control_group_auto
 * \brief Панель управления автоматического режима
 *
 * Содержит кнопки,управляющие процессом работы с процессами автоматического режима
 */
class control_group_auto : public control_base
{
	Q_OBJECT
public:
	///Конструктор класса control_group_auto
	control_group_auto(QWidget *parent, const ClientOptions* options);
	~control_group_auto(){};
private:
	const ClientOptions* op;
	///Кнопка отладки выделенных процессов
	QPushButton *debug_btn;
	///Кнопка проверки на наличие синтаксических ошибок 
	QPushButton *check_btn;
public slots:
	/**
	*	\brief Изменение статуса кнопки отладки
	*/
	void setDebugEnabled(bool enable);
	/**
	*	\brief Изменения статуса кнопок исполнения и отладки
	*/
	void setQueueOptionsButtonsStatus(bool enable);
	/**
	*	\brief Обновление комбинаций "горячих" клавиш специальных кнопок
	*/
	void updateHotKeys();
};

