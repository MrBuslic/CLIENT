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
	/**
	*	\brief Конструктор класса control_base
	*	\param parent - родительский графический объект
	*	\param options - настройки программы
	*	\param _exe_str - название кнопки исполнения очереди
	*	\param _stop_str - название кнопки останова исполнения
	*/
	control_base(QWidget *parent, const ClientOptions* options, QString _exe_str="", QString _stop_str="");
	~control_base(){};
	/**
	*	\brief Смена состояния кнопки исполнения
	*	\param status - состояние кнопки(true - доступны, false - блокирована) 
	*/
	void changeExeBtnStatus(bool status);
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
	///Родительский графический элемент
	QWidget* main_widget;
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
	*	\brief Блокирование кнопок исполнения
	*	Зашита от повторного запуска исполнения из другого режима.
	*	\param enable - состояние кнопок(true - доступны, false - блокирована) 
	*/
	void blockExeButtons(bool enable);
	/**
	*	\brief Врерменное блокирование кнопки исполнения
	*	Зашита от повторного нажатия.
	*/
	void temporaryDisableExeBtn();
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
	/**
	*	\brief Конструктор класса control_group
	*	\param parent - родительский графический объект
	*	\param options - настройки программы
	*/
	control_group(QWidget *parent, const ClientOptions* options);
	~control_group(){};
private:
	///Настройки программы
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
	/**
	*	\brief Конструктор класса control_group_auto
	*	\param parent - родительский графический объект
	*	\param options - настройки программы
	*/
	control_group_auto(QWidget *parent, const ClientOptions* options);
	~control_group_auto(){};
private:
	///Настройки программы
	const ClientOptions* op;
	///Кнопка отладки выделенных процессов
	QPushButton *debug_btn;
	///Кнопка проверки на наличие синтаксических ошибок 
	QPushButton *check_btn;
public slots:
	/**
	*	\brief Блокирование кнопок исполнения
	*	Зашита от повторного запуска исполнения из другого режима.
	*	\param enable - состояние кнопок(true - доступны, false - блокирована) 
	*/
	void blockExeButtons(bool enable);
	/**
	*	\brief Смена состояния кнопки отладки
	*	\param enable - состояние кнопки(true - доступны, false - блокирована) 
	*/
	void setDebugEnabled(bool enable);
	/**
	*	\brief Смена состояния кнопки исполнения и отладки
	*	\param enable - состояние кнопки(true - доступны, false - блокирована) 
	*/
	void setQueueOptionsButtonsStatus(bool enable);
	/**
	*	\brief Обновление комбинаций "горячих" клавиш специальных кнопок
	*/
	void updateHotKeys();
};

