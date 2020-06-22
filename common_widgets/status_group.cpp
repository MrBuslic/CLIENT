#include "Status_Group.h"
#include "../MKPA_state.h"
#include "../common_functions/instruments.h"
#include "../additional_thread/itc_object.h"

const QString resist_err_msg = "Сопротивление шины питания R%1 %2 кОм, \nэталонное значение"\
								" - не менее %3 кОм.\n Рекомендуется снять бортовое питание \nи"\
								" проанализировать проблему.";

MyToastMsg::MyToastMsg(QWidget* parent):QWidget(parent)
{	
	setWindowFlags(Qt::ToolTip);
	QGroupBox* grb = new QGroupBox(this);
	QHBoxLayout* h_layout = new QHBoxLayout(this);
	QHBoxLayout* h_layout2 = new QHBoxLayout(grb);
	QFont font;
    font.setPointSize(13);
    font.setBold(true);
    font.setFamily(QString::fromUtf8("Arial"));
	label = new QLabel();
	label->setFont(font);
	setWindowOpacity(1);
	updateTimer = new QTimer();
	connect(updateTimer, SIGNAL(timeout()), this, SLOT(updateOpacity()));
	h_layout->addWidget(grb);
	h_layout->setMargin(0);
	h_layout2->addWidget(label);
	setAttribute(Qt::WA_DeleteOnClose);
}
void MyToastMsg::startShow(QString device, QString state)
{
	try
	{
		//Trace T(QString("MyToastMsg::startShow %1 %2").arg(device).arg(state).toStdString());
		opacity = 1.0;
		label->setText("Устройство: "+device+"\nCостояние: "+state);

		int x = QApplication::desktop()->width()/2 - label->width()/2;
		move(QPoint(x, 0));
		show();
		updateTimer->start(50);
	}
	CATCH_EXCEPTION("MyToastMsg::startShow()");
}
void MyToastMsg::updateOpacity()
{
	try
	{
		//Trace T("MyToastMsg::updateOpacity");
		opacity -= float(0.025);
		if(opacity <= 0)
		{
			updateTimer->stop();
			close();
		}
		else
			setWindowOpacity(opacity);
	}
	CATCH_EXCEPTION("MyToastMsg::startShow()");
}

Status_Group::Status_Group(QWidget *_parent)
: QGroupBox(_parent), rx("<font color=\\\"(green|red)\\\">|</font>|<br>"),
err_color("<font color=\"red\">"), normal_color("<font color=\"green\">"),
min_h(400), max_h(650), measure_err_count(0)
{
	setTitle("Статус");
	setAlignment(Qt::AlignHCenter);
	setMinimumHeight(min_h);
	tree = new QTreeView(this);
	tree->header()->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
    tree->header()->setSectionResizeMode(QHeaderView::ResizeToContents);
    tree->header()->setStretchLastSection(false); 
    tree->header()->hide();
	tree->setTextElideMode(Qt::ElideNone);
	tree->setToolTip("Древовидная схема состояний устройств МКПА");
	tree->setFont(instruments::mainFont());

	ibep_state_lab = new QLabel("<font color=\"red\">Нет соединения c ИБЭП</font>");
	ibep_state_lab->setAlignment(Qt::AlignHCenter);
	ibep_state_lab->setWordWrap(true);
	resist_lab = new QLabel(ResistClass::no_inf_str);
	resist_lab->setAlignment(Qt::AlignHCenter);
	
	QVBoxLayout *verticalLayout = new QVBoxLayout(this);
    verticalLayout->setContentsMargins(11, 11, 11, 11);

	tm_label = new QLabel(this);
//	tm_label->setContentsMargins(0,0,0,0);
//	tm_label->setAlignment(Qt::AlignHCenter);
	sensor_tm_label_1 = new QLabel(this);
	sensor_tm_label_2 = new QLabel(this);

	tm_gb = new QGroupBox(this);
	tm_gb->setCheckable(true);
	tm_gb->setContentsMargins(0, 0, 0, 0);
	tm_gb->setTitle("Температура бортовых систем");
	tm_gb->setAlignment(Qt::AlignHCenter);
	tm_gb->setStyleSheet("QGroupBox::indicator:checked {image: url(:images/arrow_up.png);} QGroupBox::indicator:unchecked {image: url(:images/arrow_down.png);} QGroupBox::indicator {width: 20px; height: 20px;}");
	
	tm_label->setText("<font color=\"red\">Нет информации</font>" );

	QGridLayout * sum_lay = new QGridLayout;
	sum_lay->addWidget(tm_label, 0, 0, 1, 2, Qt::AlignHCenter);
	sum_lay->addWidget(sensor_tm_label_1, 1, 0);
	sum_lay->addWidget(sensor_tm_label_2, 1, 1);
	QVBoxLayout* tm_lay = new QVBoxLayout(tm_gb);
	tm_lay->addLayout(sum_lay);
//	tm_lay->addWidget(tm_label);
//	tm_label->setText("<font color=\"red\">Нет информации</font>");

	u_utechki_label = new QLabel(this);
	u_utechki_label->setContentsMargins(0, 0, 0, 0);
	u_utechki_label->setAlignment(Qt::AlignHCenter);

	u_gb = new QGroupBox(this);
	u_gb->setCheckable(true);
	u_gb->setContentsMargins(0, 0, 0, 0);
	u_gb->setTitle("Несимметричность бортового питания");
	u_gb->setAlignment(Qt::AlignHCenter);
	u_gb->setStyleSheet("QGroupBox::indicator:checked {image: url(:images/arrow_up.png);} QGroupBox::indicator:unchecked {image: url(:images/arrow_down.png);} QGroupBox::indicator {width: 20px; height: 20px;}");
	u_utechki_label->setText("<font color=\"gray\">Нет информации</font>");
	QVBoxLayout* u_ut_lay = new QVBoxLayout(u_gb);
	u_ut_lay->addWidget(u_utechki_label);
	
	//Наработка БАО
	SZK_label = new QLabel(this);
	turret_SHPK_label = new QLabel(this);
	turret_UPK_label = new QLabel(this);
	OF_SHPK_label = new QLabel(this);
	OF_UPK_label = new QLabel(this);
	USD_SHPK_label = new QLabel(this);
	time_SHPK = new QLabel(this);
	time_UPK = new QLabel(this);

	work_BAO_gb = new QGroupBox(this);
	work_BAO_gb->setCheckable(true);
	work_BAO_gb->setTitle("Наработка СЧ БАО");
	work_BAO_gb->setAlignment(Qt::AlignHCenter);
	work_BAO_gb->setStyleSheet("QGroupBox::indicator:checked {image: url(:images/arrow_up.png);} QGroupBox::indicator:unchecked {image: url(:images/arrow_down.png);} QGroupBox::indicator {width: 20px; height: 20px;}");
	
	
	// Вывод 
	QVBoxLayout* BAO_lay = new QVBoxLayout(work_BAO_gb);
	BAO_lay->addWidget(SZK_label);
	BAO_lay->addWidget(turret_SHPK_label);
	BAO_lay->addWidget(turret_UPK_label);
	BAO_lay->addWidget(OF_SHPK_label);
	BAO_lay->addWidget(OF_UPK_label);
	BAO_lay->addWidget(USD_SHPK_label);
	BAO_lay->addWidget(time_SHPK);
	BAO_lay->addWidget(time_UPK);
	connect(&ITCObject::Instance(), &DataStructure::newBAOData, this, &Status_Group::connect_BAO);
	connect(&ITCObject::Instance(), &DataStructure::hasnewtdata_signal, this, &Status_Group::sensor_tm);
	connect(&ITCObject::Instance(), &DataStructure::updateU, this, &Status_Group::updateUUtechki);
	verticalLayout->addWidget(ibep_state_lab);
	verticalLayout->addWidget(resist_lab);
	verticalLayout->addWidget(tm_gb);
	verticalLayout->addWidget(u_gb);
	verticalLayout->addWidget(work_BAO_gb);

#if _MSC_VER < 1900
	ibep_state_lab->hide();
	resist_lab->hide();
	tm_gb->hide();
	u_gb->hide();
	work_BAO_gb->hide();
#endif

	verticalLayout->addWidget(tree);
    //verticalLayout->addItem(new QSpacerItem(20, 40, QSizePolicy::Minimum, QSizePolicy::Expanding));

    test_btn = new QPushButton("Протестировать МКПА",this);
	test_btn->setToolTip("Запуск диалогового окна тестирования устройств МКПА.");
    verticalLayout->addWidget(test_btn);

	reconfig_btn = new QPushButton("Реконфигурация МКПА",this);
	test_btn->setToolTip("Запуск диалогового окна реконфигурации устройств МКПА.");
    verticalLayout->addWidget(reconfig_btn);
	 
	tm_panel_list = ITCObject::Instance().getPanelNamesFunc();


	setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);

	tm_label->setVisible(false);
	sensor_tm_label_1->setVisible(false);
	sensor_tm_label_2->setVisible(false);
	tm_gb->setChecked(false);
	connect(tm_gb, SIGNAL(clicked(bool)), this, SLOT(changeTMShow(bool)));
	u_utechki_label->setVisible(false);
	u_gb->setChecked(false);
	connect(u_gb, SIGNAL(clicked(bool)), this, SLOT(change_u_utechki(bool)));
	//u_gb->setVisible() TODO 

// Наработка СЧ БАО
	SZK_label->setVisible(false);
	turret_SHPK_label->setVisible(false);
	turret_UPK_label->setVisible(false);
	OF_SHPK_label->setVisible(false);
	OF_UPK_label->setVisible(false);
	USD_SHPK_label->setVisible(false);
	time_SHPK->setVisible(false);
	time_UPK->setVisible(false);
	work_BAO_gb->setChecked(false);

	tm_fix.insert(0, 0);
	tm_fix.insert(1, 1);
	tm_fix.insert(2, 2);
	tm_fix.insert(3, 5);
	tm_fix.insert(4, 6);
	tm_fix.insert(5, 11);
	tm_fix.insert(6, 3);
	tm_fix.insert(7, 4);
	tm_fix.insert(8, 7);
	tm_fix.insert(9, 8);
	tm_fix.insert(10, 9);
	tm_fix.insert(11, 10);

	connect(work_BAO_gb, SIGNAL(clicked(bool)), this, SLOT(changeBAOshow(bool)));

	resist_err_dial.setFont(instruments::mainFont());

	measure_err_dial.setText("Срыв трех измерений подряд. Рекомендуется остановить процесс, "\
								"\nснять бортовое питание и проанализировать проблему.");
}


void Status_Group::sensor_tm(QVariantList sensor_tm_list)
{
	//  для проверки
	// QVariantList sensor_tm_list = QVariantList() << 35 << 1 << 3 << 4 << 72 << 1 << 15 << 8 << 25 << 9 << 7 << 11;
	temp_min = 15;
	temp_max = 35;
	QStringList sensor_tm_panel_list = QStringList() << "ТДМТ1" << "ТДМТ2" << "ТДМТ3" << "ТБРТК1" << "ТБРТК2" << "ТАФАР" << "ТБКУП1" << "ТБКУП2" << "ТБАО1" << "ТБАО2" << "ТБАО3" << "ТБАО4";
	QString str_1 = "";
	str_1 += "<table width='100%'>";
	QString str_2 = "";
	str_2 += "<table width='100%'>";
	for (int i = 0; i < sensor_tm_list.count() / 2; ++i)
	{
		double tm = sensor_tm_list[tm_fix[i]].toDouble();
		QString tm_str = QString("%1%2C°").arg(((tm >= temp_min) && (tm <= temp_max)) ? normal_color : err_color).arg(tm);
		str_1 += QString("<tr><td width='85%'>%1</td><td width='15%'align='right'>%2</td></tr></font>")
			.arg(sensor_tm_panel_list[i])
			.arg(tm_str);
	}
	for (int i = sensor_tm_list.count() / 2; i < sensor_tm_list.count(); ++i)
	{
		double tm = sensor_tm_list[tm_fix[i]].toDouble();
		QString tm_str = QString("%1%2C°").arg(((tm >= temp_min) && (tm <= temp_max)) ? normal_color : err_color).arg(tm);
		str_2 += QString("<tr><td width='85%'>%1</td><td width='15%'align='right'>%2</td></tr></font>")
			.arg(sensor_tm_panel_list[i])
			.arg(tm_str);
	}
	str_1 += "</table>";
	sensor_tm_label_1->setText(str_1);
	str_2 += "</table>";
	sensor_tm_label_2->setText(str_2);
}

void Status_Group::connect_BAO(QString name, int com_code)
{
	QString str_BAO = "";
	QString td_1 = "<tr><td width='85%'>", td_2 = "<td width='15%' align='right'>";
	if (name == "SZK")
	{
		str_BAO = QString("%1 Открытий/закрытий СЗК %2 циклов: %3").arg(td_1).arg(td_2).arg(com_code);
		SZK_label->setText(str_BAO);
		//SZK_label->setText("Открытий/закрытий СЗК " + QString::number(com_code) + " цикл");
	}
	if (name == "turret_SHPK")
	{
		str_BAO = QString("%1 Привод турели ШПК %2 циклов: %3").arg(td_1).arg(td_2).arg(com_code);
		turret_SHPK_label->setText(str_BAO);
		//turret_SHPK_label->setText("Привод турели ШПК " + QString::number(com_code) + " цикл");
	}
	if (name == "turret_UPK")
	{
		str_BAO = QString("%1 Привод турели УПК %2 циклов: %3").arg(td_1).arg(td_2).arg(com_code);
		turret_UPK_label->setText(str_BAO);
		//turret_UPK_label->setText("Привод турели УПК " + QString::number(com_code) + " цикл");
	}
	if (name == "OF_SHPK")
	{
		str_BAO = QString("%1 Привод фокусирования ШПК %2 шагов: %3").arg(td_1).arg(td_2).arg(com_code);
		OF_SHPK_label->setText(str_BAO);
		//OF_SHPK_label->setText("Привод фокусирования ШПК " + QString::number(com_code) + " цикл");
	}
	if (name == "OF_UPK")
	{
		str_BAO = QString("%1 Привод фокусирования УПК %2 шагов: %3").arg(td_1).arg(td_2).arg(com_code);
		OF_UPK_label->setText(str_BAO);
		//OF_UPK_label->setText("Привод фокусирования УПК " + QString::number(com_code) + " цикл");
	}
	if (name == "USD_SHPK")
	{
		str_BAO = QString("%1 Привод диафрагм ШПК %2 циклов: %3").arg(td_1).arg(td_2).arg(com_code);
		USD_SHPK_label->setText(str_BAO);
		//USD_SHPK_label->setText("Привод диафрагм ШПК " + QString::number(com_code) + " цикл");
	}
	if (name == "t_SHPK")
	{
		str_BAO = QString("%1 ШПК %2 %3 мин").arg(td_1).arg(td_2).arg(com_code);
		time_SHPK->setText(str_BAO);
		//time_SHPK->setText("ШПК " + QString::number(com_code) + " мин");
	}
	if (name == "t_UPK")
	{
		str_BAO = QString("%1 УПК %2 %3 мин").arg(td_1).arg(td_2).arg(com_code);
		time_UPK->setText(str_BAO);
		//time_UPK->setText("УПК " + QString::number(com_code) + " мин");
	}
}

void Status_Group::setDefaultModel(QAbstractItemModel* model)
{
	try
	{
		//Trace T("Status_Group::setDefaultModel");
		tree->setModel(model);
		tree->expandAll();
		tree->resizeColumnToContents(1);
	}
	CATCH_EXCEPTION("Status_Group::setDefaultModel()");
}
void Status_Group::expandAll()
{
	try
	{
		//Trace T("Status_Group::expandAll");
		tree->expandAll();
	}
	CATCH_EXCEPTION("Status_Group::expandAll()");
}

void Status_Group::updateTreeColumnSize()
{
	try
	{
		//Trace T("Status_Group::updateTreeColumnSize");
		tree->expandAll();
		tree->resizeColumnToContents(1);
	}
	CATCH_EXCEPTION("Status_Group::updateTreeColumnSize()");
}

void Status_Group::updateUUtechki(double u, double u_et)
{
	try
	{
		QString u_state = "";

		u_state += QString("Несимметричность бортового питания:%1 %2В</font>").arg((fabs(u) <= u_et) ? normal_color : err_color).arg(u, 0, 'E', 3);

		//Trace T("Status_Group::updateKP100State ibep_state");
		if (fabs(u) > u_et)
			if (!u_err_dial.getCheckState() && !u_err_dial.isVisible())
			{
				u_err_dial.setText(QString("Несимметричность бортового питания : %1В").arg(u));
				u_err_dial.show();
			}

		u_utechki_label->setText(u_state);
		u_utechki_label->adjustSize();
	}
	CATCH_EXCEPTION("Status_Group::updateUUtechki()");
}

void Status_Group::updateKP100State(double u)
{
	try
	{
		QString ibep_state = "";

		ibep_state += QString("Напр:%1 %2В</font>").arg(((u <= 25) || (u > 30)) ? err_color : normal_color).arg(u, 0, 'g', 5);
		
		//Trace T("Status_Group::updateKP100State ibep_state");
		ibep_state_lab->setText(ibep_state);	
		ibep_state_lab->adjustSize();
	}
	CATCH_EXCEPTION("Status_Group::updateKP100State()");
}

void Status_Group::updateIbepState(QString state_str)
{
	try
	{
		ibep_state_lab->setText(state_str);	
	}
	CATCH_EXCEPTION("Status_Group::updateIbepState()");
}

void Status_Group::updateResist(QString str)
{
	try
	{
		resist_lab->setText(str);
		measure_err_count = 0;
	}
	CATCH_EXCEPTION("Status_Group::updateResist()");
}

void Status_Group::updateTM(QVariantList tm_list)
{
	QString str = "";
	str += "<table width='100%'>";// border='1' bordercolor='black'>";
	for(int i = 0; i < tm_list.count(); ++i)
	{
		double tm = tm_list[i].toDouble();
		QString tm_str = QString("%1%2C°").arg(((tm > 15) && (tm < 35)) ? normal_color : err_color)
									  .arg(tm, 0, 'f', 1);

		if(!tm)
			tm_str = "<font color=\"black\">-";

		str += QString("<tr><td width='85%'>%1</td><td width='15%'align='right'>%2</td></tr></font>")
						.arg(tm_panel_list[i])
						.arg(tm_str);
	}
	str += "</table>";
	tm_label->setText(str);
}

void Status_Group::changeTMShow(bool is_show)
{
	tm_label->setVisible(is_show);
	sensor_tm_label_1->setVisible(is_show);
	sensor_tm_label_2->setVisible(is_show);
//	is_show ? setFixedHeight(max_h) : setFixedHeight(min_h); 
}

void Status_Group::change_u_utechki(bool u_utechki_show)
{
	//u_gb->setVisible(u_utechki_show);
	u_utechki_label->setVisible(u_utechki_show);
}

// BAO
void Status_Group::changeBAOshow(bool bao_show)
{
	SZK_label->setVisible(bao_show);
	turret_SHPK_label->setVisible(bao_show);
	turret_UPK_label->setVisible(bao_show);
	OF_SHPK_label->setVisible(bao_show);
	OF_UPK_label->setVisible(bao_show);
	USD_SHPK_label->setVisible(bao_show);
	time_SHPK->setVisible(bao_show);
	time_UPK->setVisible(bao_show);
//	bao_show ? setFixedHeight(max_h) : setFixedHeight(min_h); // размер окна ниже 
}

void Status_Group::errorRp(double Rp, double et)
{
	if (!resist_err_dial.getCheckState() && !resist_err_dial.isVisible())
	{
		resist_err_dial.setText(resist_err_msg.arg("+").arg(Rp / 1000).arg(et / 1000));
		resist_err_dial.show();
		ITCObject::Instance().getAutoExecThread().getEvaluator()->abortAll();
	}
}

void Status_Group::errorRm(double Rm, double et)
{
	if (!resist_err_dial.getCheckState() && !resist_err_dial.isVisible())
	{
		resist_err_dial.setText(resist_err_msg.arg("-").arg(Rm / 1000).arg(et / 1000));
		resist_err_dial.show();
		ITCObject::Instance().getAutoExecThread().getEvaluator()->abortAll();
	}
}

void Status_Group::showMeasureResistErr()
{
	resist_lab->setText(ResistClass::no_inf_str);
	if ((++measure_err_count >= 3) && !measure_err_dial.getCheckState() 
			&& !measure_err_dial.isVisible())
	{
		measure_err_dial.show();
		measure_err_count = 0;
	}
}

BVPanel::BVPanel(QWidget* parent) : QGroupBox(parent)
{
	setTitle("Управление БВ");
	QVBoxLayout* v_lay = new QVBoxLayout(this);
	//v_lay->setContentsMargins(5, 5, 5, 5);
		
	bv_lab = new QLabel("БВ 00:00:00");
	utc_lab = new QLabel("UTC 00:00:00 00.00.0000");
		
	start_bv_btn = new QPushButton("ПУСК БВ");
	start_bv_btn->setMinimumHeight(25);
	stop_bv_btn = new QPushButton("СТОП БВ");
	stop_bv_btn->setMinimumHeight(25);
	set_bv_btn = new QPushButton("УСТАНОВИТЬ БВ");
	set_bv_btn->setMinimumHeight(25);
	set_utc_btn = new QPushButton("УСТАНОВИТЬ UTC");
	set_utc_btn->setMinimumHeight(25);

	QHBoxLayout* h_lay1 = new QHBoxLayout;
	h_lay1->addWidget(bv_lab);
	h_lay1->addWidget(utc_lab, 0, Qt::AlignRight);

	QVBoxLayout* v_lay1 = new QVBoxLayout;
	v_lay1->addWidget(start_bv_btn);
	v_lay1->addWidget(set_bv_btn);

	QVBoxLayout* v_lay2 = new QVBoxLayout;
	v_lay2->addWidget(stop_bv_btn);
	v_lay2->addWidget(set_utc_btn);

	QHBoxLayout* h_lay2 = new QHBoxLayout;
	h_lay2->addLayout(v_lay1);
	h_lay2->addLayout(v_lay2);

	v_lay->addLayout(h_lay1);
	v_lay->addLayout(h_lay2);
	setMinimumHeight(130);

	connect(start_bv_btn,	SIGNAL(clicked()), this, SLOT(startBV()));
	connect(stop_bv_btn,	SIGNAL(clicked()), this, SLOT(stopBV()));
	connect(set_bv_btn,		SIGNAL(clicked()), this, SLOT(setBV()));
	connect(set_utc_btn,	SIGNAL(clicked()), this, SLOT(setUTC()));
}

void BVPanel::updateTime(int bv, QDateTime utc)
{
	quint16 hours = quint16(bv / 900);// bv * 4 / 3600
	bv_lab->setText(QString("%1").arg(hours,2, 10, QChar('0')) + QTime(0,0,0,0).addSecs(bv * 4).toString(":mm:ss"));
	if (utc.isValid())
		utc_lab->setText("UTC " + utc.toString("hh:mm:ss dd.MM.yyyy"));
	else
		utc_lab->setText(""/*"Некорректная метка времени"*/);
}

void BVPanel::startBV()
{
	ITCObject::Instance().urgentEval("ПУСК_БВ()");
}

void BVPanel::stopBV()
{
	ITCObject::Instance().urgentEval("СТОП_БВ()");
}

void BVPanel::setBV()
{
	BVTimeEdit* bv_edit = new BVTimeEdit(this);
	MyTimeEditMsg edit_msg(bv_edit);
	edit_msg.setWindowTitle("Введите БВ");
	if(QDialog::Accepted == edit_msg.exec())
		ITCObject::Instance().urgentEval(QString("УСТ_БВ(\"%1\")").arg(bv_edit->time().toString("hh:mm:ss")));
}

void BVPanel::setUTC()
{
	QDateTimeEdit* utc_edit = new QDateTimeEdit(this);
	utc_edit->setMinimumDate(QDate(2000,1,1));
	MyTimeEditMsg edit_msg(utc_edit);
	edit_msg.setWindowTitle("Введите UTC");
	if(QDialog::Accepted == edit_msg.exec())
		ITCObject::Instance().urgentEval(QString("УСТ_UTC(\"%1\")").arg(utc_edit->dateTime().toString("yyyy.MM.dd hh:mm:ss")));
}
