#include "control_group.h"
#include "../logs/logs_model.h"
#include <windows.h>

control_base::control_base(QWidget *parent, const ClientOptions* options, QString _exe_str, QString _stop_str)
	: QGroupBox(parent), op(options), exe_str(_exe_str), stop_str(_stop_str), main_widget(parent)
{
	setTitle("Управление");
	exe_btn = new QPushButton(exe_str);
	exe_btn->setToolTip("Выполнение директив/ИОК из очереди.");//\nЕсли очередь не задана выполняется текущая выбранная из списка директива.");

	add_btn = new QPushButton("Добавить");
	add_btn->setToolTip("Добавление выбранной директивы/ИОК в очередь.");

	del_btn = new QPushButton("Удалить");
	del_btn->setToolTip("Удаление выделенных в очереди директив/ИОК.");

	clear_btn = new QPushButton("Очистить");
	clear_btn->setToolTip("Удаление всех директив/ИОК из очереди.");

	//connect(exe_btn, SIGNAL(clicked()),   parent, SLOT(exe_btn_clicked()));
	connect(exe_btn, SIGNAL(clicked()),   this, SLOT(temporaryDisableExeBtn()));
	connect(add_btn, SIGNAL(clicked()),   parent, SLOT(add_btn_clicked()));
	connect(del_btn, SIGNAL(clicked()),   parent, SLOT(del_btn_clicked()));
	connect(clear_btn, SIGNAL(clicked()), parent, SLOT(clear_btn_clicked()));
}

void control_base::updateBaseHotKeys()
{
	try
	{
		//Trace T("control_base::updateBaseHotKeys");
		exe_btn->setShortcut(QKeySequence(op->get(ClientOptions::HK_EXE).toString()));
		clear_btn->setShortcut(QKeySequence(op->get(ClientOptions::HK_CLEAR).toString()));
		add_btn->setShortcut(QKeySequence(op->get(ClientOptions::HK_ADD).toString()));
		del_btn->setShortcut(QKeySequence(op->get(ClientOptions::HK_DEL).toString()));
	}
	CATCH_EXCEPTION("control_base::updateBaseHotKeys()");
}

void control_base::changeExeBtnStatus(bool status)
{
	try
	{
		//Trace T(QString("control_base::changeExeBtnStatus status %1").arg(status).toStdString());
		exe_btn->setText(status ? stop_str : exe_str);
		exe_btn->setToolTip(status ? "Остановка выполнения директив/ИОК из очереди." 
								   : "Выполнение директив/ИОК из очереди.");
		exe_btn->setShortcut(QKeySequence(op->get(ClientOptions::HK_EXE).toString()));
	}
	CATCH_EXCEPTION("control_base::changeExeBtnStatus()");
}

void control_base::temporaryDisableExeBtn()
{
	//Trace T("control_base::temporaryDisableExeBtn");
	exe_btn->setEnabled(false);
	int wait_time = 250;
	while(wait_time > 0)
	{
		QCoreApplication::processEvents();
		wait_time -= 50;
		Sleep(50);
	}
	exe_btn->setEnabled(true);
	QMetaObject::invokeMethod(main_widget, "exe_btn_clicked");
}

void control_base::blockExeButtons(bool block)
{
	//Trace T(QString("control_base::blockExeButtons block %1").arg(block).toStdString());
	exe_btn->setDisabled(block);
}

control_group::control_group(QWidget *parent, const ClientOptions* options): control_base(parent,options,"ВЫПОЛНИТЬ","ОСТАНОВИТЬ"), op(options)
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
	
	updateHotKeys();
 
	connect(save_btn,	SIGNAL(clicked()),		    parent,	  SLOT(save_btn_clicked()));
	connect(load_btn,	SIGNAL(clicked()),		    parent,	  SLOT(load_btn_clicked()));
	connect(return_btn, SIGNAL(clicked()),		    parent,	  SLOT(return_btn_clicked()));
}	

void control_group::updateHotKeys()
{
	try
	{
		//Trace T("control_group::updateHotKeys");
		updateBaseHotKeys();
		save_btn->setShortcut(QKeySequence(op->get(ClientOptions::HK_SAVE).toString()));
		load_btn->setShortcut(QKeySequence(op->get(ClientOptions::HK_LOAD).toString()));
	}
	CATCH_EXCEPTION("control_group::updateHotKeys()");
}

void control_group::changeButtonsStatus(bool status)
{
	try
	{
		//Trace T(QString("control_group::changeButtonsStatus status %1").arg(status).toStdString());
		save_btn->setEnabled(status);
		load_btn->setEnabled(status);
		add_btn->setEnabled(status);
		del_btn->setEnabled(status);
		clear_btn->setEnabled(status);
		changeExeBtnStatus(!status);
	}
	CATCH_EXCEPTION("control_group::changeButtonsStatus()");
}

void control_group::enableRetBtn(bool enabled)
{
	//Trace T(QString("control_group::enableRetBtn enabled %1").arg(enabled).toStdString());
	return_btn->setEnabled(enabled);
}


control_group_auto::control_group_auto(QWidget *parent, const ClientOptions* options): control_base(parent, options, "ЗАПУСК","СТОП"), op(options)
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
	setDebugEnabled(false);

	updateHotKeys();

	connect(debug_btn, SIGNAL(clicked()), parent, SLOT(debug_btn_clicked()));
	connect(check_btn, SIGNAL(clicked()), parent, SLOT(check_btn_clicked()));
}

void control_group_auto::setDebugEnabled(bool enable)
{
	//Trace T(QString("control_base::enableRetBtn enable %1").arg(enable).toStdString());
	debug_btn->setEnabled(enable);
}

void control_group_auto::updateHotKeys()
{
	try
	{
		//Trace T("control_group_auto::updateHotKeys");
		updateBaseHotKeys();
		debug_btn->setShortcut(QKeySequence(op->get(ClientOptions::HK_DEBUG).toString()));
		check_btn->setShortcut(QKeySequence(op->get(ClientOptions::HK_CHECK).toString()));
	}
	CATCH_EXCEPTION("control_group_auto::updateHotKeys()");
}

void control_group_auto::blockExeButtons(bool blocked)
{
	//Trace T(QString("control_group_auto::blockExeButtons blocked %1").arg(blocked).toStdString());
	get_exe_btn()->setDisabled(blocked);
}