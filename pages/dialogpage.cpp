#include "dialogpage.h"
#include "../MKPA_state.h"
#include "../additional_thread/execThread.h"

DialogPage::DialogPage(QWidget *parent) : base_page(parent), ui(this)
{
	ui.setUpDialog();

	connect(parent,SIGNAL(pageChanged(QString)),this,SLOT(updateLogsMode(QString)));

	w_list.push_back(WIDGETS_POS());
	Loki::Field<0>(w_list.back()) = new control_group(this);
	Loki::Field<1>(w_list.back()) = 1;

	connect(static_cast<control_group*>(Loki::Field<0>(w_list.back()))->get_exe_btn(), SIGNAL(clicked()),this,SLOT(exec_btn_clicked()));
	connect(static_cast<control_group*>(Loki::Field<0>(w_list.back()))->get_add_btn(), SIGNAL(clicked()),this,SLOT(add_btn_clicked()));
	connect(static_cast<control_group*>(Loki::Field<0>(w_list.back()))->get_clear_btn(), SIGNAL(clicked()),this,SLOT(clear_btn_clicked()));
	connect(static_cast<control_group*>(Loki::Field<0>(w_list.back()))->get_del_btn(), SIGNAL(clicked()),this,SLOT(del_btn_clicked()));
	connect(static_cast<control_group*>(Loki::Field<0>(w_list.back()))->get_save_btn(), SIGNAL(clicked()),this,SLOT(save_btn_clicked()));
	connect(static_cast<control_group*>(Loki::Field<0>(w_list.back()))->get_load_btn(), SIGNAL(clicked()),this,SLOT(load_btn_clicked()));
	connect(static_cast<control_group*>(Loki::Field<0>(w_list.back()))->get_return_btn(), SIGNAL(clicked()),this,SLOT(return_btn_clicked()));

	connect(this,SIGNAL(changeButtonsStatus(bool)),static_cast<control_group*>(Loki::Field<0>(w_list.back())),SLOT(changeButtonsStatus(bool)));
	connect(this, SIGNAL(retBtnStatus(bool)),static_cast<control_group*>(Loki::Field<0>(w_list.back()))->get_return_btn(),SLOT(setEnabled(bool)));
	connect(parent, SIGNAL(retBtnStatus(bool)),static_cast<control_group*>(Loki::Field<0>(w_list.back()))->get_return_btn(),SLOT(setEnabled(bool)));
	w_list.push_back(WIDGETS_POS());
	Loki::Field<0>(w_list.back()) = new Log_Widget(this);
	Loki::Field<1>(w_list.back()) = 2;

	instruments::connectPageToLogWidget(static_cast<Log_Widget*>(Loki::Field<0>(w_list.back())),ui.getLogsListModel());
	connect(static_cast<Log_Widget*>(Loki::Field<0>(w_list.back())),SIGNAL(changeScroll(bool)),ui.getLogsList(),SLOT(setScroll(bool)));
	connect(this, SIGNAL(updateRadioState()),static_cast<Log_Widget*>(Loki::Field<0>(w_list.back())),SIGNAL(updateRadioState()));
	
	exe_timer = new QTimer(this);
	connect(exe_timer,SIGNAL(timeout()),this,SLOT(executionCommand()));

	update_timer = new QTimer(this);
	connect(update_timer, SIGNAL(timeout()), this, SLOT(updateCommandDelayTime()));
	connect(ITCObject::Instance().getUserExecThread(),SIGNAL(execFinishDM()),this,SLOT(finishComExec()));
}
void DialogPage::tree_item_clicked(const QModelIndex &index)
{
	ui.tree_item_clicked(index);
}
bool DialogPage::makeEmptyCommand()
{
	currentEditCommandFromQueue = -1;
	
	CProcess* prc = new CProcess;
	prc->com = ui.getCommand();
	if(prc->com!=NULL && ui.getChosenModelCount()==0)
	{
		commandQueue.clear();
		commandQueue.push_back(prc);
		return true;
	}
	delete prc;
	return false;
}
void DialogPage::modules_list_item_clicked(const QModelIndex &index)
{
	ui.modules_list_item_clicked(index);
	currentEditCommandFromQueue = -1;
}

void DialogPage::modules_list_item_doubleclicked(const QModelIndex &index)
{
	ui.modules_list_item_doubleclicked(index);
	currentEditCommandFromQueue = -1;
}

void DialogPage::executionCommand()
{
	exe_timer->stop();

	CProcess* prc = commandQueue.first();
	tmp_time.start();
	ui.changeCommandstatus();
	ITCObject::Instance().writeStructure(prc->com->name,prc->com->header,prc->values);
	SetEvent(ITCObject::Instance().userThreadExec);
	ui.deleteCommandFromChosenModel(0);
	commandQueue.pop_front();
}

void DialogPage::finishComExec()
{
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
	else
		emit changeButtonsStatus(true);
}

void DialogPage::exec_btn_clicked()
{	
	if(!ui.messageBox(MKPASTATE::Instance().tested))
		return;
	
	if(ITCObject::Instance().getUserExecThread()->getMode()!=th_mode::DM)
			ITCObject::Instance().setUserThreadMode(th_mode::DM);

	if(commandQueue.count()>0)
	{
		emit changeButtonsStatus(false);
		if(ui.getChosenModelCount()==0)
			commandQueue.at(0)->time_delay = 0;
		else
		{
			ui.disableCommandTimeDelay();
			for(int i=0;i<commandQueue.count();i++)
				commandQueue.at(i)->time_delay = QTime(0,0,0,0).msecsTo(ui.getTimeDelay(i)); 
			update_timer->start(1000);
		}
		exe_timer->start(commandQueue.at(0)->time_delay);
	}
	else
	{
		QVariantList tmp_list = ui.getCommandValues();
		if(!instruments::makeParamInputCriticalMsg(tmp_list)&&ui.getParamModelCount()>0)
			return;
		if(makeEmptyCommand())
		{
			emit changeButtonsStatus(false);
			commandQueue.at(0)->values = tmp_list;
			commandQueue.at(0)->time_delay = 0;

			exe_timer->start(commandQueue.at(0)->time_delay);
		}
		else
			QMessageBox::critical(0,"Ошибка исполнения директивы!","Директива не задана!",QMessageBox::Ok);
	}
}
void DialogPage::add_btn_clicked()
{
	CProcess* prc = new CProcess;
	prc->com = ui.getCommand();
	if(prc->com!=NULL)
	{
		QVariantList tmp_list = ui.getCommandValues();
		if(instruments::makeParamInputCriticalMsg(tmp_list)||ui.getParamModelCount()==0)
		{
			prc->values = tmp_list;
			ui.addCommandToQueue(ui.getCommand()->name);
			commandQueue.push_back(prc);
			return;
		}
	}
	delete prc;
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
		update_timer->stop();
}
void DialogPage::save_btn_clicked()
{
	if(commandQueue.count()==0)
		QMessageBox::critical(0,"Ошибка","Невозможно выполнить сохранение: отсутствуют директивы в очереди!",QMessageBox::Ok);
	else
	{
		QString fileName = QFileDialog::getSaveFileName(this, "Сохранение командного файла",QCoreApplication::applicationDirPath(),"Командные файлы (*.mcf);;Файлы ИОК(*.js)");
		if(fileName.right(2)=="js")
		{
			QFile file(fileName);
			file.open(QIODevice::WriteOnly);
			QTextStream out(&file);
			out.setCodec("cp1251");
			QString str;
			for(int i=0; i<commandQueue.count();i++)
			{
				str += commandQueue.at(i)->com->name+"(";
				foreach(QVariant val, commandQueue.at(i)->values)
				{
					if(val.canConvert<QVariantList>())
						str+=instruments::variantListToString(val.toList());
					else
						str+=val.toString();
					str+=",";
				}
				if(str.right(1) == ",")
					str.chop(1);
				str.push_back(");\n");
			}
			out<<str;
			file.close();
		}
		else
		{
			QSettings* saves = new QSettings(fileName,QSettings::IniFormat,this);
			saves->clear();
			for(int i=0; i<commandQueue.count();i++)
			{
				QVariant val = commandQueue.at(i)->values;
				saves->setValue(QString::number(i)+commandQueue.at(i)->com->name, val);
			}

			saves->sync();
		}
	}
}
void DialogPage::load_btn_clicked()
{
	commandQueue.clear();
	ui.clearChosenModel();			
	QSettings* loads = new QSettings(QFileDialog::getOpenFileName(this, "Выберите командный файл",QCoreApplication::applicationDirPath(),"Файлы (*.mcf)"),QSettings::IniFormat,this);
	foreach(QString key,loads->allKeys())
	{
		CProcess* prc = new CProcess;
		prc->values = loads->value(key).toList();
		key = key.remove(0,1);
		prc->com = 	ui.find_command(key,ui.getModules());
		ui.addCommandToQueue(key);
		commandQueue.push_back(prc);
	}
}

void DialogPage::search_btn_clicked()
{
	ui.makeSearchWindow();	
}
void DialogPage::return_btn_clicked()
{
	ITCObject::Instance().setUserThreadMode(th_mode::AM);
	ITCObject::Instance().changeExeMode(instruments::autoPN());
	emit retBtnStatus(false);
	SetEvent(ITCObject::Instance().userThreadExec);
}
void DialogPage::table_item_doubleclicked(const QModelIndex& index)
{
	currentEditCommandFromQueue = index.row();
	ui.chosen_table_item_doubleclicked(commandQueue.at(index.row()));
}
void DialogPage::commandDataChange()
{
	if(commandQueue.count()>0)
	{
		if(ui.getChosenModelCount()==0)
				commandQueue.at(0)->values = ui.getCommandValues();
		else
			if(currentEditCommandFromQueue>=0)
				commandQueue.at(currentEditCommandFromQueue)->values = ui.getCommandValues();
	}
}

void DialogPage::search_list_item_clicked(const QModelIndex& index)
{
	ui.searchListItemClicked(index.data().toString());
}
void DialogPage::updateLogsMode(QString text)
{
	if(text==instruments::dialPN())
		emit updateRadioState();
}