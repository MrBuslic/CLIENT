#include "control_group.h"

control_group::control_group(QWidget *parent): QGroupBox(parent)
{
    QVBoxLayout *vertical_layout = new QVBoxLayout(this);

	setObjectName(QString::fromUtf8("control_group"));
	setFixedHeight(170);
	exec_btn = new QPushButton("ВЫПОЛНИТЬ");
	exec_btn->setToolTip("Выполнение директив из очереди.\nЕсли очередь не задана выполняется текущая выбранная из списка директива.");
	return_btn = new QPushButton("Вернуться к процессу");
	return_btn->setToolTip("Переключение в автоматический режим по требованию.");
	return_btn->setEnabled(false);
	add_btn = new QPushButton("Добавить");
	add_btn->setToolTip("Добавление выбранной директивы в очередь.");
	save_btn = new QPushButton("Сохранить");
	save_btn->setToolTip("Сохранение очереди в файл.");
	del_btn = new QPushButton("Удалить");
	del_btn->setToolTip("Удаление выделенных в очереди директив.");
	load_btn = new QPushButton("Загрузить");
	load_btn->setToolTip("Загрузка файла с директивами в очередь.");
    QGridLayout *tmp_grid_layout = new QGridLayout;
    
    tmp_grid_layout->addWidget(add_btn, 0, 0);
	tmp_grid_layout->addWidget(del_btn, 0, 1);
    tmp_grid_layout->addWidget(save_btn, 1, 0);
    tmp_grid_layout->addWidget(load_btn, 1, 1);

    setTitle("Управление");
    vertical_layout->addLayout(tmp_grid_layout);
	vertical_layout->addWidget(exec_btn);
    vertical_layout->addWidget(return_btn);
	//connect(exec_btn,SIGNAL(clicked()),this,SLOT());

}

control_group::~control_group()
{
}
void control_group::changeExeBtnStatus()
{
	(exec_btn->text()=="ВЫПОЛНИТЬ") ? exec_btn->setText("ОСТАНОВИТЬ") : exec_btn->setText("ВЫПОЛНИТЬ");
}
void control_group::changeButtonsStatus(bool status)
{
	save_btn->setEnabled(status);
	load_btn->setEnabled(status);
}

control_group_auto::control_group_auto(QWidget *parent): QGroupBox(parent)
{
	setObjectName(QString::fromUtf8("control_group"));
	setFixedHeight(180);

	add_btn = new QPushButton("Добавить");
	add_btn->setToolTip("Добавление выделенных (в списке) ИОК в очередь.");
	add_btn->setFixedHeight(40);
	check_btn = new QPushButton("Проверить \n на ошибки");
	check_btn->setToolTip("Проверка на синтаксические ошибки выделенных (в очереди) ИОК.");
	check_btn->setFixedHeight(40);
	del_btn = new QPushButton("Удалить");
	del_btn->setToolTip("Удаление выделенных в очереди ИОК.");
	del_btn->setFixedHeight(40);
	debug_btn = new QPushButton("Отладить");
	debug_btn->setToolTip("Отладка выделенных (в очереди) ИОК.");
	debug_btn->setFixedHeight(40);
	exec_btn = new QPushButton("ЗАПУСК");
	exec_btn->setToolTip("Выполнение ИОК из очереди.");
	exec_btn->setFixedHeight(40);

    QGridLayout *tmp_grid_layout = new QGridLayout(this);
	tmp_grid_layout->addWidget(add_btn, 0, 0);
    tmp_grid_layout->addWidget(check_btn, 1, 0);
    tmp_grid_layout->addWidget(del_btn, 0, 1);
    tmp_grid_layout->addWidget(debug_btn, 1, 1);
	tmp_grid_layout->addWidget(exec_btn,2,0,1,2);
	debug_btn->setEnabled(false);

    setTitle("Управление");
}

control_group_auto::~control_group_auto()
{
}

void control_group_auto::setButtonsStatus(bool status)
{
	check_btn->setEnabled(status);
}
void control_group_auto::changeExeBtnStatus()
{
	(exec_btn->text()=="ЗАПУСК") ? exec_btn->setText("СТОП") : exec_btn->setText("ЗАПУСК");
}