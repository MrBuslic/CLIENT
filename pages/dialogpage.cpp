#include "dialogpage.h"
#include "../AppServer.h"
#include "../logs/logwidget_ui.h"
#include "../MKPA_state.h"

DialogPage::DialogPage(QWidget *parent) : base_page(parent), ui(this)
{
	ui.setUpDialog();
	connect(ui.getTreePointer(), SIGNAL(clicked(QModelIndex)),this,SLOT(tree_item_clicked(QModelIndex)));
	connect(ui.getListPointer(), SIGNAL(clicked(QModelIndex)),this,SLOT(modules_list_item_clicked(QModelIndex)));
    connect(ui.getListPointer(), SIGNAL(doubleClicked(QModelIndex)),this,SLOT(modules_list_item_doubleclicked(QModelIndex)));

	w_list.push_back(WIDGETS_POS());
	Loki::Field<0>(w_list.back()) = new control_group(this);
	Loki::Field<1>(w_list.back()) = 1;

	connect(static_cast<control_group*>(Loki::Field<0>(w_list.back()))->get_exe_btn(), SIGNAL(clicked()),this,SLOT(exec_btn_clicked()));
	connect(static_cast<control_group*>(Loki::Field<0>(w_list.back()))->get_add_btn(), SIGNAL(clicked()),this,SLOT(add_btn_clicked()));
	connect(static_cast<control_group*>(Loki::Field<0>(w_list.back()))->get_clear_btn(), SIGNAL(clicked()),this,SLOT(clear_btn_clicked()));
	connect(static_cast<control_group*>(Loki::Field<0>(w_list.back()))->get_del_btn(), SIGNAL(clicked()),this,SLOT(del_btn_clicked()));
	connect(static_cast<control_group*>(Loki::Field<0>(w_list.back()))->get_save_btn(), SIGNAL(clicked()),this,SLOT(save_btn_clicked()));
	connect(this,SIGNAL(changeButtonsStatus()),static_cast<control_group*>(Loki::Field<0>(w_list.back())),SLOT(changeButtonsStatus()));
	
	w_list.push_back(WIDGETS_POS());
	Loki::Field<0>(w_list.back()) = new Log_Widget(this);
	Loki::Field<1>(w_list.back()) = 2;
	
	exe_timer = new QTimer(this);
	connect(exe_timer,SIGNAL(timeout()),this,SLOT(executionCommand()));

	update_timer = new QTimer(this);
	connect(update_timer, SIGNAL(timeout()), this, SLOT(updateCommandDelayTime()));

}
void DialogPage::tree_item_clicked(const QModelIndex &index)
{
	ui.tree_item_clicked(index);
}

void DialogPage::modules_list_item_clicked(const QModelIndex &index)
{
	ui.modules_list_item_clicked(index);
}

void DialogPage::modules_list_item_doubleclicked(const QModelIndex &index)
{
	ui.modules_list_item_doubleclicked(index);
}
volatile bool foo()
{
	return true;
}

void DialogPage::executionCommand()
{
	exe_timer->stop();
	if(commandQueue.count()>0)
	{
		Command* exec_com = commandQueue.first();
		QVariantList values;
		int n=exec_com->params.count();
		for(int i=0;i<n;i++)
			values.push_back(exec_com->params[i]->value == "" ? "null" : exec_com->params[i]->value);

		QTime tmp_time;
		tmp_time.start();
		ui.changeCommandstatus();
		QString log_str = exec_com->name+"(";
		for(int i=0;i<values.count();i++)
			log_str+=values.at(i).toString()+",";
		if(values.count()>0)
			log_str.chop(1);
		log_str+=")";
		LOGSMODEL::Instance().addProtocol(log_str);
		
		//START_TIME(1)
			QVariant res = TheServer::Instance().dynamicCall(exec_com->header.toAscii(), values);
		/*END_TIME(1)
			QMessageBox::critical(0,"ddd",QString("%1").arg(t_d1),QMessageBox::Ok);
		START_TIME(2)
			bool f =foo();
		END_TIME(2)
			QMessageBox::critical(0,"ddd",QString("%1").arg(t_d2),QMessageBox::Ok);*/
		QString msg("%1 %2");
		LOGSMODEL::Instance().addProtocol(msg.arg(log_str).arg((res.isNull() ? "Нет доступа к серверу" : (res.toBool()==true ? "НОРМА" : "НЕ НОРМА"))));

		commandQueue.pop_front();
		ui.deleteCommandFromChosenModel(0);
		if(commandQueue.count()>0)
		{
			ui.disableCommandTimeDelay();
			int exe_time = tmp_time.elapsed(); 
			int wait_time;
			if(exe_time>commandQueue.first()->time_delay)
				wait_time = 0;
			else
				wait_time = commandQueue.first()->time_delay - exe_time;
			exe_timer->start(wait_time);
		}
	}
}
void DialogPage::exec_btn_clicked()
{	
	if(!ui.messageBox(MKPASTATE::Instance().tested))
		return;
	if(commandQueue.count()==0)
	{
		Command* tmp_com = ui.getCommandWithParamsValues();
		if(tmp_com==NULL)
		{
			QMessageBox::critical(0,"Ошибка исполнения директивы!","Директива не задана!",QMessageBox::Ok);
			return;
		}
		commandQueue.push_front(tmp_com);
		commandQueue.at(0)->time_delay = 0;
	}
	else
	{
		emit changeButtonsStatus();
		ui.disableCommandTimeDelay();
		for(int i=0;i<commandQueue.count();i++)
			commandQueue.at(i)->time_delay = QTime(0,0,0,0).msecsTo(ui.getTimeDelay(i)); 
		update_timer->start(1000);
	}
	exe_timer->start(commandQueue.at(0)->time_delay);
}
void DialogPage::add_btn_clicked()
{
	Command* tmp_com = ui.getCommandWithParamsValues();
	if(tmp_com!=NULL)
	{
		ui.addCommandToQueue();
		commandQueue.push_back(tmp_com);
	}
}
void DialogPage::clear_btn_clicked()
{
	exe_timer->stop();
	commandQueue.clear();
	ui.clearChosenModel();
}
void DialogPage::del_btn_clicked()
{
	int n = ui.getIndexFocusCommandFromChosenModel();
	commandQueue.removeAt(n);
	ui.deleteCommandFromChosenModel(n);
	if(n==0)
	{
		exe_timer->stop();
		if(commandQueue.count()>0)
			exe_timer->start(commandQueue.at(0)->time_delay);
	}

}
void DialogPage::updateCommandDelayTime()
{
	if(commandQueue.count()>0)
		ui.updateTime();
	else
	{
		update_timer->stop();
		emit changeButtonsStatus();
	}
}
void DialogPage::save_btn_clicked()
{
}