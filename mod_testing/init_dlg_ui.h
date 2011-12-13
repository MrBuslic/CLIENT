#ifndef INIT_DLG_UI_H
#define INIT_DLG_UI_H

#include <QtGui>
#include <QDialog>
#include "../additional_thread/execThread.h"
/**
 *	\brief Реализация интерфейса пользователя диалога инициализации устройств МКПА 
 *	
 *	
 */
class init_dlg_ui
{
public:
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
	 */
	void NthTestFinished(int N,QString msg);
	void deleteInitBtn();
	void setLogLabelText(const QString& text){status_lab->setText(text);}
private:
	QPushButton* test_button;
	QPushButton* test_options_button;
	QPushButton* init_button;
	QLabel *status_lab;
	QProgressBar *progressBar;
private:
	QDialog* host_widget;

};
#endif