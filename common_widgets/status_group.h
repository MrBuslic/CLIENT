#ifndef STATUS_GROUP_H
#define STATUS_GROUP_H

#include <QtCore>
#include <QtGui>
#include <QTableView>

class MyToastMsg : public QWidget
{
	Q_OBJECT
public:
	MyToastMsg(QWidget* parent);
private:
	float opacity;
	QLabel* label;
	QTimer* updateTimer;
public slots:
	void startShow(QString device,QString state);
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
	Status_Group(QWidget *_parent);
	/**
	 *	\brief Установка режима доступа к кнопке "Протестировать МКПА"
	 *	\param enable - разрешение на доступ к кнопке. true - доступ разрешен, false - доступ запрещен
	 */
	void enable_testing(bool enable)
	{
		test_btn->setEnabled(enable);
	}

	QPushButton* getTestButton()
	{
		return test_btn;
	}
	void setDefaultModel(QAbstractItemModel* model)
	{
		states_tbl->setModel(model);
	}
private:
    QVBoxLayout *verticalLayout;
    QPushButton *test_btn;
	QTableView* states_tbl;
};

#endif