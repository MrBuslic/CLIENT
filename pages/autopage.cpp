#include "autopage.h"
#include "../AppServer.h"
#include "../logs/logwidget_ui.h"
#include "../MKPA_state.h"

AutoPage::AutoPage(QWidget *parent) : base_page(parent), ui(this)
{
	ui.setUpDialog();

	w_list.push_back(WIDGETS_POS());
	Loki::Field<0>(w_list.back()) = new control_group_auto(this); 
	Loki::Field<1>(w_list.back()) = 1;
	connect(static_cast<control_group_auto*>(Loki::Field<0>(w_list.back()))->get_exe_btn(), SIGNAL(clicked()),this,SLOT(exec_btn_clicked()));
	connect(static_cast<control_group_auto*>(Loki::Field<0>(w_list.back()))->get_add_btn(), SIGNAL(clicked()),this,SLOT(add_btn_clicked()));
	connect(static_cast<control_group_auto*>(Loki::Field<0>(w_list.back()))->get_debug_btn(), SIGNAL(clicked()),this,SLOT(debug_btn_clicked()));
	connect(static_cast<control_group_auto*>(Loki::Field<0>(w_list.back()))->get_clear_btn(), SIGNAL(clicked()),this,SLOT(clear_btn_clicked()));
	connect(static_cast<control_group_auto*>(Loki::Field<0>(w_list.back()))->get_check_btn(), SIGNAL(clicked()),this,SLOT(check_btn_clicked()));
	connect(this,SIGNAL(changeButtonsStatus()),static_cast<control_group_auto*>(Loki::Field<0>(w_list.back())),SLOT(changeButtonsStatus()));
	
	w_list.push_back(WIDGETS_POS());
	Loki::Field<0>(w_list.back()) = new Log_Widget(this);
	Loki::Field<1>(w_list.back()) = 2;
	
	exe_timer = new QTimer(this);
	connect(exe_timer,SIGNAL(timeout()),this,SLOT(executionProcess()));
	engine = new QScriptEngine;
	debugger = new QScriptEngineDebugger(this);
	connect(debugger,SIGNAL(editor()),this,SLOT(goToEditor()));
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

void AutoPage::executionFile(int i)
{
	QFile file(processQueue.at(i)->path);
	if (!file.open(QIODevice::ReadOnly))
		return;
	QTextStream in(&file);
	in.setCodec("UTF-8");
	QString program = in.readAll();
	QScriptSyntaxCheckResult qsscr = engine->checkSyntax(program);
	if(qsscr.state()!=2)
	{
		QString str = processQueue.at(i)->name+".js("+QString::number(qsscr.errorLineNumber())+"): "+ qsscr.errorMessage();
		//QMessageBox::critical(0,"Îøèáêà ",str,QMessageBox::Ok);
		LOGSMODEL::Instance().addProtocol(str);
	}
	engine->evaluate(program,processQueue.at(i)->path);
	
	file.close();
}
void AutoPage::exec_btn_clicked()
{	
	if(processQueue.count()>0)
	{
		emit changeButtonsStatus();
		debugger->attachTo(engine);
		debugger->action(QScriptEngineDebugger::InterruptAction)->trigger();
		for(int i=0;i<processQueue.count();i++)
			executionFile(i);
		debugger->detach();
		emit changeButtonsStatus();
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
	emit changeButtonsStatus();
	debugger->attachTo(engine);
	debugger->action(QScriptEngineDebugger::InterruptAction)->trigger();
	executionFile(ui.getIndexFocusCommandFromChosenModel());
	debugger->detach();

	emit changeButtonsStatus();
}
void AutoPage::check_btn_clicked()
{
	QStringList filesList;
	if(processQueue.count()==0)
		return;
	for(int i=0;i<processQueue.count();i++)
		filesList.append(processQueue.at(i)->path);
	emit goToEditorPage(filesList);

}
void AutoPage::goToEditor()
{

 int ss =1;
}