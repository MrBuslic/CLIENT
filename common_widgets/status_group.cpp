#include "Status_Group.h"
#include "../MKPA_state.h"

Status_Group::Status_Group(QWidget *_parent) : QGroupBox(_parent)
{
	this->setObjectName(QString::fromUtf8("this"));
	this->setTitle(tr("Ñòàòóñ"));

   /* QSizePolicy sizePolicy1(QSizePolicy::Fixed, QSizePolicy::Fixed);
    sizePolicy1.setHorizontalStretch(0);
    sizePolicy1.setVerticalStretch(0);
    sizePolicy1.setHeightForWidth(this->sizePolicy().hasHeightForWidth());
    
	this->setSizePolicy(sizePolicy1);
    this->setMinimumSize(QSize(280, 250));
    this->setMaximumSize(QSize(280, 250));*/
	setFixedSize(280,250);

	states_tbl = new QTableView(this);
	states_tbl->setModel(&MKPASTATE::Instance());

	verticalLayout_4 = new QVBoxLayout(this);
    verticalLayout_4->setSpacing(6);
    verticalLayout_4->setContentsMargins(11, 11, 11, 11);
    verticalLayout_4->setObjectName(QString::fromUtf8("verticalLayout_4"));
    
	verticalLayout_5 = new QVBoxLayout();
    verticalLayout_5->setSpacing(6);
    verticalLayout_5->setObjectName(QString::fromUtf8("verticalLayout_5"));
	verticalLayout_5->addWidget(states_tbl);

    verticalLayout_4->addLayout(verticalLayout_5);

    verticalSpacer = new QSpacerItem(20, 40, QSizePolicy::Minimum, QSizePolicy::Expanding);

    verticalLayout_4->addItem(verticalSpacer);

    test_btn = new QPushButton(this);
    test_btn->setObjectName(QString::fromUtf8("test_btn"));
    test_btn->setText(tr("Ïðîòåñòèðîâàòü ÌÊÏÀ"));
    verticalLayout_4->addWidget(test_btn);
	
    //*********red***************
    QBrush brush(QColor(255, 0, 0, 255));
    brush.setStyle(Qt::SolidPattern);
    red_palette.setBrush(QPalette::Active, QPalette::WindowText, brush);
    red_palette.setBrush(QPalette::Inactive, QPalette::WindowText, brush);
    QBrush brush1(QColor(122, 124, 126, 255));
    brush1.setStyle(Qt::SolidPattern);
    red_palette.setBrush(QPalette::Disabled, QPalette::WindowText, brush1);

    //******************************

    //************green**************
    QBrush brush2(QColor(85, 170, 0, 255));
    brush2.setStyle(Qt::SolidPattern);
    green_palette.setBrush(QPalette::Active, QPalette::WindowText, brush2);
    green_palette.setBrush(QPalette::Inactive, QPalette::WindowText, brush2);
    green_palette.setBrush(QPalette::Disabled, QPalette::WindowText, brush1);

    //********************************

    //***************orange********
    QBrush brush3(QColor(255, 170, 0, 255));
    brush3.setStyle(Qt::SolidPattern);
    orange_palette.setBrush(QPalette::Active, QPalette::WindowText, brush3);
    orange_palette.setBrush(QPalette::Inactive, QPalette::WindowText, brush3);
    orange_palette.setBrush(QPalette::Disabled, QPalette::WindowText, brush1);

	QPalette palette3;
    palette3.setBrush(QPalette::Active, QPalette::ButtonText, brush);
    palette3.setBrush(QPalette::Inactive, QPalette::ButtonText, brush);
    palette3.setBrush(QPalette::Disabled, QPalette::ButtonText, brush1);

	QFont font3;
    font3.setFamily(QString::fromUtf8("Arial"));
    font3.setPointSize(11);
    font3.setBold(true);
    font3.setWeight(75);

    emergency_btn = new QPushButton(this);
    emergency_btn->setObjectName(QString::fromUtf8("emergency_btn"));
	emergency_btn->setText(tr("ÀÂÀÐÈÉÍÛÉ ÎÑÒÀÍÎÂ"));
	emergency_btn->setFont(font3);

    verticalLayout_4->addWidget(emergency_btn);
}