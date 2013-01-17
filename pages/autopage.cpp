#include "autopage.h"
#include "../AppServer.h"
#include "../MKPA_state.h"
#include "../common_functions/instruments.h"
#include <boost/exception/diagnostic_information.hpp>

AutoPage::AutoPage(const ClientOptions* options, QWidget *parent) : mainWidget(parent), base_page(parent), 
	ui(this), op(options), ec_ind(0), executed(false), needRestart(false), isNormal(true), 
	confirm_msg(true), increment(0) 
{
	proc_start_date_time = "";
	ui.setUpDialog(options);
	connect(parent, SIGNAL(closeUserDialogs()), this, SLOT(closeUserDialogs()));

	w_list.push_back(WIDGETS_POS());
	cga = new control_group_auto(this, options);
	connect(parent, SIGNAL(hotkeysChanged()), cga, SLOT(updateHotKeys()));

	Loki::Field<0>(w_list.back()) = cga;
	Loki::Field<1>(w_list.back()) = 1;

	connect(ui.getChosenSelectionModel(), SIGNAL(selectionChanged(QItemSelection,QItemSelection)), this, SLOT(setDebugStatus()));

	w_list.push_back(WIDGETS_POS());

	Log_Widget* l_widget =  new Log_Widget();
	ui.setConnectsToLogWindow(l_widget);

	Loki::Field<0>(w_list.back()) = l_widget;
	Loki::Field<1>(w_list.back()) = 2;

	exe_timer = new QTimer(this);
	connect(exe_timer,	SIGNAL(timeout()), this, SLOT(executionFile()));

	update_timer = new QTimer(this);
	connect(update_timer, SIGNAL(timeout()), this, SLOT(updateCommandDelayTime()));

	connect(ITCObject::Instance().getAutoExecThread().getEvaluator(),	SIGNAL(execFinishAM(bool)),	  this,				SLOT(finishComExec(bool)));
	connect(&ITCObject::Instance().getAutoExecThread(),	SIGNAL(processExecuting(QString)),			  this,				SLOT(currentExecProcess(QString)));
	connect(&ITCObject::Instance().getAutoExecThread(),	SIGNAL(returnToPrevious()),					  this,				SLOT(returnToPreviousEP()));
	connect(&ITCObject::Instance(),						SIGNAL(serverError(QString)),				  this,				SLOT(serverError(QString)));
	connect(&ITCObject::Instance(),						SIGNAL(inputValue(QString,QString,QString)),  ui.inputDialog(), SLOT(start(QString,QString,QString)));
	connect(&ITCObject::Instance(),						SIGNAL(chooseValue(QString, QStringList)),	  this,				SLOT(makeChoiceDlg(QString, QStringList)));
}

void AutoPage::tree_item_doubleclicked(const QModelIndex &index)
{
	if(AutoPage_ui::JSFILE == index.data(Qt::UserRole).toInt())
		add_btn_clicked();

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

void AutoPage::makeProcess(QString name, QString path)
{
	try
	{
		std::shared_ptr<CProcess> cproc(new CProcess);
		cproc->name = name;
		cproc->path = path;
		cproc->time_delay = 0;
		processQueue.append(cproc);
	}
	catch(boost::exception& exp)
	{
		LOGSMODEL::Instance().clientCatcherError("AutoPage::makeProcess() "+ QString(boost::diagnostic_information(exp).c_str()));
	}
	CATCH_EXCEPTION("AutoPage::makeProcess()");
}

void AutoPage::startExeProcess()
{
	try
	{
		cga->changeExeBtnStatus(true);
		static_cast<ConfigDialog*>(mainWidget)->blockPages(true);
		ITCObject::Instance().setCurrentThreadMode(ExecParams::AM);
		ui.setVisibleEPTree(true);

		ui.disableProcessTimeDelay(ec_ind);
		
		update_timer->start(1000);

		exe_timer->start(processQueue.at(0)->time_delay);
	}
	CATCH_EXCEPTION("ArchivePage_ui::findProtocolInTree()");
}
QString AutoPage::getTime(bool shorten)
{
	QString ret_str = "";
	bool need_set = ITCObject::Instance().getGuiFlag();

	ITCObject::Instance().setGuiFlag(!need_set);
	ret_str = ITCObject::Instance().getServerTime(true);
	ITCObject::Instance().setGuiFlag(need_set);
	if(shorten)
	{
		if(ret_str.count() > 9)
			ret_str.chop(9);

		ret_str.replace(':','.');
	}
	return ret_str;
}

void AutoPage::executionFile()
{
	try
	{
		exe_timer->stop();
		update_timer->stop();
		connect(LOGSMODEL::Instance().getProtocolsModel(), SIGNAL(rowAdded(QString)), this, SLOT(addLineToProtocolList(QString)));

		isNormal = true;
		CProcess prc = *processQueue.at(ec_ind).get();
		QString filePath = prc.path;
		if(ui.getChosenModelCount() > 0)
			ui.changeCommandstatus(ec_ind, "Выполняется", prc.time_delay);
		
		ui.addProcessToEPTree(QFileInfo(filePath).fileName());

		QStringList errors = instruments::checkFile(filePath);
		
		proc_start_date_time = QDate::currentDate().toString("yyyy.MM.dd_") + getTime(true);
		ITCObject::Instance().setGuiFlag(false);
		QFileInfo fi(filePath);
		LOGSMODEL::Instance().addProtocol(QString("Начало выполнения процесса управления: %1 %2_%3\nДиректория процесса: %4")
			.arg(fi.baseName()).arg(QDate::currentDate().toString("yyyy.MM.dd")).arg(getTime()).arg(fi.canonicalPath()));
		
		if(!errors.isEmpty())
		{
			isNormal = false;

			LOGSMODEL::Instance().addProtocol("Невозможно выполнение файла " + filePath + "\nСинтаксические ошибки: ");
			foreach(QString err, errors)
				LOGSMODEL::Instance().addProtocol(filePath + " " + err);

			finishComExec(false);
		}
		else
			ITCObject::Instance().evalFile(filePath);
	}
	CATCH_EXCEPTION("AutoPage::executionFile()");
}

void AutoPage::finishComExec(bool stopped)
{
	try
	{
		ui.returnToPreviousEP();

		QString file_path = ITCObject::Instance().getExeFileName();
		if(!file_path.isEmpty())
			makeAutoProtocolFile(file_path);

		if(processQueue.isEmpty() || !executed)
		{
			static_cast<ConfigDialog*>(mainWidget)->blockPages(false);
			cga->changeExeBtnStatus(false);
			return ui.saveRecentList();
		}
		int m = processQueue.count();
		if(ec_ind < m)
			ui.changeCommandstatus(ec_ind, "Завершено", processQueue[ec_ind]->time_delay);

		int prev_ind = ec_ind;
		++increment;
		ec_ind = getCurrentCommandIndex();

		if((ec_ind > 0) && (ec_ind < m) && (m > 0) && !stopped)
		{
			for(int i = prev_ind + 1; i < ec_ind; ++i)
			{
				ui.processIsMissed(i);
				ui.disableProcessTimeDelay(i);
			}
			ui.disableProcessTimeDelay(ec_ind);

			update_timer->start(1000);
			exe_timer->start(processQueue.at(prev_ind)->time_delay);
		}
		else
		{
			increment = 0;
			ui.enableChosenModel();
			executed = false;
			cga->changeExeBtnStatus(false);
			static_cast<ConfigDialog*>(mainWidget)->blockPages(false);
			ui.saveRecentList();
		}
	}
	CATCH_EXCEPTION("AutoPage::finishComExec()");
}

void AutoPage::closeUserDialogs()
{
	ui.closeUserDialogs();
}

void AutoPage::exe_btn_clicked()
{	
	try
	{
		ITCObject::Instance().setEvalParam(Evaluator::DEBUG, false);
		executed = !executed;
		QList<int> checked_rows;
		ec_ind = getCurrentCommandIndex(checked_rows);
		cga->setDebugEnabled(false);
		if(!executed)
		{
			static_cast<ConfigDialog*>(mainWidget)->blockPages(false);
			ITCObject::Instance().getAutoExecThread().getEvaluator()->stopEvaluate();
			ui.closeUserDialogs();
			exe_timer->stop();
			update_timer->stop();
			LOGSMODEL::Instance().addProtocol("Исполнение ИОК было прервано.");
			exeTimeChanged(ec_ind);
			ui.setProcessEnable(ec_ind);
			ui.changeCommandstatus(ec_ind, "Прервано", processQueue[ec_ind]->time_delay);
			cga->changeExeBtnStatus(false);
			return;
		}

		ui.clearEPTree();

		if(op->get(ClientOptions::LN_CONFIRM_MSG).toBool() && !instruments::showAdvanceMsg(MKPASTATE::Instance().isTested(), confirm_msg, "Вы уверены что хотите запустить ИОК?"))
		{
			executed = false;
			return;
		}
		if(checked_rows.count())
		{
			if(increment > 0)
			{
				if(!instruments::showSimpleMsg("Выполнение ИОК","Не все ИОКи были выполнены.\nВы хотите продолжить?"))
				{
					update_timer->stop();
					/* Сброс статуса процесса при запуске очереди заново.
					 * у всех процессов выполненных до последнего восстанавливается время и выставляется статус "В очереди".
					 * Для первого процесса время и статус выставляются отдельно в процессе повторного запуска очереди.
					 * Текущий индекс ИКФ выставляется в сбрасывается
					 */
					for(int i = 1; i <= ec_ind; ++i)
					{
						ui.resetProcessStatus(i, processQueue.at(i)->time_delay);
						ui.setProcessEnable(i);
					}
					ui.resetProcessStatus(0, processQueue.at(0)->time_delay);
					ec_ind = 0;
				}
				else
					exeTimeChanged(ec_ind);
			}
			else
			{
				for(int i = 0; i < ui.getChosenModelCount(); ++i)
					ui.resetProcessStatus(i, processQueue.at(i)->time_delay);

				for(int i = 0; i < ec_ind; ++i)
				{
					ui.processIsMissed(i);
					ui.disableProcessTimeDelay(i);
				}
			}

			update_timer->start(1000);
			startExeProcess();
		}
		else
		{
			if(ui.selectedProcessesInTree().count() > 0)
			{
				int cm_count = ui.getChosenModelCount();
				ec_ind = cm_count;
				increment = 0;
				QStringList proc_list = ui.addProcessToQueue(true);
				for(int i = 0, end = proc_list.count(); i < end; i += 2)
					makeProcess(proc_list[i], proc_list[i + 1]);

				startExeProcess();
			}
			else
			{
				executed = false;
				QMessageBox msg(QMessageBox::Critical,"Ошибка исполнения!","ИОК не задано!");
				msg.setFont(instruments::mainFont());
				msg.exec();
			}
		}
	}
	CATCH_EXCEPTION("AutoPage::exe_btn_clicked()");
}

void AutoPage::add_btn_clicked()
{
	try
	{
		QStringList proc_list = ui.addProcessToQueue();
		for(int i = 0, end = proc_list.count(); i < end; i += 2)
			makeProcess(proc_list[i], proc_list[i + 1]);
	}
	CATCH_EXCEPTION("AutoPage::add_btn_clicked()");
}

void AutoPage::del_btn_clicked()
{
	try
	{
		foreach(int n, ui.getIndexFocusCommandFromChosenModel())
		{
			processQueue.removeAt(n);
			ui.deleteProcessFromChosenModel(n);
		
			if((n == ec_ind) && executed)
			{
				++increment;
				ec_ind = getCurrentCommandIndex();
				exe_timer->stop();
				int m = processQueue.count();
				if((++ec_ind < m) && m > 0)
					exe_timer->start(processQueue.at(ec_ind)->time_delay);
				else
				{
					increment = 0;
					ui.clearChosenModel();
				}
			}
		}
	}
	CATCH_EXCEPTION("AutoPage::del_btn_clicked()");
}

void AutoPage::clear_btn_clicked()
{
	try
	{
		if((ui.getChosenModelCount() > 0) && instruments::showSimpleMsg("Внимание","Вы уверены что хотите очистить очередь?"))
		{
			exe_timer->stop();
			update_timer->stop();
			increment = 0;
			ui.clearChosenModel();
			processQueue.clear();
			cga->setDebugEnabled(false);

			if(executed)
			{
				ITCObject::Instance().getAutoExecThread().getEvaluator()->stopEvaluate();
				executed = false;
				cga->changeExeBtnStatus(false);
			}
		}
	}
	CATCH_EXCEPTION("AutoPage::clear_btn_clicked()");
}

void AutoPage::addLogWindowToDebugger(QScriptEngineDebugger* _debugger, const ClientOptions* options)
{
	try
	{
		if(_debugger)
		{
			QMainWindow* win = _debugger->standardWindow();

			win->setFont(instruments::mainFont());
			QWidget* main_widg = new QWidget();
			QHBoxLayout* h_layout = new QHBoxLayout(main_widg);

			QDockWidget *log_window = new QDockWidget(win);
			log_window->setWindowTitle(tr("Журнал и протокол"));
			
			
			QMenu* extra_menu = win->menuBar()->addMenu("Доп. настройки");
			extra_menu->addAction(log_window->toggleViewAction());

			LogWindow* log_w = new LogWindow(options);
			Log_Widget* l_widget = new Log_Widget();
			log_w->makeInteraction(l_widget);
			l_widget->setFixedWidth(300);
			
			h_layout->addWidget(log_w);
			h_layout->addWidget(l_widget);

			log_window->setWidget(main_widg);
			win->addDockWidget(Qt::TopDockWidgetArea, log_window);
		}
	}
	CATCH_EXCEPTION("AutoPage::addLogWindowToDebugger()");
}

void AutoPage::debug_btn_clicked()
{
	try
	{
		if(!MKPASTATE::Instance().isTested())
			return (void)QMessageBox::critical(0, "Ошибка", "МКПА не протестировано. Выполнение директив запрещено. Протестируйте МКПА.", QMessageBox::Ok);

		static_cast<ConfigDialog*>(mainWidget)->blockPages(true);
		cga->blockExeButtons(true);
		QList<int> int_list = ui.getIndexFocusCommandFromChosenModel();
	
		if(int_list.count() > 0)
		{

			qStableSort(int_list.begin(), int_list.end());

			foreach(auto i, int_list)
			{
				connect(LOGSMODEL::Instance().getProtocolsModel(), SIGNAL(rowAdded(QString)), this, SLOT(addLineToProtocolList(QString)));
				QScriptEngineDebugger deb;
				addLogWindowToDebugger(&deb, op);
				connect(&deb, SIGNAL(editor(QString)), this, SLOT(debuggerFileToEditor(QString)));
				QString fileName = processQueue[i]->path;
				debugFile(QFileInfo(fileName).canonicalFilePath(), mainWidget, this, deb, op, needRestart);
				makeAutoProtocolFile(fileName);
			}
		}
		cga->blockExeButtons(false);
		static_cast<ConfigDialog*>(mainWidget)->blockPages(false);
	}
	CATCH_EXCEPTION("AutoPage::debug_btn_clicked()");
}

void AutoPage::restartDebugger()
{
	needRestart = true;
}

void AutoPage::check_btn_clicked()
{
	try
	{
		QStringList filesList;
		QVariantMap filesWithErrors;
		int n = processQueue.count();
		if(n > 0)
			for(int i = 0; i < n; ++i)
				filesList.append(processQueue.at(i)->path);
		else
			filesList = ui.selectedProcessesInTree();

		foreach(QString fileName,filesList)
		{
			QStringList errors = instruments::checkFile(fileName);
			if(errors.count())
				filesWithErrors.insert(fileName,errors);
		}
		if(filesWithErrors.count())
		{
			QMetaObject::invokeMethod(mainWidget, "filesToEditor", Qt::QueuedConnection, Q_ARG(QVariantMap, filesWithErrors));
			QMetaObject::invokeMethod(mainWidget, "toPage",		   Qt::QueuedConnection, Q_ARG(int, confdlg_ui::EDITOR_PAGE));
		}
		else
		{
			QMessageBox msg(QMessageBox::Information,"Проверка на ошибки","Синтаксических ошибок не обнаружено!");
			msg.setFont(instruments::mainFont());
			msg.exec();
		}
	}
	CATCH_EXCEPTION("AutoPage::check_btn_clicked()");
}

void AutoPage::debuggerFileToEditor(const QString& fileName)
{
	try
	{
		LOGSMODEL::Instance().addProtocol("Переход из отладчика в редактор.");
		QVariantMap filesWithErrors;
		//QStringList errors = instruments::checkFile(fileName);
		filesWithErrors.insert(fileName, QStringList()/*errors*/);
		QMetaObject::invokeMethod(mainWidget, "filesToEditor", Qt::QueuedConnection, Q_ARG(QVariantMap, filesWithErrors));
		QMetaObject::invokeMethod(mainWidget, "toPage",		 Qt::QueuedConnection, Q_ARG(int, confdlg_ui::EDITOR_PAGE));
	}
	CATCH_EXCEPTION("AutoPage::debuggerFileToEditor()");
}

void AutoPage::setDebugStatus()
{
	try
	{
		cga->setDebugEnabled(executed ? false : ui.getChosenSelectionModel()->selectedIndexes().count() != 0);
	}
	CATCH_EXCEPTION("AutoPage::setDebugStatus()");
}

void AutoPage::addLineToProtocolList(QString line)
{
	try
	{
		if(line.contains("Ошибка") || line.contains("НЕ НОРМА") || line.contains("Нет доступа к серверу"))
			isNormal = false;

		dataListForProtocol.append(line);
	}
	CATCH_EXCEPTION("AutoPage::addLineToProtocolList()");
}

void AutoPage::makeAutoProtocolFile(const QString& processPath)
{
	try
	{
		QString proc_finish_dt = QString("%1_%2").arg(QDate::currentDate().toString("yyyy.MM.dd")).arg(getTime(true));
		LOGSMODEL::Instance().addProtocol("Окончание процесса выполнения: " + proc_finish_dt);
		disconnect(LOGSMODEL::Instance().getProtocolsModel(), SIGNAL(rowAdded(QString)), this, SLOT(addLineToProtocolList(QString)));

		Process* proc  = ui.findProcessByPath(processPath);
		QString protocolsPath = QString("%1%2").arg(instruments::fullPath(op->get(ClientOptions::PROTOCOLS).toString()))
											   .arg(proc->internalPath.isEmpty() ? "" : "/" + proc->internalPath);

		QDir proc_dir(protocolsPath);

		if(!proc_dir.exists(protocolsPath))
			proc_dir.mkpath(protocolsPath);

		//Собираем имя выходного файла///////////////////////////////////////////////////////////
		QString processName = processPath;

		processName.chop(3);
		QString prot_res = isNormal ? "Успешно": "Ошибка";
		QString tmp_str = QString("%1_%2").arg(proc_start_date_time).arg(prot_res);
		/////////////////////////////////////////////////////////////////////////////////////////////////

		//Запись в данных протокола в файл//////////////////////////////////////////////////////////////
		int n = proc_dir.entryList(QStringList() << QString("%1_%2*.log").arg(proc->name).arg(tmp_str), QDir::NoDotAndDotDot|QDir::Files).count();
		if(n != 0)
			tmp_str += QString("(%1)").arg(n);
	
		QString f_name = QString("%1_%2.log").arg(proc->name).arg(tmp_str);

		QFile file(QString("%1/%2").arg(protocolsPath).arg(f_name));

		file.open(QIODevice::WriteOnly | QIODevice::Text);

		while(dataListForProtocol.count() > 0)
			file.write(dataListForProtocol.takeFirst().toUtf8() + "\n");

		file.close();

		/////////////////////////////////////////////////////////////////////////////////////////////////
		ui.addProtocolToTree(processPath, proc_start_date_time, prot_res); 
	
		makeInputQueryToDB(proc_start_date_time, f_name, proc->internalPath);	//Сборка строки запроса в БД для добавления данных.
	}
	CATCH_EXCEPTION("AutoPage::makeAutoProtocolFile()");
}

void AutoPage::makeInputQueryToDB(QString dt, QString fname, QString in_path)
{
	QString query_str = QString("{datetime: \"%1\", fileName: \"%2\", host: \"%3\", in_path: \"%4\", logfile: \"%5\", dv_status: \"%6\"}")
								.arg(dt)
								.arg(fname)
								.arg(LOGSMODEL::Instance().getDBAddress())
								.arg(in_path)
								.arg(LOGSMODEL::Instance().getLogFileName()) 
								.arg(LOGSMODEL::Instance().getStatusFileName());

	LOGSMODEL::Instance().insertDataToDB(query_str);
}

void AutoPage::updateTree()
{
	ui.load_logs_auto();
}

void AutoPage::serverError(const QString& error)
{
	try
	{
		update_timer->stop();
		ui.serverErrorDialogInAutoMode(error);
		update_timer->start();
	}
	CATCH_EXCEPTION("AutoPage::serverError()");
}

void AutoPage::updateCommandDelayTime()
{
	try
	{
		int m = processQueue.count();
		((m > 0) && (ec_ind < m)) ? ui.updateTime(ec_ind) : update_timer->stop();
	}
	CATCH_EXCEPTION("AutoPage::updateCommandDelayTime()");
}

void AutoPage::exeTimeChanged(int row)
{	
	try
	{
		processQueue[row]->time_delay = QTime(0,0,0,0).msecsTo(ui.getTimeDelay(row));
	}
	CATCH_EXCEPTION("AutoPage::exeTimeChanged()");
}

void AutoPage::shiftCommands(int old_ind, int new_ind)
{
	try
	{
		processQueue.insert(new_ind,processQueue[old_ind]);
	
		if(new_ind < old_ind)
			++old_ind;

		processQueue.removeAt(old_ind);
	}
	CATCH_EXCEPTION("AutoPage::shiftCommands()");
}

int AutoPage::getCurrentCommandIndex(QList<int>& ind_list)
{
	ind_list = ui.getCheckedRows();
	int count = ind_list.count();
	return ((count > 0) && (increment < count)) ? ind_list[increment] : -1;
}

void AutoPage::makeChoiceDlg(QString text, QStringList vals)
{
	ui.makeChoiceDlg(text, vals);
}

void AutoPage::debugFile(const QString& fileName, QWidget* toastMsgParent, QWidget* parent, QScriptEngineDebugger& deb, const ClientOptions* op, bool& restart)
{
	try
	{
		QMetaObject::invokeMethod(parent, "showLogs", Q_ARG(bool, false));
		if(!fileName.isEmpty())
		{
			AutoExecThread& aet = ITCObject::Instance().getAutoExecThread();
			aet.setParam(AutoExecThread::REMOTE_ENGINE, true);
			ITCObject::Instance().setEvalParam(Evaluator::DIRECTIVE_SIGNAL, false);
			ITCObject::Instance().setEvalParam(Evaluator::DEBUG, true);
			QStringList errors = instruments::checkFile(fileName);

			if(!errors.isEmpty())
			{
				QString msg = QString("Файл %1 содержит синтаксические ошибки:\n%2 \nПродолжить отладку файла?").arg(fileName).arg(errors.join("\n"));
				if(!instruments::showSimpleMsg("Предупреждение", msg))
				{
					LOGSMODEL::Instance().addProtocol(QString("Невозможна отладка файла %1\nСинтаксические ошибки: ").arg(fileName));
					foreach(QString err, errors)
						LOGSMODEL::Instance().addProtocol(QString("%1 %2").arg(fileName).arg(err));
					return;
				}
			}

			QScriptEngine eng;
			
			deb.attachTo(&eng);
			deb.action(QScriptEngineDebugger::InterruptAction)->trigger();

			QList<BPInfo> bp_list =	aet.getEvaluator()->getBreakPoints();
			foreach(BPInfo bp, bp_list)
			{
				QMetaObject::invokeMethod(&deb, "setBPDataToList", Qt::DirectConnection, 
					Q_ARG(QString, bp.file_name), Q_ARG(int, bp.line_num),	   Q_ARG(int, bp.ignore),
					Q_ARG(QString, bp.condition), Q_ARG(bool, bp.single_shot), Q_ARG(bool, bp.enabled)
				);
			}
			QMetaObject::invokeMethod(toastMsgParent, "changeToastMsgParent", Qt::DirectConnection, Q_ARG(QWidget*, deb.standardWindow()));
			connect(&deb, SIGNAL(restart()), parent, SLOT(restartDebugger()));
			connect(&deb, SIGNAL(closeStdWindow(QString)), &LOGSMODEL::Instance(), SLOT(addProtocol(QString)));
			connect(&deb, SIGNAL(disableExceptionMsg()), ITCObject::Instance().getAutoExecThread().getEvaluator(), SLOT(disableExceptionMsg()));
			connect(&deb, SIGNAL(addBP(QString, int, int, QString, bool, bool)), ITCObject::Instance().getAutoExecThread().getEvaluator(), SLOT(setBreakPoint(QString, int, int, QString, bool, bool)));
			connect(&deb, SIGNAL(removeBP(QString, int)), ITCObject::Instance().getAutoExecThread().getEvaluator(), SLOT(removeBreakPoint(QString, int)));
			connect(&ITCObject::Instance(),	SIGNAL(setDebuggerBlock(bool)),	 &deb, SIGNAL(block(bool)));

			aet.getEvaluator()->setEngine(&eng);

			ITCObject::Instance().directEvalFile(fileName, &eng);
			deb.detach();

			QMetaObject::invokeMethod(toastMsgParent, "changeToastMsgParent", Qt::DirectConnection, Q_ARG(QWidget*, parent));
			if(restart)
			{
				restart = false;
				LOGSMODEL::Instance().addProtocol("Повторный запуск отладчика.");
				debugFile(fileName, toastMsgParent, parent, deb, op, restart);
			}
			aet.setParam(AutoExecThread::REMOTE_ENGINE, false);
			ITCObject::Instance().setEvalParam(Evaluator::DIRECTIVE_SIGNAL, true);
			ITCObject::Instance().setEvalParam(Evaluator::DEBUG, false);
			QMetaObject::invokeMethod(parent, "showLogs", Q_ARG(bool, true));
		}
	}
	CATCH_EXCEPTION("AutoPage::debugFile()");
}

void AutoPage::finishChoiceDlg(QAbstractButton* btn)
{
	try
	{
		ITCObject::Instance().writeRes(btn->property("my_btn_role").toInt());
		(ITCObject::Instance().getEvalParam(Evaluator::DEBUG).toBool()) ? ITCObject::Instance().userReady() : SetEvent(ITCObject::Instance().inputDataEvent);
	}
	CATCH_EXCEPTION("AutoPage::finishChoiceDlg()");
}

void AutoPage::currentExecProcess(QString name)
{
	try
	{
		ui.addProcessToEPTree(name);
	}
	CATCH_EXCEPTION("AutoPage::currentExecProcess()");
}

void AutoPage::returnToPreviousEP()
{
	try
	{
		ui.returnToPreviousEP();
	}
	CATCH_EXCEPTION("AutoPage::returnToPreviousEP()");
}

void AutoPage::blockExe(bool blocked)
{
	cga->blockExeButtons(blocked);
}

void AutoPage::showLogs(bool show)
{
	ui.showLogs(show);
}