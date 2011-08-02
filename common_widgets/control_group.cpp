#include "control_group.h"

control_group::control_group(QWidget *parent): QGroupBox(parent)
{
    QVBoxLayout *vertical_layout = new QVBoxLayout(this);

	setObjectName(QString::fromUtf8("control_group"));
	setFixedHeight(170);
	exec_btn = new QPushButton("ÂÛÏÎËÍÈÒÜ");
	return_btn = new QPushButton("Âåğíóòüñÿ ê ïğîöåññó");
	add_btn = new QPushButton("Äîáàâèòü");
    clear_btn = new QPushButton("Î÷èñòèòü");
	save_btn = new QPushButton("Ñîõğàíèòü");
	del_btn = new QPushButton("Óäàëèòü");
	load_btn = new QPushButton("Çàãğóçèòü");

    QGridLayout *tmp_grid_layout = new QGridLayout;
    
	tmp_grid_layout->addWidget(exec_btn, 0, 0);
    tmp_grid_layout->addWidget(add_btn, 1, 0);
    tmp_grid_layout->addWidget(save_btn, 0, 1);
    tmp_grid_layout->addWidget(del_btn, 2, 0);
    tmp_grid_layout->addWidget(clear_btn, 2, 1);
    tmp_grid_layout->addWidget(load_btn, 1, 1);

    setTitle("Óïğàâëåíèå");
    vertical_layout->addLayout(tmp_grid_layout);
    vertical_layout->addWidget(return_btn);

}

control_group::~control_group()
{
}

void control_group::changeButtonsStatus()
{
	bool status = !exec_btn->isEnabled();
	exec_btn->setEnabled(status);
	save_btn->setEnabled(status);
	load_btn->setEnabled(status);	

}

control_group_auto::control_group_auto(QWidget *parent): QGroupBox(parent)
{
	setObjectName(QString::fromUtf8("control_group"));
	setFixedHeight(120);
	exec_btn = new QPushButton("ÏÓÑÊ");
	add_btn = new QPushButton("Äîáàâèòü");
	debug_btn = new QPushButton("Îòëàäèòü");
    clear_btn = new QPushButton("Î÷èñòèòü");
	check_btn = new QPushButton("Ïğîâåğêà");
    QGridLayout *tmp_grid_layout = new QGridLayout(this);
    
	tmp_grid_layout->addWidget(exec_btn, 0, 0);
    tmp_grid_layout->addWidget(add_btn, 1, 0);
    tmp_grid_layout->addWidget(debug_btn, 0, 1);
    tmp_grid_layout->addWidget(clear_btn, 1, 1);
	tmp_grid_layout->addWidget(check_btn,2,0,1,2);

    setTitle("Óïğàâëåíèå");
}

control_group_auto::~control_group_auto()
{
}

void control_group_auto::changeButtonsStatus()
{
	bool status = !exec_btn->isEnabled();
	exec_btn->setEnabled(status);
	debug_btn->setEnabled(status);
	check_btn->setEnabled(status);
}