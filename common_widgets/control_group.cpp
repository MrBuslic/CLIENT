#include "control_group.h"

control_group::control_group(QWidget *parent): QGroupBox(parent)
{
    QVBoxLayout *tmp_vertical_layout = new QVBoxLayout;

	setObjectName(QString::fromUtf8("control_group"));
	setFixedSize(280,180);
    /*setMinimumSize(QSize(280, 180));
    setMaximumSize(QSize(280, 180));*/
    
	exec_btn = new QPushButton(this);
    exec_btn->setObjectName(QString::fromUtf8("exec_btn"));
	return_btn = new QPushButton(this);
    return_btn->setObjectName(QString::fromUtf8("return_btn"));
    
	add_btn = new QPushButton(this);
    add_btn->setObjectName(QString::fromUtf8("add_btn"));
    
	clear_btn = new QPushButton(this);
    clear_btn->setObjectName(QString::fromUtf8("clear_btn"));
    
	save_btn = new QPushButton(this);
    save_btn->setObjectName(QString::fromUtf8("save_btn"));
    
	del_btn = new QPushButton(this);
    del_btn->setObjectName(QString::fromUtf8("del_btn"));
    
	load_btn = new QPushButton(this);
    load_btn->setObjectName(QString::fromUtf8("load_btn"));

    QGridLayout *tmp_grid_layout = new QGridLayout;
    
	tmp_grid_layout->addWidget(exec_btn, 0, 0);
    tmp_grid_layout->addWidget(add_btn, 1, 0);
    tmp_grid_layout->addWidget(save_btn, 0, 1);
    tmp_grid_layout->addWidget(del_btn, 2, 0);
    tmp_grid_layout->addWidget(clear_btn, 2, 1);
    tmp_grid_layout->addWidget(load_btn, 1, 1);

    ///////////////////////////////////Имя добавленной команды на панели управления////////////////////////////////
    name_lab = new QLabel(this);
    name_lab->setObjectName(QString::fromUtf8("name_lab"));
    tmp_vertical_layout->addWidget(name_lab);
    /////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    setTitle(QObject::tr("Управление"));
	exec_btn->setText(QObject::tr("ВЫПОЛНИТЬ"));
	return_btn->setText(QObject::tr("Вернуться к процессу"));
    add_btn->setText(QObject::tr("Добавить"));
    clear_btn->setText(QObject::tr("Очистить"));
    del_btn->setText(QObject::tr("Удалить"));
    save_btn->setText(QObject::tr("Сохранить"));
    load_btn->setText(QObject::tr("Загрузить"));


    tmp_vertical_layout->addLayout(tmp_grid_layout);
    tmp_vertical_layout->addWidget(return_btn);

    setLayout(tmp_vertical_layout);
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