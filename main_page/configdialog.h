#ifndef CONFIGDIALOG_H
#define CONFIGDIALOG_H

#include "confdlg_ui.h"
#include "../logs/logs_model.h"
#include "../logindialog.h"
/**
 *!\class ConfigDialog
 *	\brief Главное окно приложения
 *
 *	Главное окно содержит список режимов и предоставляет возможность их(режимов) смены.
 */
class ConfigDialog : public QWidget
{
    Q_OBJECT

public:
	/**
	*	\brief Конструктор класса ConfigDialog
	*	\param options - настройки программы
	*	\param parent - родительский графический объект
	*/
    ConfigDialog(ClientOptions* options, QWidget* parent = 0);
	//~ConfigDialog();
	///Настройка графического интерфейса главного окна
	confdlg_ui ui;
private	:
	///Флаг необходимости вывода окна аутентификации оператора
	bool askLogin;
	///Диалоговое окно аутентификации оператора в для доступа в Архив
	LoginDialog* login_dialog;
	/**
	 *	\brief Указатель на текущего родителя всплывающих окон
	 *	 Переключается с текущего окна на окно отладчика.
	 *	Решает проблемы сворачивания окна отладчика при появлении всплываюшего окна.
	 */
	QWidget* parentForToastMsg;
protected:
	void closeEvent(QCloseEvent *event);
signals:
	/*
	* \brief Сигнал закрытия диалоговых окон: ввода данных и множественного выбора
	*/
	void closeUserDialogs();
	/*
	* \brief Сигнал закрытия файлов редактора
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
	*	\brief Сигнал вкл/выкл кнопки "Возврат к процессу"
	*	\param status - флаг включения
	*/
	void retBtnStatus(bool status);
	/**
	*	\brief Сигнал принудительного перехода на страницу редактора с последующей проверкой переданных файлов на ошибки
	*	\param files - список файлов
	*/
	void filesToEditor(QVariantMap filesWithErrors);
	/**
	*	\brief Сигнал изменения комбинаций "горячих клавиш"
	*/
	void hotkeysChanged();
public slots:
	void changeLoginFlag(bool login_flag);
	void showToastMsg(QString device, QString state);
	/**
	*	\brief Задание родительского графического объекта всплывающему окну со статусом устройств
	*	\param parent - родительский графический объект
	*/
	void changeToastMsgParent(QWidget* _parent);
	/**
	*	\brief Установление активного состояния в графический объект выбора страницы
	*/
	void setFocusToStackWidget(){ui.setFocusToStackWidget();}
	/**
	*	\brief Зажать кнопку аварийной остановки
	*/
	void emergency_btn_pressed();
	/**
	*	\brief Отпустить кнопку аварийной остановки
	*/
	void emergency_btn_released();
	/**
	*	\brief Смена страницы пользовательского интерфейса
	*	\param page_ind - индекс страницы
	*/
	void toPage(int page_ind);
	/**
	*	\brief Смена режима "Автомат"/"Диалог"
	*	\param isAM - флаг текущего режима "Автомат"
	*/
	void changeMode(bool isAM);
	 /**
	 *	\brief Тестирование МКПА после запуска
	 *
	 */
	void initTest();
	/**
	 *	\brief Обработка переключения режима
	 *	
	 *	При нажатии на пиктограммы режимов происходит их переключение. #changePage обрабатывает нажатие на пиктограмму и обеспечивает корректное переключение режима.
	 *	\param current - устанавливаемая страница режима
	 *	\param previous - предыдущая страница режима
	 */
	void changePage(QListWidgetItem *current, QListWidgetItem *previous);
};



#endif
