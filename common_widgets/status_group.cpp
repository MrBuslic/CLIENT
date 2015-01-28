#include "Status_Group.h"
#include "../MKPA_state.h"
#include "../common_functions/instruments.h"
#include "../additional_thread/itc_object.h"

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
		Trace T(QString("MyToastMsg::startShow %1 %2").arg(device).arg(state).toStdString());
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
		Trace T("MyToastMsg::updateOpacity");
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

Status_Group::Status_Group(QWidget *_parent) : QGroupBox(_parent)
{
	setTitle("Статус");
	setFixedHeight(280);
	tree = new QTreeView(this);
	tree->header()->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
    tree->header()->setResizeMode(QHeaderView::ResizeToContents);
    tree->header()->setStretchLastSection(false); 
    tree->header()->hide();
	tree->setTextElideMode(Qt::ElideNone);
	tree->setToolTip("Древовидная схема состояний устройств МКПА");
	tree->setFont(instruments::mainFont());

	ibep_state_lab = new QLabel("<font color=\"red\">Нет соединения c ИБЭП</font>");
	
	QVBoxLayout *verticalLayout = new QVBoxLayout(this);
    verticalLayout->setContentsMargins(11, 11, 11, 11);
	
	verticalLayout->addWidget(ibep_state_lab);
	verticalLayout->addWidget(tree);
    //verticalLayout->addItem(new QSpacerItem(20, 40, QSizePolicy::Minimum, QSizePolicy::Expanding));

    test_btn = new QPushButton("Протестировать МКПА",this);
	test_btn->setToolTip("Запуск диалогового окна тестирования устройств МКПА.");
    verticalLayout->addWidget(test_btn);

	reconfig_btn = new QPushButton("Реконфигурация МКПА",this);
	test_btn->setToolTip("Запуск диалогового окна реконфигурации устройств МКПА.");
    verticalLayout->addWidget(reconfig_btn);
}

void Status_Group::setDefaultModel(QAbstractItemModel* model)
{
	try
	{
		Trace T("Status_Group::setDefaultModel");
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
		Trace T("Status_Group::expandAll");
		tree->expandAll();
	}
	CATCH_EXCEPTION("Status_Group::expandAll()");
}

void Status_Group::updateTreeColumnSize()
{
	try
	{
		Trace T("Status_Group::updateTreeColumnSize");
		tree->expandAll();
		tree->resizeColumnToContents(1);
	}
	CATCH_EXCEPTION("Status_Group::updateTreeColumnSize()");
}

void Status_Group::updateKP100State(double u)
{
	try
	{
		QString ibep_state = "";
		QString err_color = "<font color=\"red\">";
		QString normal_color = "<font color=\"green\">";

		ibep_state += QString("Напр:%1 %2В</font>; ").arg(((u <= 25) || (u > 30)) ? err_color : normal_color).arg(u, 0, 'g', 5);
		
		Trace T("Status_Group::updateKP100State ibep_state");
		ibep_state_lab->setText(ibep_state);	
		ibep_state_lab->adjustSize();
	}
	CATCH_EXCEPTION("Status_Group::updateKP100State()");
}

void Status_Group::updateIbepState(double U, double I, double P, int Rmin, int Rmax)
{
	try
	{
		QString ibep_state = "";
		QString err_color = "<font color=\"red\">";
		QString normal_color = "<font color=\"green\">";

		ibep_state += QString("Напр:%1 %2В</font>; ").arg(((U <= 25) || (U > 30)) ? err_color : normal_color).arg(U, 0, 'g', 5);
		ibep_state += QString("Ток:%1 %2А</font>; ").arg(((I <= 0) || (I > 40)) ? err_color : normal_color).arg(I, 0, 'g', 5);
		ibep_state += QString("Мощ:%1 %2Вт</font>; ").arg((P <= 0) ? err_color : normal_color).arg(P, 0, 'g',5);
		ibep_state += QString("<br>R-:%1 %2КОм</font>; ").arg((Rmin < 0) ? err_color : normal_color, 5).arg(Rmin/1000);
		ibep_state += QString("R+:%1 %2КОм</font>.").arg((Rmax < 0) ? err_color : normal_color, 5).arg(Rmax/1000);
		
		Trace T("Status_Group::updateIbepState ibep_state");

		MKPASTATE::Instance().setIbepState(U, I, P, Rmin, Rmax);
		LOGSMODEL::Instance().saveIbepState(MKPASTATE::Instance().getIbepState());
		ibep_state_lab->setText(ibep_state);	
		ibep_state_lab->adjustSize();
	}
	CATCH_EXCEPTION("Status_Group::updateIbepState()");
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


