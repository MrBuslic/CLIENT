#ifndef CONFIGDIALOG_H
#define CONFIGDIALOG_H

#include "confdlg_ui.h"
#include "../logs/logs_model.h"
#include "../logindialog.h"
#include "../mod_testing/init_dialog.h"
/**
 *!\class ConfigDialog
 *	\brief Главное окно приложения
 *
 *	Главное окно содержит список режимов и предоставляет возможность их(режимов) смены.
 */
class ConfigDialog : public QWidget
{
      Q_OBJECT

		///Опеределение глобального идентификатора класса
    Q_CLASSINFO("ClassID",     "{BB0139D6-F911-4498-B53D-56CD9FEFAA4D}")
		///Опеределение глобального идентификатора интерфейса
    Q_CLASSINFO("InterfaceID", "{8CAF5142-5A33-4278-8A8A-42E7736D24DA}")
	///Опеределение глобального идентификатора интерфейса асинхронного взаимодействия
	Q_CLASSINFO("EventsID",    "{6F57752F-0C91-4042-9CB5-DA8B7F2BE97C}")
	///Указание о необходимости регистрации объекта
    Q_CLASSINFO("RegisterObject", "yes")
public:
	/**
	*	\brief Конструктор класса ConfigDialog
	*	\param options - настройки программы
	*	\param parent - родительский графический объект
	*/
    ConfigDialog(ClientOptions* options = 0, QWidget* parent = 0);
	///Настройка графического интерфейса главного окна
	confdlg_ui ui;
	void makeConnectsToRemoteController(QObject* rem_ctrl);
private	:
	bool block_testing;
	bool confirm_msg;
	///Флаг необходимости вывода окна аутентификации оператора
	bool askLogin;
	/**
	 *	\brief Указатель на текущего родителя всплывающих окон
	 *	 Переключается с текущего окна на окно отладчика.
	 *	Решает проблемы сворачивания окна отладчика при появлении всплываюшего окна.
	 */
	QWidget* parentForToastMsg;
protected:
	/**
	*	\brief Обработка закрытия главного окна
	*	При закрытии окна подается сигнал на закрытие всех файлов редактора
	*	\param ev - событие
	*/
	void closeEvent(QCloseEvent *ev);
signals:
	/*
	* \brief Сигнал перехода из автоматического режима в диалоговый
	*/
	void fromAMMode();
	/*
	* \brief Сигнал закрытия диалоговых окон: ввода данных и множественного выбора
	*/
	void closeUserDialogs();
	/*
	* \brief Сигнал закрытия файлов редактора с возможностью отмены
	* \param flag - возвращаемый флаг подтвержения закрытия(false - отменить закрытие)
	*/
	void closeEditorFiles(bool& flag);
	/*
	* \brief Сигнал обновления архивов
	*/
	void updateArchiveList();
	/*
	* \brief Сигнал обновления настроек
	*/
	void updateOptions();
	/*
	* \brief Сигнал обновления списка ИОК
	*/
	void updateTree();
	/*
	* \brief Сигнал изменения активного состояния дерева директив диалогового режима
	*/
	void focusToTree();
	/**
	*	\brief Сигнал принудительного перехода на страницу редактора с последующей проверкой переданных файлов на ошибки
	*	\param filesWithErrors - список файлов с ошибками
	*/
	void filesToEditor(QVariantMap filesWithErrors);
	/**
	*	\brief Сигнал изменения комбинаций "горячих клавиш"
	*/
	void hotkeysChanged();
	void editorFontChanged();
public slots:
	void returnSrvSettings();
	/**
	 *	\brief Блокировка исполнения из страниц режимов
	 *	 При запуске исполнения(отладки) в одном из режимов блочится исполнение(отладка) в других.
	 *	\param blocked - флаг блокировки исполнения
	 */
	void blockPages(bool blocked);
	/**
	*	\brief Смена флага повторного вывода окна аутентицикации при переходе в Архив
	*	\param login_flag - флага повторного вывода окна аутентицикации
	*/
	void changeLoginFlag(bool login_flag);
	/**
	*	\brief Отображение сообщения об изменении статуса устройства
	*	\param device - устройство
	*	\param state - состояние устройства
	*/
	
	void showToastMsg(QString device, QString state);
	/**
	*	\brief Задание родительского графического объекта всплывающему окну со статусом устройств
	*	\param parent - родительский графический объект
	*/
	void changeToastMsgParent(QWidget* _parent);
	/**
	*	\brief Установление активного состояния в графический объект выбора страницы
	*/
	void setFocusToStackWidget()
	{
		ui.setFocusToStackWidget();
	}
	/**
	*	\brief Зажата кнопка аварийной остановки
	*/
	void emergency_btn_pressed();
	/**
	*	\brief Смена страницы пользовательского интерфейса
	*	\param page_ind - индекс страницы
	*/
	void toPage(int page_ind);
	/**
	*	\brief Смена режима работы
	*	Меняет режим исполнения и переходит на страницу с заданным режимом
	*	\param exe_mode - режим работы
	*/
	void changeMode(int exe_mode);
	 /**
	 *	\brief Тестирование МКПА после запуска
	 *
	 */
	void initTest();
	void reconfigTest();
	/**
	 *	\brief Обработка переключения режима
	 *	
	 *	При нажатии на пиктограммы режимов происходит их переключение. #changePage обрабатывает нажатие на пиктограмму и обеспечивает корректное переключение режима.
	 *	\param current - устанавливаемая страница режима
	 *	\param previous - предыдущая страница режима
	 */
	void changePage(QListWidgetItem *current, QListWidgetItem *previous);


	void emergency_btn_dbl_clicked();
};



#endif
