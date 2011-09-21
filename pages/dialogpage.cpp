#include "dialogpage.h"
#include "../MKPA_state.h"
#include "../additional_thread/execThread.h"
#include "../delegates/table_for_delegate.h"
DialogPage::DialogPage(QWidget *parent) : base_page(parent), ui(this),ec_ind(0),executed(false)
{
	ui.setUpDialog();

	w_list.push_back(WIDGETS_POS());
	Loki::Field<0>(w_list.back()) = new control_group(this);
	Loki::Field<1>(w_list.back()) = 1;

	connect(static_cast<control_group*>(Loki::Field<0>(w_list.back()))->get_exe_btn(), SIGNAL(clicked()),this,SLOT(exec_btn_clicked()));
	connect(static_cast<control_group*>(Loki::Field<0>(w_list.back()))->get_add_btn(), SIGNAL(clicked()),this,SLOT(add_btn_clicked()));
	connect(static_cast<control_group*>(Loki::Field<0>(w_list.back()))->get_del_btn(), SIGNAL(clicked()),this,SLOT(del_btn_clicked()));
	connect(static_cast<control_group*>(Loki::Field<0>(w_list.back()))->get_save_btn(), SIGNAL(clicked()),this,SLOT(save_btn_clicked()));
	connect(static_cast<control_group*>(Loki::Field<0>(w_list.back()))->get_load_btn(), SIGNAL(clicked()),this,SLOT(load_btn_clicked()));
	connect(static_cast<control_group*>(Loki::Field<0>(w_list.back()))->get_return_btn(), SIGNAL(clicked()),this,SLOT(return_btn_clicked()));
	connect(this, SIGNAL(changeExeBtnStatus()),static_cast<control_group*>(Loki::Field<0>(w_list.back())),SLOT(changeExeBtnStatus()));

	connect(this,SIGNAL(changeButtonsStatus(bool)),static_cast<control_group*>(Loki::Field<0>(w_list.back())),SLOT(changeButtonsStatus(bool)));
	connect(this, SIGNAL(retBtnStatus(bool)),static_cast<control_group*>(Loki::Field<0>(w_list.back()))->get_return_btn(),SLOT(setEnabled(bool)));
	connect(parent, SIGNAL(retBtnStatus(bool)),static_cast<control_group*>(Loki::Field<0>(w_list.back()))->get_return_btn(),SLOT(setEnabled(bool)));
	w_list.push_back(WIDGETS_POS());
	Loki::Field<0>(w_list.back()) = new Log_Widget(parent,ui.getLogsList());
	Loki::Field<1>(w_list.back()) = 2;
	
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
	
	CCommand* prc = new CCommand;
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

	CCommand* prc = commandQueue.at(ec_ind);
	ui.changeCommandstatus(ec_ind,true,prc->time_delay);
	ITCObject::Instance().writeStructure(prc->com->name,prc->com->header,prc->values);
	SetEvent(ITCObject::Instance().userThreadExec);
}

void DialogPage::finishComExec()
{
	ui.changeCommandstatus(ec_ind,false,commandQueue.at(ec_ind)->time_delay);
	int m = commandQueue.count();
	ec_ind++;
	if(ec_ind<m&&m>0)
	{	
		ui.disableCommandTimeDelay(ec_ind);
		exe_timer->start(commandQueue.at(ec_ind)->time_delay);
	}		
	else
	{
		update_timer->stop();
		ec_ind =0;
		ui.enableChosenModel();
		executed = false;
		emit changeExeBtnStatus();
		//сюда функцию разрешения редактирования очереди
		emit changeButtonsStatus(true);
	}
}

void DialogPage::exec_btn_clicked()
{	
	
	if(!ui.messageBox(MKPASTATE::Instance().tested))
		return;
	
	executed = !executed;
	if(!executed)
	{
		exe_timer->stop();
		update_timer->stop();
		ui.setCommandEnable(ec_ind);
		emit changeExeBtnStatus();
		return;
	}
	if(ec_ind!=0)
	{
		if(ui.informationAboutExecMsg())
		{
			update_timer->stop();
			for(int i=1;i<=ec_ind;i++)
			{
				ui.resetCommandStatus(i,commandQueue.at(i)->time_delay);
				ui.setCommandEnable(i);
			}
			ui.resetCommandStatus(0,commandQueue.at(0)->time_delay);
			ec_ind =0;
		}
		else
			commandTimeChanged(ec_ind);
	}
	else
		for(int i=0;i<commandQueue.count();i++)
			ui.resetCommandStatus(i,commandQueue.at(i)->time_delay);
	if(ITCObject::Instance().getUserExecThread()->getMode()!=th_mode::DM)
		ITCObject::Instance().setUserThreadMode(th_mode::DM);
	
	if(commandQueue.count()>0)
	{
		emit changeButtonsStatus(false);
		ui.disableCommandTimeDelay(ec_ind);
		update_timer->start(1000);
	}
	else
	{
		QVariantList tmp_list = ui.getCommandValues();
		if(!instruments::makeParamInputCriticalMsg(tmp_list))
			return;
		if(makeEmptyCommand())
		{
			ec_ind =0;
			emit changeButtonsStatus(false);
			commandQueue.at(ec_ind)->values = tmp_list;
			commandQueue.at(ec_ind)->time_delay = 0;
		}
		else
		{
			executed = false;
			return (void)QMessageBox::critical(0,"Ошибка исполнения директивы!","Директива не задана!",QMessageBox::Ok);
		}
	}
	emit changeExeBtnStatus();
	exe_timer->start(commandQueue.at(ec_ind)->time_delay);
}
void DialogPage::add_btn_clicked()
{
	CCommand* prc = new CCommand;
	prc->com = ui.getCommand();
	if(prc->com!=NULL)
	{
		QVariantList tmp_list = ui.getCommandValues();
		if(instruments::makeParamInputCriticalMsg(tmp_list)||ui.getParamModelCount()==0)
		{
			prc->values = tmp_list;
			ui.addCommandToQueue(ui.getCommand()->name);
			prc->time_delay = QTime(0,0,0,0).msecsTo(ui.getTimeDelay(commandQueue.count()));
			commandQueue.push_back(prc);
			return;
		}
	}
	delete prc;
}
void DialogPage::del_btn_clicked()
{
	foreach(int n,ui.getIndexFocusCommandFromChosenModel())
	{
		commandQueue.removeAt(n);
		ui.deleteCommandFromChosenModel(n);
		if(n==ec_ind)
		{
			ec_ind++;
			exe_timer->stop();
			int m = commandQueue.count();
			if(ec_ind<m&&m>0)
				exe_timer->start(commandQueue.at(ec_ind)->time_delay);
			else
			{
				ec_ind =0;
				ui.clearChosenModel();
			}
		}
	}
}
void DialogPage::updateCommandDelayTime()
{
	int m = commandQueue.count();
	if(m>0&&ec_ind<m)
		ui.updateTime(ec_ind);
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
		CCommand* prc = new CCommand;
		prc->values = loads->value(key).toList();
		key = key.remove(0,1);
		prc->com = ui.find_command(key,ui.getModules());
		ui.addCommandToQueue(key);
		commandQueue.push_back(prc);
	}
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

void DialogPage::finishSearh(QString str)
{
	ui.searchListItemClicked(str);
}
void DialogPage::showTable(com_param* param,QVariant value)
{
	ui.showTable(param,value);
}
void DialogPage::commandTimeChanged(int row)
{	
	commandQueue[row]->time_delay = QTime(0,0,0,0).msecsTo(ui.getTimeDelay(row));
}