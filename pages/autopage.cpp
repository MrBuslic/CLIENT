#include "autopage.h"
#include "../AppServer.h"
#include "../MKPA_state.h"
#include "../common_functions/instruments.h"

AutoPage::AutoPage(QWidget *parent) : base_page(parent), ui(this)
{
	parentPtr = parent;
	ui.setUpDialog();
	
	connect(parent,SIGNAL(updateTree()),this,SLOT(updateTree()));

	w_list.push_back(WIDGETS_POS());
	Loki::Field<0>(w_list.back()) = new control_group_auto(this); 
	Loki::Field<1>(w_list.back()) = 1;

	connect(static_cast<control_group_auto*>(Loki::Field<0>(w_list.back()))->get_exe_btn(), SIGNAL(clicked()),this,SLOT(exec_btn_clicked()));
	connect(static_cast<control_group_auto*>(Loki::Field<0>(w_list.back()))->get_add_btn(), SIGNAL(clicked()),this,SLOT(add_btn_clicked()));
	connect(static_cast<control_group_auto*>(Loki::Field<0>(w_list.back()))->get_debug_btn(), SIGNAL(clicked()),this,SLOT(debug_btn_clicked()));
	connect(static_cast<control_group_auto*>(Loki::Field<0>(w_list.back()))->get_del_btn(), SIGNAL(clicked()),this,SLOT(del_btn_clicked()));
	connect(static_cast<control_group_auto*>(Loki::Field<0>(w_list.back()))->get_check_btn(), SIGNAL(clicked()),this,SLOT(check_btn_clicked()));
	connect(this,SIGNAL(setButtonsStatus(bool)),static_cast<control_group_auto*>(Loki::Field<0>(w_list.back())),SLOT(setButtonsStatus(bool)));
	connect(ui.getChosenTableModel(),SIGNAL(modelReset()),this,SLOT(setDebugStatus()));
	connect(ui.getChosenSelectionModel(),SIGNAL(selectionChanged(QItemSelection,QItemSelection)),this,SLOT(setDebugStatus()));
	connect(this,SIGNAL(debugStatusChanged(bool)),static_cast<control_group_auto*>(Loki::Field<0>(w_list.back()))->get_debug_btn(),SLOT(setEnabled(bool)));
	
	w_list.push_back(WIDGETS_POS());
	Loki::Field<0>(w_list.back()) = new Log_Widget(parent,ui.getLogsList());
	Loki::Field<1>(w_list.back()) = 2;

	exe_timer = new QTimer(this);
	connect(exe_timer,SIGNAL(timeout()),this,SLOT(executionFile()));

	update_timer = new QTimer(this);
	connect(update_timer, SIGNAL(timeout()), this, SLOT(updateCommandDelayTime()));

	engine = new QScriptEngine;
	debugger = NULL;
	connect(ITCObject::Instance().getUserExecThread(),SIGNAL(execFinishAM(bool)),this,SLOT(finishComExec(bool)));
	connect(&ITCObject::Instance(),SIGNAL(serverError(QString)),this,SLOT(serverError(QString)));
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

void AutoPage::executionFile()
{
		exe_timer->stop();
		connect(&LOGSMODEL::Instance(),SIGNAL(protocolsLineAdded(QString)),this,SLOT(addLineToProtocolList(QString)));

		isNormal =true;
		CProcess* proc = processQueue.takeFirst();
		QString filePath = proc->path;
		QString fileName = proc->name;
		tmp_time.start();
		ui.changeCommandstatus();
		ITCObject::Instance().setFilePath(filePath);
		ITCObject::Instance().setFileName(fileName);
		QStringList errors;
		instruments::checkFile(filePath,errors);
		if(errors.count()!=0)
		{
			LOGSMODEL::Instance().addProtocol("Невозможно выполнение файла "+filePath+"\nСинтаксические ошибки: ");

			isNormal =false;
			for(int j=0; j<errors.count();j++)
				LOGSMODEL::Instance().addProtocol(fileName+" "+errors.at(j));
			finishComExec(false);
		}
		else
			SetEvent(ITCObject::Instance().userThreadExec);
}

void AutoPage::finishComExec(bool stopped)
{
	if(ITCObject::Instance().getFileName()!="")
		makeAutoProtocolFile(ITCObject::Instance().getFilePath());
	if(processQueue.count()>0&&!stopped)
	{
		ui.disableCommandTimeDelay();
		int exe_time = tmp_time.elapsed(); 
		int wait_time;
		if(exe_time>processQueue.first()->time_delay)
			wait_time = 0;
		else
			wait_time = processQueue.first()->time_delay - exe_time;
		exe_timer->start(wait_time);
	}
	else
	{
		update_timer->stop();
		emit setButtonsStatus(true);
	}

}

void AutoPage::exec_btn_clicked()
{	
	if(!MKPASTATE::Instance().tested)
	{
		QMessageBox::critical(0,"Ошибка","МКПА не протестировано. Выполнение директив запрещено. Протестируйте МКПА.",QMessageBox::Ok);
		return;
	}
	if(ui.getChosenTableModel()->rowCount()>0)
	{
		if(ITCObject::Instance().getUserExecThread()->getMode()!=th_mode::AM)
			ITCObject::Instance().setUserThreadMode(th_mode::AM);

		emit setButtonsStatus(false);
		debugStatusChanged(false);
		ui.disableCommandTimeDelay();
		for(int i=0;i<processQueue.count();i++)
			processQueue.at(i)->time_delay = QTime(0,0,0,0).msecsTo(ui.getTimeDelay(i));
		ITCObject::Instance().setFileName("");
		
		update_timer->start(1000);
		exe_timer->start(processQueue.at(0)->time_delay);
		
		debugStatusChanged(true);
	}
	else
		QMessageBox::critical(0,"Ошибка исполнения!","Очередь не задана!");
}



void AutoPage::add_btn_clicked()
{
	foreach(Process* proc,ui.addProcessToQueue())
	{
		CProcess* cproc = new CProcess;
		cproc->name = proc->name;
		cproc->path = proc->path;
		processQueue.append(cproc);
	}

}
void AutoPage::del_btn_clicked()
{
	foreach(int n,ui.getIndexFocusCommandFromChosenModel())
	{
		processQueue.removeAt(n);
		ui.deleteProcessFromChosenModel(n);
		if(n==0)
		{
			exe_timer->stop();
			if(processQueue.count()>0)
				exe_timer->start(processQueue.at(0)->time_delay);
			else
				ui.clearChosenModel();
		}
	}
}
void AutoPage::debug_btn_clicked()
{
	emit setButtonsStatus(false);
	createDebugger();
	foreach(int i,ui.getIndexFocusCommandFromChosenModel())
	{
		QString fileName = processQueue.at(i)->path;
		engine->evaluate(instruments::readFile(fileName),fileName);
	}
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
	QMetaObject::invokeMethod(parentPtr,"toEPAndCheckFiles",Qt::QueuedConnection,Q_ARG(QStringList,filesList));
	QMetaObject::invokeMethod(parentPtr,"toPage",Qt::QueuedConnection,Q_ARG(QString,instruments::editPN()));
}
void AutoPage::debuggerFile(const QString& fileName)
{
	QStringList filesList;
	filesList.append(fileName);
	debugger->standardWindow()->close();
	debugger->detach();

	//emit goToEditorPage(instruments::editPN(),filesList);
}

void AutoPage::setDebugStatus()
{
	emit debugStatusChanged(ui.getChosenTableModel()->rowCount()!=0);
}
void AutoPage::addLineToProtocolList(QString line)
{
	if(line.contains("НЕ НОРМА")||line.contains("Нет доступа к серверу"))
		isNormal = false;
	dataListForProtocol.append(line);
}
void AutoPage::makeAutoProtocolFile(const QString& processPath)
{
	disconnect(&LOGSMODEL::Instance(),SIGNAL(protocolsLineAdded(QString)),this,SLOT(addLineToProtocolList(QString)));
	QDir appDir(QCoreApplication::applicationDirPath());
	QString processName = processPath;
	processName.remove(QCoreApplication::applicationDirPath()+"/processes/");
	processName.chop(3);
	ui.deleteProcessFromChosenModel(0);
	QString protPath = ui.getProtocolsDirPath();
	QString status_str = isNormal ? "Успешно": "Ошибка";
	QString tmp_str = QDateTime::currentDateTime().toString("yyyy.MM.dd_HH.mm.ss_")+status_str+".log";
	QString fileName = protPath+"/"+processName.replace("/","+")+"_"+tmp_str;

	if(!appDir.exists(protPath))
		appDir.mkdir(protPath);

	QFile file(fileName);
	file.open(QIODevice::WriteOnly);
	QTextStream out(&file);
	while(dataListForProtocol.count()>0)
		out<<dataListForProtocol.takeFirst()+"\n\r";
	file.close();
	ui.addProtocolToTree(processPath,tmp_str);
}

void AutoPage::updateTree()
{
	ui.load_logs_auto();
}
void AutoPage::serverError(const QString& error)
{
	update_timer->stop();
	emit setButtonsStatus(false);
	ui.serverErrorDialogInAutoMode(error);
	update_timer->start();
}

void AutoPage::updateCommandDelayTime()
{
	if(processQueue.count()>0)
		ui.updateTime();
	else
		update_timer->stop();
}