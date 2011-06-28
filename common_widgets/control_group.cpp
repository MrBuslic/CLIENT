#include "control_group.h"

control_group::control_group(QWidget *parent): QGroupBox(parent)
{
    QVBoxLayout *vertical_layout = new QVBoxLayout(this);

	setObjectName(QString::fromUtf8("control_group"));
	setFixedSize(450,170);
	exec_btn = new QPushButton("ВЫПОЛНИТЬ");
	return_btn = new QPushButton("Вернуться к процессу");
	add_btn = new QPushButton("Добавить");
    clear_btn = new QPushButton("Очистить");
	save_btn = new QPushButton("Сохранить");
	del_btn = new QPushButton("Удалить");
	load_btn = new QPushButton("Загрузить");

    QGridLayout *tmp_grid_layout = new QGridLayout;
    
	tmp_grid_layout->addWidget(exec_btn, 0, 0);
    tmp_grid_layout->addWidget(add_btn, 1, 0);
    tmp_grid_layout->addWidget(save_btn, 0, 1);
    tmp_grid_layout->addWidget(del_btn, 2, 0);
    tmp_grid_layout->addWidget(clear_btn, 2, 1);
    tmp_grid_layout->addWidget(load_btn, 1, 1);

    ///////////////////////////////////Имя добавленной команды на панели управления////////////////////////////////
    /*name_lab = new QLabel(this);
    name_lab->setObjectName(QString::fromUtf8("name_lab"));
    tmp_vertical_layout->addWidget(name_lab);*/
    /////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    setTitle("Управление");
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
