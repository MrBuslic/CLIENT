#include "dialogpage.h"
#include "../MKPA_state.h"
#include "../additional_thread/itc_object.h"
#include "../delegates/table_for_delegate.h"

DialogPage::DialogPage(const ClientOptions* options, QWidget *parent) : mainWidget(parent), base_page(parent), 
	ui(this), op(options), ec_ind(0), executed(false), confirm_msg(true), increment(0), from_am(false),
	currentEditCommandFromQueue(-1), alone_command(false)
{
	connect(parent, SIGNAL(fromAMMode()),  this, SLOT(setAmMModeFlag()));
	installEventFilter(this);

	ui.setUpDialog(options);

	cg = new control_group(this, options);
	connect(parent, SIGNAL(hotkeysChanged()), cg, SLOT(updateHotKeys()));

	w_list.push_back(WIDGETS_POS());
	Loki::Field<0>(w_list.back()) = cg;
	Loki::Field<1>(w_list.back()) = 2;

	w_list.push_back(WIDGETS_POS());

	Log_Widget* l_widget =  new Log_Widget();
	ui.setConnectsToLogWindow(l_widget);

	Loki::Field<0>(w_list.back()) = l_widget;
	Loki::Field<1>(w_list.back()) = 3;
	
	exe_timer = new QTimer(this);
	update_timer = new QTimer(this);

	connect(exe_timer,				SIGNAL(timeout()),		this, SLOT(executionCommand()));
	connect(update_timer,			SIGNAL(timeout()),		this, SLOT(updateCommandDelayTime()));
	connect(&ITCObject::Instance(), SIGNAL(execFinishDM()), this, SLOT(finishComExec()));
	connect(&ITCObject::Instance().getAutoExecThread(), SIGNAL(stopDialogExec()), this, SLOT(stop()));
	connect(&ITCObject::Instance(), SIGNAL(needExecAloneCommand(QString)), this, SLOT(aloneCommandExec(QString)));

	new QShortcut(QKeySequence("Esc"), this, SLOT(clearCommandHighlighting()));
}
void DialogPage::clearCommandHighlighting()
{
	Trace T("DialogPage::clearCommandHighlighting");
	if(currentEditCommandFromQueue >= 0)
		ui.highlightChosenEditingCommand(currentEditCommandFromQueue);

	currentEditCommandFromQueue = -1;
}
void DialogPage::tree_item_clicked(const QModelIndex &index)
{
	Trace T(QString("DialogPage::tree_item_clicked row %1").arg(index.row()).toStdString());
	ui.tree_item_clicked(index);
}
bool DialogPage::makeEmptyCommand(CCommand& command)
{
	try
	{
		Trace T("DialogPage::makeEmptyCommand");
		currentEditCommandFromQueue = -1;

		command.com = ui.getCommand();
		return (command.com != NULL);
	}
	CATCH_EXCEPTION("DialogPage::makeEmptyCommand()");
	return false;
}
void DialogPage::modules_list_item_clicked(const QModelIndex &index)
{
	try
	{
		Trace T(QString("DialogPage::modules_list_item_clicked row %1").arg(index.row()).toStdString());
		ui.modules_list_item_clicked(index);
		clearCommandHighlighting();
	}
	CATCH_EXCEPTION("DialogPage::modules_list_item_clicked()");
}

void DialogPage::modules_list_item_doubleclicked(const QModelIndex &index)
{
	try
	{
		Trace T(QString("DialogPage::modules_list_item_doubleclicked row %1").arg(index.row()).toStdString());
		ui.modules_list_item_doubleclicked(index);
		clearCommandHighlighting();
	}
	CATCH_EXCEPTION("DialogPage::modules_list_item_doubleclicked()");
}

void DialogPage::executionCommand(const CCommand& command)
{
	try
	{
		Trace T("DialogPage::executionCommand");
		exe_timer->stop();
		update_timer->stop();
		alone_command = (command.com != NULL);
		CCommand prc  = (alone_command) ? command : commandQueue.at(ec_ind);
		if(!alone_command)
			ui.changeCommandstatus(ec_ind, "Выполняется", prc.time_delay);

		QString program = QString("%1(%2);\n").arg(prc.com->name).arg(prc.show_values.isEmpty() ? "" : prc.show_values.join(","));
		T << "program =  " << program.toStdString() << std::endl;
		if(from_am)
		{
			T << "from am" << std::endl;
			ITCObject::Instance().writeExecStr(program);
			ITCObject::Instance().getEvalParam(Evaluator::DEBUG).toBool() ? ITCObject::Instance().userReady() : SetEvent(ITCObject::Instance().autoThreadExec);
		}
		else
		{
			ITCObject::Instance().setEvalParam(Evaluator::DIRECTIVE_SIGNAL, true);
			ITCObject::Instance().evalProgram(program);
		}
	}
	CATCH_EXCEPTION("DialogPage::executionCommand()");
}

void DialogPage::finishComExec()
{
	try
	{
		Trace T("DialogPage::finishComExec");
		T << "Check alone flag " << std::endl;

		if(!alone_command)
		{
			int m = commandQueue.count();
			T << "Check exec ind = " << ec_ind << std::endl;
			if((ec_ind >= 0) && (ec_ind < m))
				ui.changeCommandstatus(ec_ind, "Завершено", commandQueue.at(ec_ind).time_delay);
	
			/*if(!executed)
				return;*/

			int prev_ind = ec_ind ;
			++increment;
			ec_ind = getCurrentCommandIndex();
			T << "Check next exec ind = " << ec_ind << std::endl;
			if((ec_ind > 0) && (m > 0) && (ec_ind < m))
			{	
				for(int i = prev_ind + 1; i < ec_ind; ++i)
				{
					ui.commandIsMissed(i);
					ui.disableCommandTimeDelay(i);
				}
				ui.disableCommandTimeDelay(ec_ind);
				
				update_timer->start();
				T << "start exec" << std::endl;
				return exe_timer->start(commandQueue[ec_ind].time_delay);
			}	
		}
		increment = 0;

		if(!commandQueue.isEmpty())
			ui.enableChosenModel();

		executed = false;
		QMetaObject::invokeMethod(mainWidget, "blockPages", Qt::DirectConnection, Q_ARG(bool, false));
		cg->changeButtonsStatus(true);
		if(from_am)
			cg->enableRetBtn(true);
	}
	CATCH_EXCEPTION("DialogPage::finishComExec()");
}

void DialogPage::exe_btn_clicked()
{	
	try
	{
		Trace T("DialogPage::exe_btn_clicked");
		
		if(from_am)
			cg->enableRetBtn(false);
		T << "set mode " << std::endl;
		ITCObject::Instance().setCurrentThreadMode(ExecParams::DM);
		setFocus(); //Для подтверждения ввода из очереди при нажатии на hotkey
		executed = !executed;
		QList<int> checked_rows;
		ec_ind = (ui.getChosenModelCount() > 0) ? getCurrentCommandIndex(checked_rows) : 0;
		T << "exec ind = " << ec_ind << std::endl;
		int ch_rows = checked_rows.count();
		T << "check rows " << std::endl;
		if(!executed && ((ch_rows > 0) || (!ch_rows && (ui.getParamModelCount() > 0))))
		{
			T << "stop exec" << std::endl;
			static_cast<ConfigDialog*>(mainWidget)->blockPages(false);
			T << "stop timers" << std::endl;
			exe_timer->stop();
			update_timer->stop();
			T << "abort all" << std::endl;
			ITCObject::Instance().getAutoExecThread().getEvaluator()->abortAll();
			LOGSMODEL::Instance().addProtocol(QString("Выполнение директивы %1 было прервано.").arg(ITCObject::Instance().readExecStr()));
			if(ch_rows > 0)
			{
				T << "stop cur exec directive" << std::endl;
				exeTimeChanged(ec_ind);
				ui.setCommandEnable(ec_ind);
				ui.changeCommandstatus(ec_ind, "Прервано", commandQueue[ec_ind].time_delay);
			}
			T << "change buttons state" << std::endl;
			cg->changeButtonsStatus(true);
			if(from_am)
				cg->enableRetBtn(true);
			return;
		}
		if(op->get(ClientOptions::LN_CONFIRM_MSG).toBool() && !instruments::showAdvanceMsg(MKPASTATE::Instance().isTested(), confirm_msg, "Вы уверены что хотите выполнить директиву?"))
		{
			executed = false;
			return;
		}
		if(currentEditCommandFromQueue == -1)
		{
			Command* tmp_command = ui.getCommand();
			T << "not alone command exec" << std::endl;
			bool need_exec_queue = true;
			if(checked_rows.count() && tmp_command)
			{
				QMessageBox msg(QMessageBox::Information, "Внимание", "Вы уверены, что хотите выполнить очередь директив?\n");
				msg.setFont(instruments::mainFont());
				msg.addButton(new QPushButton("Очередь"), QMessageBox::AcceptRole);
				msg.addButton(new QPushButton("Директиву из таблицы"), QMessageBox::ActionRole);
				msg.addButton(new QPushButton("Отмена"), QMessageBox::RejectRole);
			
				 int res = msg.exec();
				 if(res ==  QMessageBox::ActionRole)
					 return;

				 need_exec_queue = !res;
			}
			if(checked_rows.count() && need_exec_queue)
			{
				if(increment > 0)
				{
					T << "continue exec" << std::endl;
					if(!instruments::showSimpleMsg("Выполнение директивы", "Не все директивы были выполнены.\nВы хотите продолжить?"))
					{
						update_timer->stop();
						for(int i = 1; i <= ec_ind; ++i)
						{
							ui.resetCommandStatus(i, commandQueue[i].time_delay);
							ui.setCommandEnable(i);
						}
						ui.resetCommandStatus(0, commandQueue[0].time_delay);
						increment = 0;
						ec_ind = checked_rows[0];
					}
					else
						exeTimeChanged(ec_ind);
				}
				else
				{
					T << "clear directives status" << std::endl;
					for(int i = 0, end = ui.getChosenModelCount(); i < end; ++i)
						ui.resetCommandStatus(i, commandQueue[i].time_delay);

					for(int i = 0; i < ec_ind;++i)
					{
						ui.commandIsMissed(i);
						ui.disableCommandTimeDelay(i);
					}
				}
				T << "change btn state" << std::endl;
				cg->changeButtonsStatus(false);
				ui.disableCommandTimeDelay(ec_ind);
				update_timer->start(1000);
				static_cast<ConfigDialog*>(mainWidget)->blockPages(true);
				T << "start exec" << std::endl;
				exe_timer->start(commandQueue[ec_ind].time_delay);
			}
			else
			{
				QVariantList tmp_list = ui.getCommandValues();
				T << "clear directives status" << std::endl;
				if(!instruments::makeParamInputCriticalMsg(tmp_list))
				{
					executed = false;
					increment = 0;
					return;
				}
				CCommand command;
				if(makeEmptyCommand(command))
				{
					T << "make empty command" << std::endl;
					ec_ind = 0;
					increment = 0;
					cg->changeButtonsStatus(false);
					command.values = tmp_list;
					command.show_values = ui.getCommandShowValues();
					command.time_delay = 0;
					static_cast<ConfigDialog*>(mainWidget)->blockPages(true);
					executionCommand(command);
				}
				else
				{
					executed = false;
					QMessageBox msg(QMessageBox::Critical,"Ошибка исполнения!", "Директива не задана!");
					msg.setFont(instruments::mainFont());
					msg.exec();
				}
			}
		}
		else
		{
			ui.disableCommandTimeDelay(currentEditCommandFromQueue);
			cg->changeButtonsStatus(false);
			static_cast<ConfigDialog*>(mainWidget)->blockPages(true);
			T << "exec queue" << std::endl;
			executionCommand(commandQueue[currentEditCommandFromQueue]);
		}
	}
	CATCH_EXCEPTION("DialogPage::exe_btn_clicked()");
}
void DialogPage::add_btn_clicked()
{
	try
	{
		Trace T("DialogPage::add_btn_clicked");
		setFocus(); //Для подтверждения ввода из очереди при нажатии на hotkey
		
		CCommand prc;
		prc.com = ui.getCommand();
		if(prc.com != NULL)
		{
			QVariantList tmp_list = ui.getCommandValues();
			if(instruments::makeParamInputCriticalMsg(tmp_list) || !ui.getParamModelCount())
			{
				
				prc.values = tmp_list;
				prc.show_values = ui.getCommandShowValues();
				ui.addCommandToQueue(ui.getCommand()->name);
				prc.time_delay = QTime(0, 0, 0, 0).msecsTo(ui.getTimeDelay(commandQueue.count()));
				commandQueue.push_back(prc);
				return;
			}
		}
	}
	CATCH_EXCEPTION("DialogPage::add_btn_clicked()");
}
void DialogPage::del_btn_clicked()
{
	try
	{
		Trace T("DialogPage::del_btn_clicked");
		foreach(int n, ui.getIndexFocusCommandFromChosenModel())
		{
			if(n == currentEditCommandFromQueue)
				clearCommandHighlighting();

			commandQueue.removeAt(n);
			ui.deleteCommandFromChosenModel(n);

			if((n == ec_ind) && executed)
			{
				++increment;
				ec_ind = getCurrentCommandIndex();
				exe_timer->stop();
				int m = commandQueue.count();
				if((ec_ind < m) && (m > 0))
					exe_timer->start(commandQueue[ec_ind].time_delay);
				else
				{
					increment = 0;
					ui.clearChosenModel();
				}
			}
		}
		if(!ui.getChosenModelCount())
			currentEditCommandFromQueue = -1;
	}
	CATCH_EXCEPTION("DialogPage::del_btn_clicked()");
}
void DialogPage::clear_btn_clicked()
{
	try
	{
		Trace T("DialogPage::clear_btn_clicked");
		if(!ui.getChosenModelCount())
			return;

		if(instruments::showSimpleMsg("Внимание","Вы уверены что хотите очистить очередь?"))
		{

			exe_timer->stop();
			update_timer->stop();
			increment = 0;
			clearCommandHighlighting();
			ui.clearChosenModel();
			commandQueue.clear();

			if(executed)
			{
				executed = false;
				cg->changeButtonsStatus(true);
			}
		}
	}
	CATCH_EXCEPTION("DialogPage::clear_btn_clicked()");
}
void DialogPage::save_btn_clicked()
{
	try
	{
		Trace T("DialogPage::save_btn_clicked");
		if(!commandQueue.count())
			QMessageBox::critical(0, "Ошибка", "Невозможно выполнить сохранение: отсутствуют директивы в очереди!", QMessageBox::Ok);
		else
		{
			QString fileName = QFileDialog::getSaveFileName(this, "Сохранение командного файла", op->getPath(ClientOptions::CUR_DIALOG_PATH), "Командные файлы (*.mcf);;Файлы ИОК(*.js)");
			op->setPath(ClientOptions::CUR_DIALOG_PATH, QFileInfo(fileName).absoluteDir().path());

			if(fileName.right(2) == "js")
			{
				QFile file(fileName);
				file.open(QIODevice::WriteOnly | QIODevice::Text);

				foreach(CCommand cur_com, commandQueue)
				{
					if(cur_com.time_delay > 0)
						file.write(QString("ОЖИДАНИЕ(%1,\"мс\");\n").arg(cur_com.time_delay).toUtf8());

					file.write(QString("%1(%2);\n").arg(cur_com.com->name).arg(cur_com.show_values.join(",")).toUtf8());
				}
				file.close();
			}
			else
			{
				QList<int> checked_list = ui.getCheckedRows();
				QSettings saves(fileName,QSettings::IniFormat,this);
				saves.clear();
				for(int i = 0, end = commandQueue.count(); i < end; ++i)
				{
					QVariantMap time_and_values;
					time_and_values.insert("time", ui.getTimeDelay(i));
					time_and_values.insert("values", commandQueue[i].values);
					time_and_values.insert("show_values",commandQueue[i].show_values);
					time_and_values.insert("checked", (bool)checked_list.contains(i));

					saves.setValue(QString("%1%2").arg(i).arg(commandQueue[i].com->name), time_and_values);
				}

				saves.sync();
			}
		}
	}
	CATCH_EXCEPTION("DialogPage::save_btn_clicked()");
}
void DialogPage::load_btn_clicked()
{
	try
	{
		Trace T("DialogPage::load_btn_clicked");
		QString fileName = QFileDialog::getOpenFileName(this, "Выберите командный файл",op->getPath(ClientOptions::CUR_DIALOG_PATH),"Файлы (*.mcf)");

		if (!fileName.isEmpty())
		{
			clearCommandHighlighting();
			commandQueue.clear();
			ui.clearChosenModel();		

			QSettings loads(fileName,QSettings::IniFormat,this);
			op->setPath(ClientOptions::CUR_DIALOG_PATH, QFileInfo(fileName).absoluteDir().path());

			QStringList keys = loads.allKeys();
			for(int i = 0, end = keys.count(); i < end; ++i)
			{
				CCommand prc;
				QVariantMap time_and_values = loads.value(keys[i]).toMap();
				prc.values = time_and_values.value("values").toList();
				prc.show_values = time_and_values.value("show_values").toStringList();
				int time = QTime(0, 0, 0, 0).msecsTo(time_and_values.value("time").toTime());
				QString com_name = QString(keys[i]).remove(QRegExp("^(\\d+)"));
			
				prc.com = ui.find_command(com_name, ui.getModules());
			
				prc.time_delay = time;
				ui.addCommandToQueue(com_name, time_and_values.value("checked").toBool() ? Qt::Checked : Qt::Unchecked);
				commandQueue.push_back(prc);
				ui.resetCommandStatus(i, time);
			}
		}
	}
	CATCH_EXCEPTION("DialogPage::load_btn_clicked()");
}
void DialogPage::return_btn_clicked()
{
	try
	{
		Trace T("DialogPage::return_btn_clicked");
		from_am = false;
		cg->enableRetBtn(false);
		blockExe(true);
		ITCObject::Instance().getAutoExecThread().toAM();
	}
	CATCH_EXCEPTION("DialogPage::return_btn_clicked()");
}
void DialogPage::updateCommandDelayTime()
{
	try
	{
		Trace T("DialogPage::updateCommandDelayTime");
		int m = commandQueue.count();
		((m > 0) && (ec_ind < m)) ? ui.updateTime(ec_ind) : update_timer->stop();
	}
	CATCH_EXCEPTION("DialogPage::updateCommandDelayTime()");
}

void DialogPage::table_item_doubleclicked(const QModelIndex& index)
{
	try
	{
		Trace T(QString("DialogPage::table_item_doubleclicked row %1").arg(index.row()).toStdString());
		T << QString("Index row %1").arg(index.row()).toStdString() << std::endl;
		if(!index.column())
			return;
	
		int row = index.row();
		
		T << "clearCommandHighlighting" << std::endl;
		if(currentEditCommandFromQueue >= 0)
			ui.highlightChosenEditingCommand(currentEditCommandFromQueue);

		if(row != currentEditCommandFromQueue)
		{
			T << "Highlighting command" << std::endl;
			currentEditCommandFromQueue = row;
			ui.chosen_table_item_doubleclicked(&commandQueue[row]);
			ui.highlightChosenEditingCommand(row, true);
		}
		else
			currentEditCommandFromQueue = -1;
	}
	CATCH_EXCEPTION("DialogPage::table_item_doubleclicked()");
}
void DialogPage::commandDataChange(QAbstractItemModel* model, const QModelIndex& index)
{
	try
	{
		Trace T(QString("DialogPage::commandDataChange row %1").arg(index.row()).toStdString());
		if(commandQueue.count() > 0)
		{
			if(!ui.getChosenModelCount())
			{
				commandQueue[0].values = ui.getCommandValues();
				commandQueue[0].show_values = ui.getCommandShowValues();
			}
			else if(currentEditCommandFromQueue >= 0)
				 {
					commandQueue[currentEditCommandFromQueue].values = ui.getCommandValues();
					commandQueue[currentEditCommandFromQueue].show_values = ui.getCommandShowValues(); 
				 }
		}
	}
	CATCH_EXCEPTION("DialogPage::commandDataChange()");
}

void DialogPage::finishSearh(QString com_name)
{
	Trace T(QString("DialogPage::finishSearh com_name %1").arg(com_name).toStdString());
	ui.searchListItemClicked(com_name);
}
void DialogPage::showTable(com_param* param,QVariant value,QString control_val)
{
	Trace T(QString("DialogPage::showTable param %1 value %2 control_val %3").arg(param->name).arg(instruments::QVariantToString(value, false).arg(control_val)).toStdString());
	ui.showTable(param, value, control_val);
}
void DialogPage::exeTimeChanged(int row)
{	
	try
	{
		Trace T(QString("DialogPage::exeTimeChanged row %1").arg(row).toStdString());
		commandQueue[row].time_delay = QTime(0, 0, 0, 0).msecsTo(ui.getTimeDelay(row));
	}
	CATCH_EXCEPTION("DialogPage::exeTimeChanged()");
}
bool DialogPage::eventFilter(QObject *obj, QEvent *ev)
{
	try
	{
		Trace T("DialogPage::eventFilter");
		if(ev->type() == QEvent::KeyPress)
		{
			QKeyEvent* k_ev = static_cast<QKeyEvent*>(ev);

			if(ui.isModulesTreeFocused())
			{
				if(k_ev->key() == Qt::Key_Right)
					ui.setFocusToList();

				if(k_ev->key() == Qt::Key_Left)
					QMetaObject::invokeMethod(mainWidget, "setFocusToStackWidget");

				return true;
			}

			if(ui.isFirstColumnElementFocused() && (k_ev->key() == Qt::Key_Left))
			{
				ui.setFocusToTree();
				return true;
			}
		}
		return QWidget::eventFilter(obj, ev);
	}
	CATCH_EXCEPTION("DialogPage::eventFilter()");
	return false;
}

void DialogPage::shiftCommands(int old_ind, int new_ind)
{
	try
	{
		Trace T(QString("DialogPage::shiftCommands old_ind %1 new_ind %2").arg(old_ind).arg(new_ind).toStdString());
		if((old_ind == currentEditCommandFromQueue) && (currentEditCommandFromQueue != -1))
			currentEditCommandFromQueue = new_ind;

		commandQueue.insert(new_ind, commandQueue[old_ind]);

		if(new_ind < old_ind) 
			++old_ind;
		else if(currentEditCommandFromQueue != -1)
			--currentEditCommandFromQueue;

		commandQueue.removeAt(old_ind);
	}
	CATCH_EXCEPTION("DialogPage::shiftCommands()");
}

int DialogPage::getCurrentCommandIndex(QList<int>& ind_list)
{
	Trace T("DialogPage::getCurrentCommandIndex");
	ind_list = ui.getCheckedRows();
	int count = ind_list.count();
	return ((count > 0) && (increment < count)) ? ind_list[increment] : -1;
}

void DialogPage::setAmMModeFlag()
{
	Trace T("DialogPage::setAmMModeFlag");
	from_am = true;

	QScriptEngine* engine = ITCObject::Instance().getEngine();
	if(engine && engine->isEvaluating())
		cg->enableRetBtn(true);
}

void DialogPage::blockExe(bool block)
{
	Trace T("DialogPage::blockExe");
	cg->blockExeButtons(block);
}

void DialogPage::showLogs(bool show)
{
	Trace T("DialogPage::showLogs");
	ui.showLogs(show);
}

void DialogPage::stop()
{
	Trace T("DialogPage::stop");
	exe_timer->stop();
	update_timer->stop();
	for(int i = 0; i < commandQueue.count(); ++i)
	{
		ui.resetCommandStatus(i, commandQueue[i].time_delay);
		ui.setCommandEnable(i);
	}
	increment = 0;
	ec_ind = 0;
	QList<int> checked_rows;
	if(ui.getChosenModelCount() > 0) 
	{
		getCurrentCommandIndex(checked_rows);
		ec_ind = checked_rows[0];
	}
	cg->changeButtonsStatus(true);
	if(from_am)
		cg->enableRetBtn(true);
	
	executed = false;
	QMetaObject::invokeMethod(mainWidget, "blockPages", Qt::DirectConnection, Q_ARG(bool, false));
}

void DialogPage::aloneCommandExec(QString cmd)
{
	
	if(executed)
	{
		exe_timer->stop();
		update_timer->stop();
	}
	/*else
		cg->changeButtonsStatus(false);*/

	ITCObject::Instance().setEvalParam(Evaluator::DIRECTIVE_SIGNAL, executed);
	ITCObject::Instance().evalProgram(cmd);
	if(executed)
	{
		update_timer->start();
		exe_timer->start(QTime(0, 0, 0, 0).msecsTo(ui.getTimeDelay(ec_ind)));
	}
	/*else
		cg->changeButtonsStatus(true);*/
}

void DialogPage::ChangeKeypad(const QModelIndex &index)
{
	ActivateKeyboardLayout((HKL)MAKELANGID(LANG_ENGLISH, SUBLANG_DEFAULT), KLF_SETFORPROCESS);
}