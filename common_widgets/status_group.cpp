#include "Status_Group.h"
#include "../MKPA_state.h"

Status_Group::Status_Group(QWidget *_parent) : QGroupBox(_parent)
{
	this->setTitle(tr("Ñòàòóñ"));
	QFont font;
    font.setPointSize(11);
    font.setBold(true);
    font.setFamily(QString::fromUtf8("Arial"));

	setFixedHeight(205);

	states_tbl = new QTableView(this);
	states_tbl->verticalHeader()->hide();
	states_tbl->setWordWrap(true);
	states_tbl->setModel(&MKPASTATE::Instance());
	states_tbl->setFont(font);
	states_tbl->setColumnWidth(0,100);
	states_tbl->setColumnWidth(1,100);
	states_tbl->horizontalHeader()->setResizeMode(QHeaderView::ResizeToContents);

	verticalLayout = new QVBoxLayout(this);
    verticalLayout->setContentsMargins(11, 11, 11, 11);

    verticalLayout->addWidget(states_tbl);

    verticalSpacer = new QSpacerItem(20, 40, QSizePolicy::Minimum, QSizePolicy::Expanding);

    verticalLayout->addItem(verticalSpacer);

    test_btn = new QPushButton("Ïðîòåñòèðîâàòü ÌÊÏÀ",this);
    verticalLayout->addWidget(test_btn);
	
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

    emergency_btn = new QPushButton("ÀÂÀÐÈÉÍÛÉ ÎÑÒÀÍÎÂ",this);
	emergency_btn->setFont(font3);

    verticalLayout->addWidget(emergency_btn);
}