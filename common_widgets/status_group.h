#ifndef STATUS_GROUP_H
#define STATUS_GROUP_H

#include <QtCore>
#include <QtGui>
#include <QTableView>

/**
*	\brief Руализация сообщения(исчезающего со временем) об изменении статуса устройством
*/

class MyToastMsg : public QWidget
{
	Q_OBJECT
public:
	MyToastMsg(QWidget* parent);
private:
	///Прозрачность сообщения
	float opacity;
	///Поле с содержанием сообщения
	QLabel* label;
	///Секундный таймер
	QTimer* updateTimer;
public slots:
	/**
	*	\brief Вывод сообщения
	*	\param device - имя устройства
	*	\param state - статус устройства
	*/
	void startShow(QString device,QString state);
	/**
	*	\brief Изменение прозрачности сообщения
	*/
	void updateOpacity();
};
/**
 *	\brief Панель отображения результатов тестирования модулей МКПА
 *
 *	Панель позволяет просмотреть результаты тестирования устройств МКПА, посторно протестировать утсройства, путем вызова #init_dlg диалога, 
 *	а также аварийно остановить выполнение задач СПО МКПА и выключить питание на БКУПИ
 */
class Status_Group : public QGroupBox
{
	Q_OBJECT
public:
	/**
	 *	\brief Конструктор класса Status_Group
	 *	\param host - родительский графический элемент
	 */
	Status_Group(QWidget *_parent);
	/**
	 *	\brief Установка режима доступа к кнопке "Протестировать МКПА"
	 *	\param enable - разрешение на доступ к кнопке. true - доступ разрешен, false - доступ запрещен
	 */
	void enable_testing(bool enable){test_btn->setEnabled(enable);}
	/**
	*	\brief Возвращает указатель на кнопку начала тестирования
	*	\return Указатель на кнопку начала тестирования
	*/
	QPushButton* getTestButton(){return test_btn;}
	/**
	*	\brief Подключение модели к средству отображения(таблице состояний утсройств)
	*	\param model - модель
	*/
	void setDefaultModel(QAbstractItemModel* model)
	{
		tree->setModel(model);
		tree->expandAll();
		tree->resizeColumnToContents(1);
	}
	void expandAll()
	{
		tree->expandAll();
	}
private:
	///Кнопка начала тестирования
    QPushButton *test_btn;
	///Таблица состояний устройств
	QTableView* states_tbl;
	QTreeView* tree;
public slots:
	void updateTreeColumnSize()
	{
		tree->expandAll();
		tree->resizeColumnToContents(1);
	}
};

#endif