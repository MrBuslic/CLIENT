#include "Status_Group.h"
#include "../MKPA_state.h"
#include "../common_functions/instruments.h"

Status_Group::Status_Group(QWidget *_parent) : QGroupBox(_parent)
{
	setTitle("Статус");
	setFixedHeight(275);

	states_tbl = new QTableView(this);
	states_tbl->verticalHeader()->hide();
	states_tbl->setWordWrap(true);
	states_tbl->setFont(instruments::firstFont());
	states_tbl->setColumnWidth(0,100);
	states_tbl->horizontalHeader()->setStretchLastSection(true);
	states_tbl->setFixedHeight(225);

	verticalLayout = new QVBoxLayout(this);
    verticalLayout->setContentsMargins(11, 11, 11, 11);

    verticalLayout->addWidget(states_tbl);

    verticalLayout->addItem(new QSpacerItem(20, 40, QSizePolicy::Minimum, QSizePolicy::Expanding));

    test_btn = new QPushButton("Протестировать МКПА",this);
    verticalLayout->addWidget(test_btn);
	
}