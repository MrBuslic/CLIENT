#include "autopage.h"
#include "../AppServer.h"
#include "../logs/logwidget_ui.h"
#include "../MKPA_state.h"
#include "../tmp/modcompar.h"
#include "../common_functions/instruments.h"

AutoPage::AutoPage(QWidget *parent) : base_page(parent), ui(this)
{
	ui.setUpDialog();
	
	connect(parent,SIGNAL(pageChanged(QString)),this,SLOT(updateLogsMode(QString)));

	w_list.push_back(WIDGETS_POS());
	Loki::Field<0>(w_list.back()) = new control_group_auto(this); 
	Loki::Field<1>(w_list.back()) = 1;

	connect(static_cast<control_group_auto*>(Loki::Field<0>(w_list.back()))->get_exe_btn(), SIGNAL(clicked()),this,SLOT(exec_btn_clicked()));
	connect(static_cast<control_group_auto*>(Loki::Field<0>(w_list.back()))->get_add_btn(), SIGNAL(clicked()),this,SLOT(add_btn_clicked()));
	connect(static_cast<control_group_auto*>(Loki::Field<0>(w_list.back()))->get_debug_btn(), SIGNAL(clicked()),this,SLOT(debug_btn_clicked()));
	connect(static_cast<control_group_auto*>(Loki::Field<0>(w_list.back()))->get_clear_btn(), SIGNAL(clicked()),this,SLOT(clear_btn_clicked()));
	connect(static_cast<control_group_auto*>(Loki::Field<0>(w_list.back()))->get_check_btn(), SIGNAL(clicked()),this,SLOT(check_btn_clicked()));
	connect(this,SIGNAL(setButtonsStatus(bool)),static_cast<control_group_auto*>(Loki::Field<0>(w_list.back())),SLOT(setButtonsStatus(bool)));
	connect(ui.getChosenTableModel(),SIGNAL(modelReset()),this,SLOT(setDebugStatus()));
	connect(ui.getChosenSelectionModel(),SIGNAL(selectionChanged(QItemSelection,QItemSelection)),this,SLOT(setDebugStatus()));
	connect(this,SIGNAL(debugStatusChanged(bool)),static_cast<control_group_auto*>(Loki::Field<0>(w_list.back()))->get_debug_btn(),SLOT(setEnabled(bool)));
	
	w_list.push_back(WIDGETS_POS());
	Loki::Field<0>(w_list.back()) = new Log_Widget(this);
	Loki::Field<1>(w_list.back()) = 2;
	
	connect(static_cast<Log_Widget*>(Loki::Field<0>(w_list.back())),SIGNAL(addFilter(QString)),ui.getLogsListModel(),SLOT(AddFilter(QString)));
	connect(static_cast<Log_Widget*>(Loki::Field<0>(w_list.back())),SIGNAL(removeFilter(QString)),ui.getLogsListModel(),SLOT(RemoveFilter(QString)));
	connect(static_cast<Log_Widget*>(Loki::Field<0>(w_list.back())),SIGNAL(changeFilterStatus(bool)),ui.getLogsListModel(),SLOT(EnableFilter(bool)));
	connect(this, SIGNAL(updateRadioState()),static_cast<Log_Widget*>(Loki::Field<0>(w_list.back())),SIGNAL(updateRadioState()));

	exe_timer = new QTimer(this);
	connect(exe_timer,SIGNAL(timeout()),this,SLOT(executionProcess()));
	engine = new QScriptEngine;
	debugger = NULL;
}
void AutoPage::tree_item_doubleclicked(const QModelIndex &index)
{
	ui.tree_item_doubleclicked(index);
}
void AutoPage::tree_item_clicked(const QModelIndex &index)
{
	ui.tree_item_clicked(index);
}

void AutoPage::recent_list_item_doubleclicked(const QModelIndex &index)
{
	ui.recent_list_item_doubleclicked(index);
}
void AutoPage::recent_list_item_clicked(const QModelIndex &index)
{
	ui.recent_list_item_clicked(index);
}
void AutoPage::executionFile(int i)
{
	if(i<0)
		return;
	QString fileName = processQueue.at(i)->path;
	QStringList errors;
	instruments::checkFile(fileName,errors);
	if(errors.count()!=0)
	{
		isNormal =false;
		for(int j=0; j<errors.count();j++)
			LOGSMODEL::Instance().addProtocol(fileName+" "+errors.at(j));
	}
	else
		instruments::evaluateFile(engine,fileName);
}
void AutoPage::exec_btn_clicked()
{	
	emit setButtonsStatus(false);
	//connect(&LOGSMODEL::Instance(),SIGNAL(modelReset()),this,SLOT(test()));
	if(processQueue.count()>0)
	{
		createDebugger();
		for(int i=0;i<processQueue.count();i++)
		{
			isNormal =true;
			executionFile(i);
	//		makeAutoProtocolFile(processQueue.at(i)->name);
		}
	}
	//disconnect(&LOGSMODEL::Instance(),SIGNAL(modelReset()),this,SLOT(test()));
	emit setButtonsStatus(true);
}
void AutoPage::add_btn_clicked()
{
	processQueue.append(ui.addProcessToQueue());
}
void AutoPage::clear_btn_clicked()
{
	LOGSMODEL::Instance().addLog("fff");
	//exe_timer->stop();
	processQueue.clear();
	ui.clearChosenModel();
}
void AutoPage::debug_btn_clicked()
{
	emit setButtonsStatus(false);
	createDebugger();
	int i = ui.getIndexFocusCommandFromChosenModel();
	if(i<0)
		return;
	QString fileName = processQueue.at(i)->path;
	instruments::evaluateFile(engine,fileName);
	emit setButtonsStatus(true);
}
void AutoPage::createDebugger()
{
	if(debugger!=NULL)
	{
		debugger->detach();
		delete debugger;
	}

	debugger = new QScriptEngineDebugger(this);
	debugger->attachTo(engine);
	debugger->action(QScriptEngineDebugger::InterruptAction)->trigger();

	connect(debugger,SIGNAL(editor(QString)),this,SLOT(debuggerFile(QString)));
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
void AutoPage::debuggerFile(const QString& fileName)
{
	QStringList filesList;
	filesList.append(fileName);
	debugger->standardWindow()->close();
	debugger->detach();

	emit goToEditorPage(filesList);
}

void AutoPage::setDebugStatus()
{
	emit debugStatusChanged(ui.getChosenTableModel()->rowCount()!=0);
}
void AutoPage::test()
{
	QString line = LOGSMODEL::Instance().index(LOGSMODEL::Instance().rowCount(QModelIndex())-1,0).data().toString();
	if(!line.contains("НЕ НОРМА"))
		isNormal = false;
	dataListForProtocol.append(line);
}
void AutoPage::makeAutoProtocolFile(const QString& processName)
{
	QString status_str = isNormal ? "Успешно": "Ошибка";
	QString tmp_str = QDateTime::currentDateTime().toString("dd.MM.yyyy_HH.mm.ss_")+status_str+".log";
	QString fileName = QDir::currentPath()+"/Протоколы/"+processName+"_"+tmp_str;
	QFile file(fileName);
	file.open(QIODevice::WriteOnly);
	QTextStream out(&file);
	while(dataListForProtocol.count()>0)
		out<<dataListForProtocol.takeFirst()+"\n\r";
	file.close();
	ui.addProtocolToTree(processName,tmp_str);
}

void AutoPage::updateLogsMode(QString text)
{
	if(text=="Автомат")
		emit updateRadioState();
}