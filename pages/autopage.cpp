#include "autopage.h"
#include "../AppServer.h"
#include "../logs/logwidget_ui.h"
#include "../MKPA_state.h"

AutoPage::AutoPage(QWidget *parent) : base_page(parent), ui(this)
{
	ui.setUpDialog();
	connect(ui.getTreePointer(), SIGNAL(doubleClicked(QModelIndex)),this,SLOT(tree_item_doubleclicked(QModelIndex)));
	connect(ui.getTreePointer(), SIGNAL(clicked(QModelIndex)),this,SLOT(tree_item_clicked(QModelIndex)));
    connect(ui.getListPointer(), SIGNAL(doubleClicked(QModelIndex)),this,SLOT(modules_list_item_doubleclicked(QModelIndex)));

	w_list.push_back(WIDGETS_POS());
	Loki::Field<0>(w_list.back()) = new control_group_auto(this); 
	Loki::Field<1>(w_list.back()) = 1;
	connect(static_cast<control_group_auto*>(Loki::Field<0>(w_list.back()))->get_exe_btn(), SIGNAL(clicked()),this,SLOT(exec_btn_clicked()));
	connect(static_cast<control_group_auto*>(Loki::Field<0>(w_list.back()))->get_add_btn(), SIGNAL(clicked()),this,SLOT(add_btn_clicked()));
	connect(static_cast<control_group_auto*>(Loki::Field<0>(w_list.back()))->get_debug_btn(), SIGNAL(clicked()),this,SLOT(debug_btn_clicked()));
	connect(static_cast<control_group_auto*>(Loki::Field<0>(w_list.back()))->get_clear_btn(), SIGNAL(clicked()),this,SLOT(clear_btn_clicked()));
	connect(this,SIGNAL(changeButtonsStatus()),static_cast<control_group_auto*>(Loki::Field<0>(w_list.back())),SLOT(changeButtonsStatus()));
	
	w_list.push_back(WIDGETS_POS());
	Loki::Field<0>(w_list.back()) = new Log_Widget(this);
	Loki::Field<1>(w_list.back()) = 2;
	
	exe_timer = new QTimer(this);
	connect(exe_timer,SIGNAL(timeout()),this,SLOT(executionProcess()));
	engine = new QScriptEngine;

}
void AutoPage::tree_item_doubleclicked(const QModelIndex &index)
{
	ui.tree_item_doubleclicked(index);
}
void AutoPage::tree_item_clicked(const QModelIndex &index)
{
	ui.tree_item_clicked(index);
}

void AutoPage::modules_list_item_doubleclicked(const QModelIndex &index)
{
	ui.modules_list_item_doubleclicked(index);
}

void AutoPage::executionProcess()
{
	/*exe_timer->stop();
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
			QMessageBox::critical(0,"ddd",QString("%1").arg(t_d2),QMessageBox::Ok);
		QString msg("%1 %2");
		LOGSMODEL::Instance().addProtocol(msg.arg(log_str).arg((res.isNull() ? "Íåò äîñòóïà ê ñåðâåðó" : (res.toBool()==true ? "ÍÎÐÌÀ" : "ÍÅ ÍÎÐÌÀ"))));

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
	}*/
}
void AutoPage::exec_btn_clicked()
{	
	if(processQueue.count()>0)
	{
		emit changeButtonsStatus();
		for(int i=0;i<processQueue.count();i++)
		{
			QFile file(processQueue.at(i)->path);
			if (!file.open(QIODevice::ReadOnly))
				continue;
			QTextStream in(&file);
			in.setCodec("UTF-8");
			QString program = in.readAll();
			QScriptSyntaxCheckResult qsscr = engine->checkSyntax(program);
			if(qsscr.state()==2)
				engine->evaluate(program,processQueue.at(i)->path);
			else
			{
				QString str = processQueue.at(i)->name+".js("+QString::number(qsscr.errorLineNumber())+"): "+ qsscr.errorMessage();
				QMessageBox::critical(0,"Îøèáêà ",str,QMessageBox::Ok);
				LOGSMODEL::Instance().addProtocol(str);
			}
			file.close();
		}

	}
}
void AutoPage::add_btn_clicked()
{
	processQueue.append(ui.addProcessToQueue());
}
void AutoPage::clear_btn_clicked()
{
	//exe_timer->stop();
	processQueue.clear();
	ui.clearChosenModel();
}
void AutoPage::debug_btn_clicked()
{
	
}
