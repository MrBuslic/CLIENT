#include "Status_Group.h"
#include "../MKPA_state.h"
#include "../common_functions/instruments.h"
#include "../additional_thread/execThread.h"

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
	QGraphicsDropShadowEffect *effect = new QGraphicsDropShadowEffect();
	label = new QLabel();
	label->setFont(font);
	setWindowOpacity(1);
	updateTimer = new QTimer();
	connect(updateTimer,SIGNAL(timeout()),this,SLOT(updateOpacity()));
	h_layout->addWidget(grb);
	h_layout->setMargin(0);
	h_layout2->addWidget(label);
}
void MyToastMsg::startShow(QString device,QString state)
{
	updateTimer->stop();
	close();
	opacity = 1.0;
	label->setText("Устройство: "+device+"\nCостояние: "+state);
	int x = QApplication::desktop()->width()/2-label->width()/2;
	move(QPoint(x,0));
	show();
	updateTimer->start(50);
}
void MyToastMsg::updateOpacity()
{
	opacity-=0.025;
	(opacity<=0) ? close() :	setWindowOpacity(opacity);
}

Status_Group::Status_Group(QWidget *_parent) : QGroupBox(_parent)
{
	setTitle("Статус");
	setFixedHeight(280);

	states_tbl = new QTableView(this);
	states_tbl->verticalHeader()->hide();
	states_tbl->setWordWrap(true);
	states_tbl->setFont(instruments::firstFont());
	states_tbl->setColumnWidth(0,100);
	states_tbl->horizontalHeader()->setStretchLastSection(true);
	states_tbl->setFixedHeight(208);
	states_tbl->setToolTip("Таблица утсройств и их состояний.");
	
	verticalLayout = new QVBoxLayout(this);
    verticalLayout->setContentsMargins(11, 11, 11, 11);

    verticalLayout->addWidget(states_tbl);

    verticalLayout->addItem(new QSpacerItem(20, 40, QSizePolicy::Minimum, QSizePolicy::Expanding));

    test_btn = new QPushButton("Протестировать МКПА",this);
	test_btn->setToolTip("Запуск диалогового окна тестирования устройств МКПА.");
    verticalLayout->addWidget(test_btn);
	MyToastMsg* mtm = new MyToastMsg(this);
	connect(&ITCObject::Instance(),SIGNAL(makeToastMsg(QString,QString)),mtm,SLOT(startShow(QString,QString)));
}
