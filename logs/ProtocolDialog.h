#ifndef PROTOCOLDIALOG_H
#define PROTOCOLDIALOG_H

#include <QtWidgets>
#include <QtCore>
#include "../common_widgets/status_group.h"
#include "../logs/logs_model.h"

/**
 *!\class ComparePartWidget
 *	\brief Графический элемент для отображения журнала, протокола и статуса устройств.
 *	Используется в паре с таким же эелемнтом для отображения различий в сообщениях и статусах устройств.
 *	Используется в диалоговом окне сравнения файлов журнала и протокола для отображения данных.
 *	По активации строки в списке сообщений изменяются состояния устройств в дереве в соотвествии с текущей временной меткой.
 *	Любые различия в тексте сообщений, а также в состояниях устройств с таким же соседним 
 *	графическим элементом выделяются красным.
 *	Если устройство присутствует только в одном списке оно выделяется красным.
 */
class ComparePartWidget : public QWidget
{
public:
	/**
	*	\brief Конструктор класса ComparePartWidget
	*	\param parent - родительский графический объект
	*/
	ComparePartWidget(QWidget* parent = 0);
	///Тип сообщений: LOGS - журнал, PROTOCOLS - протокол
	enum log_type {LOGS, PROTOCOLS};
	/**
	*	\brief Задает список состояний устройств
	*	\param st_map - список состояний устройств по временным меткам
	*/
	/*void setStatusMap(QMap<QString, QStringList> st_map)
	{
		status_map = st_map;
	}*/
	/**
	*	\brief Задает данные для модели графического элемента для заданного типа сообщений
	*	\param l_type - тип сообщений
	*	\param data_list - список данных(сообщений)
	*/
	void setModelData(log_type l_type, QList<QStandardItem*> data_list);
	/**
	*	\brief Устанавливает вертикальный графический элемент прокрутки сообщений
	*	\param l_type - тип сообщений
	*	\param scroll_bar - вертикальный графический элемент прокрутки сообщений
	*	\param visible - флаг отображения(по умолчанию включен)
	*/
	void setVScrollBar(log_type l_type, QScrollBar* scroll_bar, bool visible = true);
	/**
	*	\brief Установить текущую вкладку
	*	\param tab_num - номер вкладки
	*/
	void setTab(int tab_num);
	/**
	*	\brief Выдает список состояний устройств для заданной временной метки
	*	\param cur_time - временная метка
	*	\return Список состояний устройств
	*/
	QMap<QString, QString> getStatusValues(QString cur_time);
	/**
	*	\brief Активирует строку в списке сообщений
	*	\param row - номер строки
	*/
	void setRow(int row);
	/**
	*	\brief Выдает текущий индекс модели сообщений
	*	\return Индекс модели сообщений
	*/
	QModelIndex getCurrentIndex()
	{
		return static_cast<QListView*>(tab_w->currentWidget())->currentIndex();
	}
	/**
	*	\brief Добавление устройства(с его состоянием) в дерево отображения состояний устройств
	*	\param parent - родительский графический объект
	*	\param keys_list - список иерархии устройства
	*	\param status - состояние устройства
	*	\param st_flag - флаг не совпадения состояния устройства с состоянием этого же устройства в соседнем сравниваемом файле(по умолчанию выключен)
	*	\param dev_flag - флаг отсутствия устройства для заданной временной метки в соседнем сравниваемом файле(по умолчанию выключен)
	*/
	void createDeviceStatus(QStandardItem *parent, QStringList keys_list, QString status, bool st_flag = false, bool dev_flag = false);
	/**
	*	\brief Выдает корневой элемент модели графического элемента отображения сообщений
	*	\return Корневой элемент модели
	*/
	QStandardItem* getStatusRootItem()
	{
		try
		{
			return status_model->invisibleRootItem();
		}	
		CATCH_EXCEPTION("ComparePartWidget::getStatusRootItem()");
		return 0;
	}
	/**
	*	\brief Выдает указатель на дерево отображения состояний устройств
	*	\return Указатель на дерево отображения состояний устройств
	*/
	/*QWidget* getStatusWidg()
	{
		return static_cast<QWidget*>(status);
	}*/
	/**
	*	\brief Выдает указатель на графический элемент со списками сообщений
	*	\return Указатель на графический элемент со списками сообщений
	*/
	QWidget* getMainWidg()
	{
		return static_cast<QWidget*>(tab_w);
	}
	/**
	*	\brief Задает фильтр сообщений
	*	\param str - фильтр
	*/
	void addFilter(QString str, bool flag);
	void removeFilter(QString str, bool flag);
	void renewList();
private:
	FilterObj filter_obj;
	///Графический элемент со списками сообщений(списки расположены во вкладках)
	QTabWidget* tab_w;
	///Список сообщений журнала
	//QListView* log_view;
	///Список сообщений протокола
	QListView* prot_view;
	///Модель сортировки и фильтрации списка сообщений журнала
	//QSortFilterProxyModel* log_sfp_model;
	///Модель сортировки и фильтрации списка сообщений протокола
	//QSortFilterProxyModel* prot_sfp_model;
	///Модель элементов списка сообщений журнала
	//QStandardItemModel* log_model;
	QStandardItemModel* visible_prot_model;
	///Модель элементов списка сообщений протокола
	QStandardItemModel* prot_model;
	///Дерево отображения состояний устройств
	//Status_Group* status;
	///Модель элементов дерева отображения состояний устройств
	QStandardItemModel* status_model;
	///Список состояний устройств по временным меткам
	QMap<QString, QStringList> status_map;

};

/**
 *!\class AdvancedCompareProtDialog
 *	\brief Диалоговое окно сравнения двух результатов ИОКов
 */
class AdvancedCompareProtDialog: public QDialog
{
	Q_OBJECT
public:
	/**
	*	\brief Конструктор класса AdvancedCompareProtDialog
	*	Обеспечивает синхронное взаимодействие между двумя графическими элементами отображения журнала, протокола, и статуса устройств.
	*	Осуществляет сравнение всех данных.
	*	\param l_info - информацию по первому файлу(слева)
	*	\param r_info - информацию по второму файлу(справа)
	*	\param parent - родительский графический объект
	*/
	AdvancedCompareProtDialog(DBFileInfo l_info, DBFileInfo r_info, QWidget* parent = 0);
	/**
	*	\brief Сравнение текста сообщений
	*	\param l_data - список сообщений первого файла(слева)
	*	\param r_data - список сообщений второго файла(справа)
	*/
	static void compareData(QList<QStandardItem*>& l_data, QList<QStandardItem*>& r_data);
private:
	///Вертикальный графический элемент прокрутки сообщений журнала
	QScrollBar* v_log_sb;
	///Вертикальный графический элемент прокрутки сообщений протокола
	QScrollBar* v_prot_sb;
	///Графический элемент для отображения журнала, протокола и статуса устройств(слева)
	ComparePartWidget* left_side;
	///Графический элемент для отображения журнала, протокола и статуса устройств(справа)
	ComparePartWidget* right_side;
	/**
	*	\brief Сравнение строк
	*	Несовпавшие символы выделяются красным.
	*	\param l_str - первая строка
	*	\param r_str - вторая строка
	*/
	static void compareStrings(QString& l_str, QString& r_str);
	///Индекс предыдущей вкладки графического элемента со списками сообщений
	int prev_tb_num;
public slots:
	/**
	*	\brief Смена вкладки графического элемента со списками сообщений
	*	\param tab_num - индекс вкладки
	*/
	void changeTab(int tab_num);
	/**
	*	\brief Обновление дерева отображения состояний устройств
	*	\param index - текущей активный элемент модели сообщений
	*/
	void changeStatus(const QModelIndex& index);
};

/**
 *!\class CompareDialog
 *	\brief Диалоговое окно с выбором из списка доступных файлов результатов ИОК для сравнения с текущим файлом
 *	
 */
class CompareDialog : public QDialog
{
	Q_OBJECT
public:
	/**
	*	\brief Конструктор класса CompareDialog
	*	\param fileName - имя файла результата ИОКа
	*	\param com_name - имя ИОКа(общее имя для всех файлов результатов)
	*	\param options - настройки программы
	*	\param parent - родительский графический объект
	*/
	CompareDialog(QString fileName, QString com_name, const ClientOptions* options, QWidget* parent = 0);
	/**
	*	\brief Задание списка всех имен файлов результатов данного ИОК
	*	Из списка удаляется текущий задданый файл результат, оставшиеся выводятся в списке сравнения
	*	\param protList - список всех имен файлов результатов данного ИОК
	*/
	void setDataList(QStringList protList);
	DBFileInfo getCurFileInfo()
	{
		return f_info;
	}
private:
	/**
	*	\brief Выдает из базы данных связанную с файлом информацию: 
	*	его внутренний путь, имя файла журнал и имя файла с состояниями устройств
	*	\param f_name - имя файла
	*	\return Связанную с файлом информацию
	*/
	DBFileInfo makeFilePaths(QString f_name);
	///Полное имя файла состояния устройств
	QString dv_path;
	///Полное имя файла журнала
	QString log_path;
	///Полное имя файла протокола
	QString prot_path;
	///Имя ИОКа(общее имя для всех файлов результатов)
	QString common_name;
	///Кнопка отмены сравнения
	QPushButton* canсel_btn;
	///Кнопка начала сравнения(вызыват диалоговое окно сравнения двух результатов ИОКов)
	QPushButton* start_comp_btn;
	///Модель элементов списка имен файлов результатов
	QStandardItemModel* model;
	///Список имен файлов результатов
	QListView* view;
	///Информацией о файле(в виде структуры)
	DBFileInfo f_info;
public slots:
	/**
	 *	\brief Начало сранение реультатов ИОКов
	 *	Запускает диалоговое окно сравнения двух результатов ИОКов
	 */
	void startCompare();
};

/**
 *!\class ProtocolDialog
 *	\brief Графический элемент для просмотра результатов выполнения ИОКа(журнал, протокол, состояния устройств в опеределнное время) 
 *	с возможностью вызова окна сравнения с другими результатами  данного ИОКа
 */
class ProtocolDialog: public QDialog
{
	Q_OBJECT
public:
	/**
	*	\brief Конструктор класса ProtocolDialog
	*	\param fileName - имя файла результата ИОКа
	*	\param prot_list - список всех имен файлов результатов данного ИОКа
	*	\param options - настройки программы
	*	\param parent - родительский графический объект
	*/
	ProtocolDialog(QString fileName, QStringList prot_list, const ClientOptions* options, QWidget* parent = 0);
	/**
	*	\brief Формирование списка состояний устройств по временным меткам в заданном интервале
	*	\param fileName - имя файла результата ИОКа
	*	\param start_time - временная метка начала ИОКа
	*	\param end_time - временная метка завершения ИОКа
	*/
	static QMap<QString, QStringList> makeTimeMap(QString fileName, QString start_dt, QString end_dt);
	/**
	*	\brief Формирование списка сообщений протокола, а также определение временных меток 
	*	начала исполнения ИОКа и его завершения
	*	\param fileName - имя файла результата ИОКа
	*	\param start_time - временная метка начала ИОКа
	*	\param end_time - временная метка завершения ИОКа
	*/
	static QList<QStandardItem*> loadProtocolData(QString fileName/*, QString& start_dt, QString& end_dt*/);
	/**
	*	\brief Формирование списка сообщений журнала исходя из заданного интервала
	*	\param fileName - имя файла результата ИОКа
	*	\param start_time - временная метка начала ИОКа
	*	\param end_time - временная метка завершения ИОКа
	*/
	static QList<QStandardItem*> loadLogData(QString fileName, QString start_dt, QString end_dt);
private:
	///Графический элемент для отображения журнала, протокола и статуса устройств.
	ComparePartWidget* main_widg;
	///Объект с информацией о файле реузльтате: его внутренний путь, имя файла журнал и имя файла с состояниями устройств 
	DBFileInfo f_info;
	///Поле поиска
	//QLineEdit* search_field;
	///Диалоговое окно сравнения фалйов результатов ИОКов
	CompareDialog* compare_dialog;
	static QString findDT(const QString& start, const QString& end, const QString& str, int& pos, QStringList& data);
	static QList<QStandardItem*> makeItemWithDT(QTextStream& in, QString start_dt, QString& end_dt);
public slots:	
	void addFilter(QString str, bool flag);
	void removeFilter(QString str, bool flag);
	/**
	*	\brief Обновление дерева отображения состояний устройств
	*	\param index - текущей активный элемент модели сообщений
	*/
	void changeStatus(const QModelIndex& index);
	/**
	*	\brief Обновление списка сообщений с новым добавленным фильтром
	*	\param str - фильтр
	*/
	
};



#endif