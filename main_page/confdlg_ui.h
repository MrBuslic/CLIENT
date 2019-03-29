#pragma once
#include <QtWidgets>
#include <QDialog>
#include <QPushButton>
#include "../common_widgets/status_group.h"
#include "../common_functions/instruments.h"
#include "../client_options.h"


class MyEmergencyButton : public QPushButton
{
	Q_OBJECT
public:
	MyEmergencyButton(QWidget* parent = 0);
	MyEmergencyButton(const QIcon & icon, const QString & text, QWidget * parent = 0);
protected:
	void mousePressEvent(QMouseEvent* ev);
signals:
	void rightClicked();
	void leftClicked();
};

class MyAskDialog : public QDialog
{
public:
	MyAskDialog(QWidget* parent = 0);
	QLineEdit* command_edit;
private:

	QPushButton* accept_btn;
	QPushButton* reject_btn;
};

/**
 *!\class MyListWidget
 *	\brief Графический элемент отображения списка режимов
 */
class MyListWidget : public QListWidget
{
public:
	/**
	*	\brief Конструктор класса MyListWidget
	*	\param parent - родительский графический объект
	*/
	MyListWidget(QWidget* parent = 0) : QListWidget(parent)
	{}
protected:
	/**
	*	\brief Обработка нажатия кнопок мыши
	*	Если нажат был элемент режима Архив то выставить его текущим, исключая остальные события
	*	\param ev - событие
	*/
	void mousePressEvent(QMouseEvent* ev);
	/**
	*	\brief Обработка нажатия клавиш
	*	Если нажат был элемент режима Архив то выставить его текущим, исключая остальные события
	*	\param ev - событие
	*/
	void keyPressEvent(QKeyEvent* ev);
};

/**
 *!\class confdlg_ui
 *	\brief Реализация интерфейса пользователя главного окна
 *
 *	Все операции, затрагивающие внешний вид окна, определены в классе confdlg_ui:
 *	- cоздание графического интерфейса главного окна
 *	- добавление страницы в список страниц - управление выбором режимов
 *	- добавление/удаление панелей в/из правой части главного окна (области управляющих панелей).
 */
class confdlg_ui
{
public:
	/**
	*	\brief Конструктор класса confdlg_ui
	*	\param host - родительский графический объект
	*/
	confdlg_ui(QWidget* host);
	/*
	*	Список страниц режимов:
	*	AUTO_PAGE - автоматический режим
	*	DIALOG_PAGE - диалоговый режим
	*	ARCHIVE_PAGE - архив
	*	EDITOR_PAGE - редактор
	*	OPTIONS_PAGE - настройки
	*/
	enum pages {AUTO_PAGE = 0, DIALOG_PAGE, ARCHIVE_PAGE, EDITOR_PAGE, OPTIONS_PAGE};
	/**
	*	\brief Переход на страницу пользовательского интерфейса
	*	\param page_ind - индекс страницы
	*/
	void goToPage(pages page_ind);
	/**
	 *	\brief Настройка графического интерфейса
	 *
	 *	Создаются все графические элементы управления. Производится настройка размеров и поведения.
	 *	\param options - настройки программы
	 */
	void setUpDialog(ClientOptions* options);
	/**
	 *	\brief Установка страницы текущей страницей 
	 *	
	 *	В списке страниц #pagesWidget выставляется текущая страница,соответствующая текущей странице списка #contentsWidget.
	 *	\param current - Указатель на выбранную страницу в списке режимов #contentsWidget
	 */
	void SetPage(QListWidgetItem *current);
	/**
	 *	\brief Вставка панели в управляющую панель главного окна
	 *
	 *	Добавляется панель по указанному индексу в список панелей управляющей панели главного окна (отображается справа при любом текущем режиме работы СПО).
	 *	\param widget - Панель, добавляемая на управляющую панель
	 *	\param index - Позиция панели в списке панелей (нумерация панелей начинается с 0)
	 */
	void InsertPanelWidget(QWidget* widget, int index);
	/**
	 *	\brief Удаление панели с указанным индексом из списка панелей управляющей панели главного окна
	 *
	 *	При удалении из списка панелей память, занимаемая панелью, не освобождается.
	 *	\param index - индекс панели в списке панелей, которую необходимо убрать с главного окна
	 */
	void RemovePanelWidget(int index);

	/**
	 *	\brief Добавление панели в управляющую панель главного окна
	 *
	 *	Добавляется панель в конец списка панелей управляющей панели главного окна (отображается справа при любом текущем режиме работы СПО).
	 *	\param widget - Панель, добавляемая на управляющую панель
	 */
	void AddPanelWidget(QWidget* widget)
	{
		verticalLayout->addWidget(widget);
	}
	/**
	 *	\brief Получение указателя на панель с указанным идентификатором
	 *
	 *	Каждая панель имеет внутренний строчный идентификатор. 
	 *	Функция ищет в #verticalLayout элемент с идентичным идентификатором и возвращает на него укзатель.
	 *	\param widget - Идентификатор панели
	 *	\return Указатель на найденный элемент #verticalLayout. Если элемент с подобным идентификатором не найден, или не существует #verticalLayout, то возвращается NULL
	 */
	QWidget* GetControlPanelWidget(const QString& widget) const;
	/**
	 *	\brief Возврат указателя на кнопку запуска тестирования
	 *	\return Указатель на кнопку запуска тестирования
	 */
	QWidget* getSGTestButton();
	/**
	 *	\brief Возврат указателя на кнопку аварийной остановки
	 *	\return Указатель на кнопку аварийной остановки
	 */
	QPushButton* getEmergencyButton();
	///Правая панель управления
	QGroupBox* rightPanel;
	/**
	 *	\brief Перевод в активное состояние списока выбора режима
	 */
	void setFocusToStackWidget();
	/**
	 *	\brief Выдает текущий индекс страницы
	 *	\return Индекс страницы
	 */
	pages getCurrentPage();
	/**
	 *	\brief Блокирование кнопок исполнения страницы режима
	 *	\param page_ind - страница режима
	 *	\param blocked - флаг блокировки страницы режима(true - заблокирован запуск исполнения, false - разблокирован)
	 */
	template <class T>
	void blockPageExe(pages page_ind, bool blocked)
	{
		static_cast<T*>(pagesWidget->widget(getPageIndex(page_ind)))->blockExe(blocked);
	}
	/**
	 *	\brief Вызов функции страницы режима
	 *	\param page_ind - страница режима
	 *	\param slot_name - имя функции
	 */
	void pageSlot(pages page_ind, QString slot_name)
	{
		QMetaObject::invokeMethod(pagesWidget->widget(getPageIndex(page_ind)), slot_name.toLocal8Bit());
	}
	QWidget* getPageWidget(pages page_ind);
private:
	/**
	 *	\brief Возвращает индекс страницы режима
	 *	\param page_type - страница режима
	 *	\return Индекс страницы
	 */
	int getPageIndex(pages page_type);
	///Настройки программы
	ClientOptions* op;
	///Кнопа аварийной остановки
	MyEmergencyButton* emergency_btn;
	///Указатель на главное окно приложения
	QWidget* host_widget;
	///Список режимов
	MyListWidget *contentsWidget;
	///Стэк иконок режимов
    QStackedWidget *pagesWidget;
	///Схема графических элементов страницы
	QVBoxLayout* verticalLayout;
	///Окно состояний устройств
	Status_Group* s_gr;
	///Панель БВ
	BVPanel* bv_panel;
	/**
	 *	\brief Добавление страницы в список режимов СПО
	 * 
	 *	Добавляются страницы режимов:
	 *	- автоматический;
	 *	- диалоговый;
	 *	- архив
	 *	- редактор;
	 *	- настройки.
	 *	\param name - название режима
	 *	\param icon - строчный идентификатор ресурса (qrc) содержащего соответствующую пиктограмму
	 *	\param options - настройки программы
	 *	\param page_type - режим из списка
	 */
	template <class T>
	void AddPage(const QString& name, const QString& icon, ClientOptions* options, int page_type)
	{
		T* page = new T(options, host_widget);

		pagesWidget->addWidget(page);
		QListWidgetItem *configButton = new QListWidgetItem(contentsWidget);
		configButton->setIcon(QIcon(icon));
		configButton->setText(name);
		configButton->setData(Qt::UserRole, page_type);
		configButton->setTextAlignment(Qt::AlignHCenter);
		configButton->setFlags(Qt::ItemIsSelectable | Qt::ItemIsEnabled);
	}
};
