#include "control_group.h"
control_base::control_base(QWidget *parent,QString _exe_str,QString _stop_str): QGroupBox(parent),exe_str(_exe_str),stop_str(_stop_str)
{
	exe_btn = new QPushButton(exe_str);
	exe_btn->setToolTip("Выполнение директив/ИОК из очереди.");//\nЕсли очередь не задана выполняется текущая выбранная из списка директива.");

	add_btn = new QPushButton("Добавить");
	add_btn->setToolTip("Добавление выбранной директивы/ИОК в очередь.");

	del_btn = new QPushButton("Удалить");
	del_btn->setToolTip("Удаление выделенных в очереди директив/ИОК.");

	clear_btn = new QPushButton("Очистить");
	clear_btn->setToolTip("Удаление всех директив/ИОК из очереди.");

	connect(exe_btn, SIGNAL(clicked()),parent,SLOT(exe_btn_clicked()));
	connect(add_btn, SIGNAL(clicked()),parent,SLOT(add_btn_clicked()));
	connect(del_btn, SIGNAL(clicked()),parent,SLOT(del_btn_clicked()));
	connect(clear_btn, SIGNAL(clicked()),parent,SLOT(clear_btn_clicked()));
	connect(parent,SIGNAL(changeExeBtnStatus()),this,SLOT(changeExeBtnStatus()));
}

void control_base::changeExeBtnStatus()
{
	if(exe_btn->text()==exe_str)
	{
		exe_btn->setText(stop_str);
		exe_btn->setToolTip("Остановка выполнения директив/ИОК из очереди.");
		clear_btn->setEnabled(false);
	}
	else
	{
		exe_btn->setText(exe_str);
		exe_btn->setToolTip("Выполнение директив/ИОК из очереди.");
		clear_btn->setEnabled(true);
	}
}
control_group::control_group(QWidget *parent): control_base(parent,"ВЫПОЛНИТЬ","ОСТАНОВИТЬ")
{
	setObjectName(QString::fromUtf8("control_group"));
	setFixedHeight(170);
	
	return_btn = new QPushButton("Вернуться к процессу");
	return_btn->setToolTip("Переключение в автоматический режим по требованию.");
	return_btn->setEnabled(false);

	save_btn = new QPushButton("Сохранить");
	save_btn->setToolTip("Сохранение очереди в файл.");
	load_btn = new QPushButton("Загрузить");
	load_btn->setToolTip("Загрузка файла с директивами в очередь.");

    QGridLayout *tmp_grid_layout = new QGridLayout(this);
    
    tmp_grid_layout->addWidget(get_add_btn(), 0, 0);
	tmp_grid_layout->addWidget(get_del_btn(), 0, 1);
    tmp_grid_layout->addWidget(save_btn, 1, 0);
    tmp_grid_layout->addWidget(load_btn, 1, 1);
	tmp_grid_layout->addWidget(get_exe_btn(),2,0);
	tmp_grid_layout->addWidget(get_clear_btn(),2,1);
	tmp_grid_layout->addWidget(return_btn,3,0,1,2);
    setTitle("Управление");

	connect(save_btn,SIGNAL(clicked()),parent,SLOT(save_btn_clicked()));
	connect(load_btn,SIGNAL(clicked()),parent,SLOT(load_btn_clicked()));
	connect(return_btn,SIGNAL(clicked()),parent,SLOT(return_btn_clicked()));
	connect(parent,SIGNAL(changeButtonsStatus(bool)),this,SLOT(changeButtonsStatus(bool)));
	connect(parent,SIGNAL(retBtnStatus(bool)),return_btn,SLOT(setEnabled(bool)));
	connect(parent->parent(),SIGNAL(retBtnStatus(bool)),return_btn,SLOT(setEnabled(bool)));
}	

void control_group::changeButtonsStatus(bool status)
{
	save_btn->setEnabled(status);
	load_btn->setEnabled(status);
}

control_group_auto::control_group_auto(QWidget *parent): control_base(parent,"ЗАПУСК","СТОП")
{
	setObjectName(QString::fromUtf8("control_group"));
	setFixedHeight(180);

	get_add_btn()->setFixedHeight(40);
	get_del_btn()->setFixedHeight(40);
	get_exe_btn()->setFixedHeight(40);
	get_clear_btn()->setFixedHeight(40);
	check_btn = new QPushButton("Проверить \n на ошибки");
	check_btn->setToolTip("Проверка на синтаксические ошибки выделенных (в очереди) ИОК.");
	check_btn->setFixedHeight(40);

	debug_btn = new QPushButton("Отладить");
	debug_btn->setToolTip("Отладка выделенных (в очереди) ИОК.");
	debug_btn->setFixedHeight(40);

    QGridLayout *tmp_grid_layout = new QGridLayout(this);
	tmp_grid_layout->addWidget(get_add_btn(), 0, 0);
    tmp_grid_layout->addWidget(check_btn, 1, 0);
    tmp_grid_layout->addWidget(get_del_btn(), 0, 1);
    tmp_grid_layout->addWidget(debug_btn, 1, 1);
	tmp_grid_layout->addWidget(get_exe_btn(),2,0);
	tmp_grid_layout->addWidget(get_clear_btn(),2,1);
	debug_btn->setEnabled(false);

    setTitle("Управление");

	connect(parent,SIGNAL(changeButtonsStatus(bool)),this,SLOT(changeButtonsStatus(bool)));
	connect(parent,SIGNAL(debugStatusChanged(bool)),debug_btn,SLOT(setEnabled(bool)));
	connect(debug_btn, SIGNAL(clicked()),parent,SLOT(debug_btn_clicked()));
	connect(check_btn, SIGNAL(clicked()),parent,SLOT(check_btn_clicked()));

}

void control_group_auto::changeButtonsStatus(bool status)
{
	check_btn->setEnabled(status);
}
