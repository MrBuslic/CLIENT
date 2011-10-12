#ifndef INIT_DIALOG_H
#define INIT_DIALOG_H

#include "init_dlg_ui.h"
#include "testOptionsDialog.h"

#include "../AppServer.h"
#include "../MKPA_state.h"

class ask_reconnect : public QDialog
{
	Q_OBJECT

public:
	ask_reconnect(QWidget* parent = 0, QString msg = "");
private:
	QPushButton* continue_btn;
	QPushButton* reconnect_btn;
	QPushButton* cancel_btn;
	QLabel* msg_label;
};
/**
 *!\class init_dialog
 *	\brief Диалог инициализации устройств МКПА
 *
 *	Диалог предоставляет средства первичного тестирования аппаратуры МКПА. Есть возможность пропустить тестирование аппаратуры. 
 *	При необходимости на главной форме предусмотрена возможность повторного вызова данного диалогового окна
 */
class init_dialog : public QDialog
{
	Q_OBJECT

public:
	///Конструктор класса init_dialog
	init_dialog(QWidget* parent = 0);
	/**
	 *	\brief Скрыть функцию настройки при повторном вызове(с панель управления) диалога 
	 */
	void hideInitBtn(){ui.deleteInitBtn();}
protected:
	/**
	 *	\brief Отрисовка фонового рисунка
	 *	\param ev - описатель события отрисовки окна
	 */
public slots:
	/**
	 *	\brief Обработчик нажатия кнопки "Протестировать МКПА"
	 *	
	 *	На основе настроек #testOptionsDialog тестируются соответствующие модули МКПА.
	 *	Результаты тестирования попадают в синглтон #MKPA_state через обработчик сообщений от сервера #test_result.
	 */
	void test_mkpa();
	/**
	 *	\brief Обработчик нажатия кнопки "Вход без тестирования"
	 *
	 *	Работа СПО МКПА продолжается без тестирования аппаратных модулей МКПА. Повторно тестирование можно запустить из главной формы.
	 */
	void no_test_mkpa();
	/**
	 *	\brief Обработка нажатия кнопки "Настроить"
	 *
	 *	Вызов диалога #testDialog для настройки состава тестируемых модулей и устройств
	 */
	void test_options_mkpa();
	/**
	 *	\brief Обработка сообщений от сервера о результатах тестирования модулей
	 *
	 *	Производится обработка сообщения от сервера и запись текщуего состояния модулей и устройств в Журнал
	 *	\param module - идентификатор тестируемого модуля
	 *	\param device - идентификатор тестируемого устройства
	 *	\param Msg - сообщение с результатом тестирования устройства
	 */
	void test_result(QString module, QString device, QString Msg);
private:
	///Диалог настройки состава тестируемых модулей
	testOptionsDialog testDialog;
	///Настройка графического интерфейса диалога
	init_dlg_ui ui;
	///Индекс текущего теста
	int N;
};

#endif