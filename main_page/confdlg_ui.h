#pragma once
#include <QtGui>
#include <QDialog>
#include "../common_widgets/status_group.h"
#include "../common_functions/instruments.h"
#include "../client_options.h"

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
	///Конструктор класса confdlg_ui
	confdlg_ui(QWidget* host);
	~confdlg_ui();
	enum pages {AUTO_PAGE=0, DIALOG_PAGE, ARCHIVE_PAGE, EDITOR_PAGE, OPTIONS_PAGE};
	/**
	*	\brief Блокировка/Разблокировка перехода на страницу автоматического режима
	*	\param enabled - флаг доступа
	*/
	void setAutoPageEnable(bool enabled);
	/**
	*	\brief Переход на страницу пользовательского интерфейса
	*	\param page_ind - индекс страницы
	*/
	void goToPage(pages page_ind);
	/**
	 *	\brief Поиск индекса страницы по имени
	 *	\param text - имя страницы пользовательского интерфейса
	 *	\return Индекс страницы
	 */
	int findPageIndex(const QString& text);
	/**
	 *	\brief Настройка графического интерфейса
	 *
	 *	Создаются все графические элементы управления. Производится настройка размеров и поведения.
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
	void InsertPanelWidget(QWidget* widget, int index)
	{
		widget->show();
		verticalLayout->insertWidget(index, widget);
	}
	/**
	 *	\brief Удаление панели с указанным индексом из списка панелей управляющей панели главного окна
	 *
	 *	При удалении из списка панелей память, занимаемая панелью, не освобождается.
	 *	\param index - индекс панели в списке панелей, которую необходимо убрать с главного окна
	 */
	void RemovePanelWidget(int index)
	{
		QLayoutItem* item =  verticalLayout->takeAt(index);
		if(item)
			item->widget()->hide();
	}

	/**
	 *	\brief Добавление панели в управляющую панель главного окна
	 *
	 *	Добавляется панель в конец списка панелей управляющей панели главного окна (отображается справа при любом текущем режиме работы СПО).
	 *	\param widget - Панель, добавляемая на управляющую панель
	 */
	void AddPanelWidget(QWidget* widget){verticalLayout->addWidget(widget);}

	/**
	 *	\brief Получение указателя на панель с указанным идентификатором
	 *
	 *	Каждая панель имеет внутренний строчный идентификатор. 
	 *	Функция ищет в #verticalLayout элемент с идентичным идентификатором и возвращает на него укзатель.
	 *	\param widget - Идентификатор панели
	 *	\return Указатель на найденный элемент #verticalLayout. Если элемент с подобным идентификатором не найден, или не существует #verticalLayout, то возвращается NULL
	 */
	QWidget* GetControlPanelWidget(const QString& widget) const
	{
		if(!verticalLayout)
			return NULL;

		QWidget* wd = NULL;
		for(int i = 0; i < verticalLayout->count(); i++)
		{
			wd = verticalLayout->itemAt(i)->widget();
			if(wd->objectName() == widget)
				break;
		}
		return wd;
	}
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
	 *	\brief Возвращает имя текущей страницы
	 */
	QString getPageName(pages page_ind) const; 
private:
	///Список индексов страниц и их имен
	QMap<int, QString> pages_names;
	///Окно состояний устройств
	Status_Group* s_gr;
	/**
	 *	\brief Добавление страницы в список режимов СПО
	 * 
	 *	Добавляются страницы режимов:
	 *	- автоматический;
	 *	- диалоговый;
	 *	- редактор ИО;
	 *	- редактор настроек.
	 *	\param name - название режима
	 *	\param icon - строчный идентификатор ресурса (qrc) содержащего соответствующую пиктограмму
	 */
	template <class T>
	void AddPage(const QString& name, const QString& icon, ClientOptions* options)
	{
		T* page = new T(options, host_widget);

		pagesWidget->addWidget(page);
		QListWidgetItem *configButton = new QListWidgetItem(contentsWidget);
		configButton->setIcon(QIcon(icon));
		configButton->setText(name);
		configButton->setTextAlignment(Qt::AlignHCenter);
		configButton->setFlags(Qt::ItemIsSelectable | Qt::ItemIsEnabled);

	}
private:
	ClientOptions* op;
	///Кнопа аварийной остановки
	QPushButton* emergency_btn;
	///Указатель на главное окно приложения
	QWidget* host_widget;
	///Список режимов
	QListWidget *contentsWidget;
	///Стэк иконок режимов
    QStackedWidget *pagesWidget;
	///Схема графических элементов страницы
	QVBoxLayout* verticalLayout;
};
