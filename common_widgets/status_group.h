#ifndef STATUS_GROUP_H
#define STATUS_GROUP_H


#include <QtCore>
#include <QtWidgets>
#include "err_msg.h"
#include "QDebug"

class MyTimeEditMsg : public QDialog
{
	Q_OBJECT
public:
	MyTimeEditMsg(QWidget* edit, QWidget* parent = 0) : QDialog(parent)
	{
		QVBoxLayout* v_lay = new QVBoxLayout(this);
		
		QHBoxLayout* h_lay = new QHBoxLayout;
		accept_btn = new QPushButton("Подтвердить");
		reject_btn = new QPushButton("Отмена");
		h_lay->addWidget(accept_btn);
		h_lay->addWidget(reject_btn);

		v_lay->addWidget(edit);
		v_lay->addLayout(h_lay);
		setWindowFlags(Qt::SubWindow);
		v_lay->setMargin(40);
		connect(accept_btn, SIGNAL(clicked()), this, SLOT(accept()));
		connect(reject_btn, SIGNAL(clicked()), this, SLOT(reject()));
	}
private:
	QPushButton* accept_btn;
	QPushButton* reject_btn;
};

class BVTimeEdit : public QTimeEdit
{
	Q_OBJECT
public:
	BVTimeEdit( QWidget* parent = 0) : QTimeEdit(parent)
	{
		QTimeEdit::setDisplayFormat("hh.mm.ss");
		//setSelectedSection(QTimeEdit::HourSection);
		connect(this, SIGNAL(editingFinished()), this, SLOT(checkTime()));
	}
protected:
	virtual void stepBy(int steps)
	{
		int ost = (time().second() % 4);

		/*if ((time().second() > 56) && (steps > 0))
            setTime(QTime(time().hour(), time().minute() + 1, 0));
		else 
		{
			if((time().second() == 00) && (steps < 0))
				setTime(QTime(time().hour(), time().minute() - 1, 56));
			else
			{
				if (this->time().minute()==59 && steps>0)
					setTime(QTime(time().hour() + 1, 0, time().second(),time().msec()));
				else 
				{
					if(this->time().minute() == 00 && steps < 0)
						setTime(QTime(time().hour()-1, 59, time().second(),time().msec()));
					else
						QTimeEdit::stepBy(steps);
				}
			}
		}*/

		if(steps > 0)
			setTime(time().addSecs(4 * steps - ost));
		else
			setTime(QTime(0,0,0,0).addSecs(QTime(0,0,0,0).secsTo(time()) + steps * 4 - ost));
	}
public slots:
	void checkTime()
	{
		setTime(time().addSecs((time().second() % 4)));
	}
};


/**
*	\brief Реализация сообщения(исчезающего со временем) об изменении статуса устройства
*/
class MyToastMsg : public QWidget
{
	Q_OBJECT
public:
	/**
	*	\brief Конструктор класса MyToastMsg
	*	\param parent - родительский графический объект
	*/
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
	void startShow(QString device, QString state);
	/**
	*	\brief Изменение прозрачности сообщения
	*/
	void updateOpacity();
};

/**
 *	\brief Панель отображения результатов тестирования модулей МКПА
 *
 *	Панель позволяет просмотреть результаты тестирования устройств МКПА, повторно протестировать утсройства, путем вызова #init_dlg диалога, 
 *	а также аварийно остановить выполнение задач СПО МКПА и выключить питание на БКУПИ
 */
class Status_Group : public QGroupBox
{
	Q_OBJECT
public:
	/**
	 *	\brief Конструктор класса Status_Group
	 *	\param _parent - родительский графический элемент
	 */
	Status_Group(QWidget* _parent);
	/**
	 *	\brief Установка режима доступа к кнопке "Протестировать МКПА"
	 *	\param enable - разрешение на доступ к кнопке. true - доступ разрешен, false - доступ запрещен
	 */
	void enable_testing(bool enable)
	{
		test_btn->setEnabled(enable);
	}
	/**
	*	\brief Возвращает указатель на кнопку начала тестирования
	*	\return Указатель на кнопку начала тестирования
	*/
	QPushButton* getTestButton()
	{
		return test_btn;
	}
	QPushButton* getReconfigButton()
	{
		return reconfig_btn;
	}
	/**
	*	\brief Подключение модели к средству отображения(таблице состояний утсройств)
	*	\param model - модель
	*/
	void setDefaultModel(QAbstractItemModel* model);
	/**
	*	\brief Раскрытие дерева состояний устройств
	*/
	void expandAll();
private:
	int measure_err_count;
	ErrMsg resist_err_dial, measure_err_dial, u_err_dial;
	const int min_h;
	const int max_h;
	QRegExp rx;
	/// -- расположение блока температуры бортовых систем;
	QGroupBox* tm_gb;
	QGroupBox* u_gb;
	/// -- расположение блока наработки СЧ БАО;
	QGroupBox* work_BAO_gb;
	QLabel* ibep_state_lab;
	QLabel* resist_lab;
	///Кнопка начала тестирования
    QPushButton *test_btn;
	///Кнопка начала тестирования
    QPushButton *reconfig_btn;
	///Дерево состояний устройств
	QTreeView* tree;
	QLabel *tm_label;
	QLabel *u_utechki_label;
	QLabel *sensor_tm_label_1;
	QLabel *sensor_tm_label_2;
	QLabel * SZK_label;
	QLabel * turret_SHPK_label;
	QLabel * turret_UPK_label;
	QLabel * OF_SHPK_label;
	QLabel * OF_UPK_label;
	QLabel * USD_SHPK_label;
	QLabel * time_SHPK;
	QLabel * time_UPK;

/*	QLabel * TDTM1;
	QLabel * TDTM2;
	QLabel * TDTM3;
	QLabel * TBRTK1;
	QLabel * TBRTK2;
	QLabel * TAFAR;
	QLabel * TBKUP1; 
	QLabel * TBKUP2;
	QLabel * TBAO1;
	QLabel * TBAO2;
	QLabel * TBAO3;
	QLabel * TBAO4;*/
	QStringList sensor_tm_panel_list;
	QStringList tm_panel_list;
	const QString err_color;
	const QString normal_color;
	bool warm_tm;
	int temp_min;
	int temp_max;

	QMap< int, int > tm_fix;
public slots:
	void showMeasureResistErr();
	void changeTMShow(bool is_show);
	void updateTM(QVariantList tm_list);
	void updateTreeColumnSize();
	void updateIbepState(QString state_str);
	void updateResist(QString str);
	void updateUUtechki(double u, double u_et);
	void updateKP100State(double u);
	void errorRp(double Rp, double et);
	void errorRm(double Rm, double et);

	void change_u_utechki(bool u_utechki_show);
	void changeBAOshow(bool bao_show);
	void connect_BAO(QString name, int com_code);
	void sensor_tm(QVariantList sensor_tm_list);
};

class BVPanel : public QGroupBox
{
	Q_OBJECT
public:
	BVPanel(QWidget* parent = 0);
private:
	QPushButton* start_bv_btn;
	QPushButton* stop_bv_btn;
	QPushButton* set_bv_btn;
	QPushButton* set_utc_btn;
	QLabel* bv_lab;
	QLabel* utc_lab;
public slots:
	void startBV();
	void stopBV();
	void setBV();
	void setUTC();
	void updateTime(int bv, QDateTime utc);
};

#endif