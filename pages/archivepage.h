#ifndef ARCHIVEPAGE_H
#define ARCHIVEPAGE_H
#include "ArchivePage_ui.h"
#include "base_page.h"
#include "../delegates/time_edit_delegate.h"
#include "../client_options.h"

/**
 *!\class DateTimeFilterPanel
 *	\brief Панель фильтрации по дате и времени
 */
class DateTimeFilterPanel: public QGroupBox
{
	Q_OBJECT
public:
	/*
	*	\brief Конструктор класса DateTimeFilterPanel
	*	\param _parent - родительский графический элемент
	*/
	DateTimeFilterPanel(QWidget* _parent=0);
private:
	///Флаг нижней границы даты и времени
	QCheckBox *from_box;
	///Флаг верхней границы даты и времени
	QCheckBox *until_box;
	///Флаг включения в имени файла содержимого воля ввода
	QCheckBox *include_box;
	///Редактор верхней границы даты и времени
	QDateTimeEdit *from_edit;
	///Редактор верхней границы даты и времени
	QDateTimeEdit *until_edit;
	///Поле ввода фильтра
	QLineEdit* search_field;
public slots:
	/**
	 *	\brief Обновление границ поиска по дате и времени
	 */
	void updateSearchDT();
	/**
	 *	\brief Обновление строки поиска в именах файлов
	 */
	void updateSearchName();
signals: 
	/**
	*	\brief Сигнал изменения границ поиска по дате и времени
	*	\param startDT - дата и время нижней границы поиска
	*	\param endDT - дата и время верхней границы поиска
	*/
	void dateTimeChanged(QDateTime startDT, QDateTime endDT);
	/**
	*	\brief Сигнал изменения строки поиска в именах фалйов
	*	\param name - искомая строка
	*/
	void nameChanged(QString name);
};
/**
 *!\class ArchivePage
 *	\brief Страница архива
 *	
 */
class ArchivePage: public base_page
{
	Q_OBJECT
public:
	/**
	*	\brief	Конструктор класса ArchivePage
	*	\param options - настройки программы
	*	\param parent - родительский графический элемент
	*/
	ArchivePage(const ClientOptions* options, QWidget* parent=0);
private:
	///Настройка графического интерфейса страницы
	ArchivePage_ui ui;
	///Настройки программы
	const ClientOptions* op;
public slots:
	void removeVisibleWidg(QString f_name);
	void pjListsItemDoubleClicked(const QModelIndex& index);
	/**
	*	\brief Удаление протокола ИОК из списка
	*/
	void removeFile();
	/**
	*	\brief Обновление списка файлов протоколов ИОК по имени
	*	\param name - искомая в имени строка
	*/
	void renewProtListWithName(QString name);
	/**
	*	\brief Обновление списка файлов протоколов ИОК по дате и времени
	*	\param startDT - дата и время нижней границы поиска
	*	\param endDT - дата и время верхней границы поиска
	*/
	void updateDT(QDateTime startDT, QDateTime endDT);
	/**
	*	\brief Добавление в список файлов протоколов ИОК
	*	\param path - внутренний путь 
	*	\param fileName - имя файла
	*/
	void appendFileToList(QString path, QString fileName);
	/**
	*	\brief Обновление дерева групп ИОК
	*/
	void updateFilesTree();
	/**
	*	\brief Обработка события нажатия на элемент списка ИОКов
	*	Вызывает окно с функциями просмотра ИОКа его журнала и состояний устройств
	*	\param index - элемент списка ИОКов
	*/
	void list_item_dbl_clicked(const QModelIndex &index);
	/**
	*	\brief Обработка события нажатия на элемент дерева групп ИОКов
	*	Выводит список ИОКов для текущей группы
	*	\param index - элемент дерева групп ИОКов
	*/
	void tree_item_clicked(const QModelIndex &index);
signals:
	/**
	*	\brief Сигнал необходимости обновления списка ИОКов
	*/
	void needUpdateDT();
};

#endif