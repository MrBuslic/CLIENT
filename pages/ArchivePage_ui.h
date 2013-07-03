#pragma once

#include <QtCore>
#include <QtGui>
#include "../logs/logs_model.h"
#include "../logs/logwidget_ui.h"
#include "../client_options.h"

class FileDataWidget : public QDialog
{
	Q_OBJECT
public:
	FileDataWidget(QString fileName, QWidget* parent = 0);
	QString getFileName() const;
protected:
	void closeEvent(QCloseEvent* ev);
private :
	QStringList file_data;
	FilterObj filter_obj;
	QStandardItemModel model;
	Log_Widget log_widg;
	QListView l_view;
	QString f_name;
	QPushButton update_btn;
	QPushButton save_btn;
signals:
	void closed(QString f_name);
public slots:
	void updateFileData();
	void updatelogView();
	void saveLogs();
};

class ProtSortFilterProxyModel;

/**
 *!\class ProtocolView
 *	\brief Графический элемент отображения списка протоколов ИОК
 *	
 */
class ProtocolView : public QListView
{
	Q_OBJECT
public:
	/**
	 *	\brief Конструктор класса ProtocolView
	 *	\param parent - родительский графический элемент
	 */
	ProtocolView(QWidget* parent = 0) : QListView(parent)
	{}
protected:
	/**
	*	\brief Обработка нажатия клавиш
	*	\param ev - событие
	*/
	void keyPressEvent(QKeyEvent* ev);
signals:
	/**
	*	\brief Сигнал об удалении протокла ИОК
	*/
	void removeProtocol();
};

/**
 *!\class ArchiveMainSFPModel
 *	\brief  Модель сортировки и фильтрации элементов дерева протоколов ИОК
 *	
 */
class ArchiveMainSFPModel : public QSortFilterProxyModel
{
	Q_OBJECT
public:
	/**
	 *	\brief Конструктор класса ArchiveMainSFPModel
	 *	\param parent - родительский графический элемент
	 */
	ArchiveMainSFPModel(QWidget* parent = 0) : QSortFilterProxyModel(parent)
	{}
protected:
	/**
	 *	\brief Функция сравнения элементов дерева
	 *	\param left - первый элемент сравнения
	 *	\param right - второй элемент сравнения
	 */
	bool lessThan(const QModelIndex &left, const QModelIndex &right) const;
};

/**
 *!\class ArchivePage_ui
 *	\brief Реализация интерфейса пользователя страницы архива
 *	
 */
class ArchivePage_ui
{
public:
	///Свойство элемента списка ИОКов - внутренний путь
	enum roles{InPathRole = Qt::UserRole+1};
	///Свойство элемента дерева групп - тип элемента
	enum DataTypes {DIR = 0, JSFILE};
	/**
	 *	\brief Конструктор класса ArchivePage_ui
	 *	\param host - родительский графический элемент
	 */
	ArchivePage_ui(QWidget* host);
	~ArchivePage_ui();
	/**
	 *	\brief Настройка графического интерфейса
	 *
	 *	Создаются все графические элементы управления. Производится настройка размеров и поведения.
	 */
	void setUpDialog();
	/**
	 *	\brief Обновления списка файлов
	 *	\param generality - имя текущей группы(общее имя) ИОКов
	 *	\param in_path - внутренний путь
	 */
	void updateFilesList(QString generality, QString in_path);
	/**
	 *	\brief Обновления дерева групп ИОКов
	 */
	void updateFilesTree();
	/**
	 *	\brief Добавление файла к списку
	 *	\param in_path - внутренний путь
	 *	\param fileName - имя файла
	 */
	void appendFileToList(QString in_path, QString fileName);
	/**
	 *	\brief Возвращает текущий элемент дерева групп ИОКов
	 *	\return Текущий элемент дерева групп ИОКов
	 */
	QModelIndex getMainTreeCurrentIndex()
	{
		return main_tree->currentIndex();
	}
	/**
	*	\brief Фильтрация списка файлов протоколов ИОК по дате и времени
	*	\param startDT - дата и время нижней границы поиска
	*	\param endDT - дата и время верхней границы поиска
	*/
	void filterProtList(QDateTime startDT, QDateTime endDT);
	/**
	*	\brief Фильтрация списка файлов протоколов ИОК по содержание строки в имени
	*	\param name - искомая в имени строка
	*/
	void renewProtListWithName(QString name);
	/**
	*	\brief Очистка списка файлов протоколов ИОК
	*/
	void clearProtList()
	{
		prot_list_model->clear();
	}
	/**
	 *	\brief Возвращает текущий список протоколов ИОКов
	 *	\return Текущий список протоколов ИОКов
	 */
	QStringList getCurrentProtocols();
	/**
	 *	\brief Возвращает текущий выделенный протокол ИОК из списка
	 *	\return Текущий выделенный протокол ИОК из списка
	 */
	QModelIndex getSelectedProtocolIndex();
	void addFileToPJ(QString f_name,  Logs_Model::fileTypes type);
	void showFileData(QString f_name);
	void removeVisibleWidg(QString f_name);
private:
	int cur_widg_ind;
	QString widgetNamePrefix;
	QMap<QString, QString> obj_names_map;
	QListView* journal_view;
	QListView* protocol_view;
	ArchiveMainSFPModel* main_sort_model;
	QStandardItemModel* journal_model;
	QStandardItemModel* protocol_model;
	///Главное окно
	QWidget* host_widget;
	///Список протоколов ИОК текущей группы
	ProtocolView* prot_list;
	///Дерево групп ИОКов
	QTreeView* main_tree;
	///Модель элементов дерева групп ИОКов
	QStandardItemModel* main_tree_model;
	///Модель элементов списка протоколов ИОК 
	QStandardItemModel* prot_list_model;
	//Модель сортировки и фильтрации элементов списка протоколов ИОК 
	ProtSortFilterProxyModel* sfp_prot_list_model;
	/**
	*	\brief Добавление элемента в список протоколов ИОК
	*	\param protocolFile - имя файла
	*/
	void addItemToProtocolList(QString protocolFile);
	/**
	*	\brief Добавление списка групп дерева
	*	\param path_list - список групп
	*	\param in_path - внутренний путь
	*/
	void appendPathToTree(QStringList path_list, QString in_path);
	/**
	*	\brief Поиск в дереве групп элемента по внутреннему пути и имени
	*	\param item - родительский элемент
	*	\param in_path - внутренний путь
	*	\param name - имя группы
	*	\return Элемент дерева групп ИОКов
	*/
	QStandardItem* findProtocolInTree(QStandardItem* item, QString in_path, QString name);
	/**
	*	\brief Создание списка групп дерева и задания свойства внутреннего пути для каждого нового элемента
	*	\param parentItem - родительский элемент
	*	\param internalPath - внутренний путь для текущего элемента вложенности
	*	\param in_path - общий внутренний путь для всех элементов вложенности
	*	\param name - имя группы
	*/
	void createTreeProcessInternalPath(QStringList internalPath, QStandardItem *parentItem, const QString& in_path);
};