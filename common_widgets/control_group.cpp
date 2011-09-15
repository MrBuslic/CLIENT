#include "control_group.h"

control_group::control_group(QWidget *parent): QGroupBox(parent)
{
    QVBoxLayout *vertical_layout = new QVBoxLayout(this);

	setObjectName(QString::fromUtf8("control_group"));
	setFixedHeight(170);
	exec_btn = new QPushButton("ÂÛÏÎËÍÈÒÜ");
	return_btn = new QPushButton("Âåğíóòüñÿ ê ïğîöåññó");
	return_btn->setEnabled(false);
	add_btn = new QPushButton("Äîáàâèòü");
	save_btn = new QPushButton("Ñîõğàíèòü");
	del_btn = new QPushButton("Óäàëèòü");
	load_btn = new QPushButton("Çàãğóçèòü");

    QGridLayout *tmp_grid_layout = new QGridLayout;
    
    tmp_grid_layout->addWidget(add_btn, 0, 0);
	tmp_grid_layout->addWidget(del_btn, 0, 1);
    tmp_grid_layout->addWidget(save_btn, 1, 0);
    tmp_grid_layout->addWidget(load_btn, 1, 1);

    setTitle("Óïğàâëåíèå");
    vertical_layout->addLayout(tmp_grid_layout);
	vertical_layout->addWidget(exec_btn);
    vertical_layout->addWidget(return_btn);

}

control_group::~control_group()
{
}
void control_group::changeButtonsStatus(bool status)
{
	exec_btn->setEnabled(status);
	save_btn->setEnabled(status);
	load_btn->setEnabled(status);
}

control_group_auto::control_group_auto(QWidget *parent): QGroupBox(parent)
{
	setObjectName(QString::fromUtf8("control_group"));
	setFixedHeight(180);

	add_btn = new QPushButton("Äîáàâèòü");
	add_btn->setFixedHeight(40);
	check_btn = new QPushButton("Ïğîâåğèòü \n íà îøèáêè");
	check_btn->setFixedHeight(40);
	del_btn = new QPushButton("Óäàëèòü");
	del_btn->setFixedHeight(40);
	debug_btn = new QPushButton("Îòëàäèòü");
	debug_btn->setFixedHeight(40);
	exec_btn = new QPushButton("ÇÀÏÓÑÊ");
	exec_btn->setFixedHeight(40);

    QGridLayout *tmp_grid_layout = new QGridLayout(this);
	tmp_grid_layout->addWidget(add_btn, 0, 0);
    tmp_grid_layout->addWidget(check_btn, 1, 0);
    tmp_grid_layout->addWidget(del_btn, 0, 1);
    tmp_grid_layout->addWidget(debug_btn, 1, 1);
	tmp_grid_layout->addWidget(exec_btn,2,0,1,2);
	debug_btn->setEnabled(false);

    setTitle("Óïğàâëåíèå");
}

control_group_auto::~control_group_auto()
{
}

void control_group_auto::setButtonsStatus(bool status)
{
	exec_btn->setEnabled(status);
	check_btn->setEnabled(status);
}