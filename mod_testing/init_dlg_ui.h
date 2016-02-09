
#ifndef INIT_DLG_UI_H
#define INIT_DLG_UI_H

#include <QtWidgets>
#include <QDialog>
#include "../additional_thread/itc_object.h"
/**
 *	\brief Реализация интерфейса пользователя диалога инициализации устройств МКПА 
 *	
 *	
 */
class init_dlg_ui
{
public:
	/**
	*	\brief Конструктор класса init_dlg_ui
	*	\param host - родительский графический объект
	*/
	init_dlg_ui(QDialog* host);
	~init_dlg_ui();
	/**
	 *	\brief Настройка графического интерфейса
	 *
	 *	Создаются все графические элементы управления. Производится настройка размеров и поведения.
	 */
	void setUpDialog();

	/**
	 *	\brief Создание и инициирование отображения процесса тестирования
	 *
	 *	Создаются элементы управления отвечающие за отображение процесса тестирования заданного количества модулей (устройств)
	 *	\param num_modules - общее количество модулей(устройств) подлежащих тестированию
	 */
	void TestStarted(int num_modules);
	/**
	 *	\brief Извещение о завершении Nго теста
	 *
	 *	Элементы управления формы, отвечающие за отображение процесса тестирования уведомляются, что Nое устройство протестировано
	 *	\param N - индекс протестированного устройства
	 *	\param msg - сообщение с результатом теста
	 */
	void NthTestFinished(int N, QString msg);
	/**
	 *	\brief Убирает функцию настройки при повторном вызове(с панель управления) диалога 
	 */
	void deleteInitBtn();
	/**
	 *	\brief Отображает результат последнего теста устройства
	 *	\param text - результат теста устройства
	 */
	void addTestLog(const QString& text);
	/**
	 *	\brief Доступность функции настройки
	 *	\return Доступность функции настройки
	 */
	bool initBtnIsHide();
	void testFinished();
private:
	///Название предприятия
	QLabel* center_label;
	///Кнопка начала тестирования
	QPushButton* test_button;
	///Кнопка выбора устройств для тестирования
	QPushButton* test_options_button;
	///Кнопка пропуска тестов
	QPushButton* init_button;
	///Поле отображения результатов тестов
	QListView* test_res_view;
	///Список сообщений с информацией о процессе тестирования устройств
	QStandardItemModel* test_res_model;
	///Индикатор процесса выполнения тестов
	QProgressBar *progressBar;
private:
	///Родительское окно
	QDialog* host_widget;

};
#endif