#include "autopage.h"
#include "../AppServer.h"
#include "../MKPA_state.h"
#include "../common_functions/instruments.h"

AutoPage::AutoPage(const ClientOptions* options, QWidget *parent) : mainWidget(parent), base_page(parent), 
	ui(this), op(options), ec_ind(0), executed(false), needRestart(false), isNormal(true), 
	confirm_msg(true), increment(0)
{
	ui.setUpDialog(options);
	connect(parent, SIGNAL(updateTree()), this, SLOT(updateTree()));
	connect(parent, SIGNAL(changeToastMsgParent(QWidget*)), this, SLOT(changeToastMsgParent(QWidget*)));

	w_list.push_back(WIDGETS_POS());
	control_group_auto* cga = new control_group_auto(this, options);
	connect(parent, SIGNAL(hotkeysChanged()), cga, SLOT(updateHotKeys()));

	Loki::Field<0>(w_list.back()) = cga;
	Loki::Field<1>(w_list.back()) = 1;

	connect(ui.getChosenSelectionModel(), SIGNAL(selectionChanged(QItemSelection,QItemSelection)), this, SLOT(setDebugStatus()));

	w_list.push_back(WIDGETS_POS());
	Loki::Field<0>(w_list.back()) = new Log_Widget(ui.getLogsList());
	Loki::Field<1>(w_list.back()) = 2;

	exe_timer = new QTimer(this);
	connect(exe_timer,	SIGNAL(timeout()), this, SLOT(executionFile()));

	update_timer = new QTimer(this);
	connect(update_timer, SIGNAL(timeout()), this, SLOT(updateCommandDelayTime()));

	connect(&ITCObject::Instance().getAutoExecThread(),	SIGNAL(execFinishAM(bool)),					  this,				SLOT(finishComExec(bool)));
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
	boost::shared_ptr<CProcess> cproc(new CProcess);
	cproc->name = name;
	cproc->path = path;
	cproc->time_delay = 0;
	processQueue.append(cproc);
}

void AutoPage::startExeProcess()
{
	emit debugStatusChanged(false);

	ui.disableProcessTimeDelay(ec_ind);

	ITCObject::Instance().setFilePath("");
	
	emit changeExeBtnStatus(true);
	update_timer->start(1000);
	exe_timer->start(processQueue.at(0)->time_delay);
}

void AutoPage::executionFile()
{
	exe_timer->stop();
	update_timer->stop();
	connect(&LOGSMODEL::Instance(), SIGNAL(protocolsLineAdded(QString)), this, SLOT(addLineToProtocolList(QString)));

	isNormal = true;
	CProcess prc = *processQueue.at(ec_ind).get();
	QString filePath = prc.path;
	if(ui.getChosenModelCount() > 0)
		ui.changeCommandstatus(ec_ind, true, prc.time_delay);
		
	ITCObject::Instance().setFilePath(filePath);

	QStringList errors = instruments::checkFile(filePath);
		
	if(!errors.isEmpty())
	{
		isNormal = false;

		LOGSMODEL::Instance().addProtocol("Невозможно выполнение файла " + filePath + "\nСинтаксические ошибки: ");
		foreach(QString err, errors)
			LOGSMODEL::Instance().addProtocol(filePath + " " + err);

		finishComExec(false);
	}
	else
		SetEvent(ITCObject::Instance().autoThreadExec);
}

void AutoPage::finishComExec(bool stopped)
{
	if(ITCObject::Instance().getFilePath() != "")
		makeAutoProtocolFile(ITCObject::Instance().getFilePath());
	
	if(processQueue.isEmpty())
		return ui.saveRecentList();
	
	int m = processQueue.count();
	if(ec_ind < m)
		ui.changeCommandstatus(ec_ind,false,processQueue[ec_ind]->time_delay);

	if(!executed)
		return ui.saveRecentList();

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
		//update_timer->stop();
		increment = 0;
		ui.enableChosenModel();
		executed = false;
		emit changeExeBtnStatus(false);
		ui.saveRecentList();
	}
}

void AutoPage::exe_btn_clicked()
{	
	ITCObject::Instance().getAutoExecThread().setDebug(false);
	executed = !executed;
	QList<int> checked_rows;
	ec_ind = getCurrentCommandIndex(checked_rows);

	if(!executed)
	{
		ITCObject::Instance().getAutoExecThread().getEngine()->abortEvaluation();
		if(ui.inputDialog()->isVisible())
			ui.interruptInputDialog();

		exe_timer->stop();
		update_timer->stop();
		LOGSMODEL::Instance().addProtocol("Исполнение ИОК было прервано.");
		exeTimeChanged(ec_ind);
		ui.setProcessEnable(ec_ind);
		emit changeExeBtnStatus(false);
		return;
	}

	if(op->get(ClientOptions::GR_CONFIRM_MSG).toBool() && !instruments::showAdvanceMsg(MKPASTATE::Instance().isTested(), confirm_msg, "Вы уверены что хотите запустить ИОК?"))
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

			for(int i = 0; i < ec_ind;++i)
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
			ec_ind = 0;
			increment = 0;
			add_btn_clicked();
			update_timer->start(1000);
			startExeProcess();
		}
		else
		{
			executed = false;
			QMessageBox msg(QMessageBox::Critical,"Ошибка исполнения!","ИОК не задано!");
			msg.setFont(instruments::firstFont());
			msg.exec();
		}
	}
}

void AutoPage::add_btn_clicked()
{
	QStringList proc_list = ui.addProcessToQueue();
	for(int i = 0, end = proc_list.count(); i < end; i+=2)
		makeProcess(proc_list[i],proc_list[i+1]);
}

void AutoPage::del_btn_clicked()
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

void AutoPage::clear_btn_clicked()
{
	if(ui.getChosenModelCount() == 0)
		return;

	if(instruments::showSimpleMsg("Внимание","Вы уверены что хотите очистить очередь?"))
	{
		exe_timer->stop();
		update_timer->stop();
		increment = 0;
		ui.clearChosenModel();
		processQueue.clear();
		emit debugStatusChanged(false);

		if(executed)
		{
			ITCObject::Instance().getAutoExecThread().stopEvaluate();
			executed = false;
			emit changeExeBtnStatus(false);
		}
	}
}
void AutoPage::addLogWindowToDebugger(QScriptEngineDebugger* _debugger, const ClientOptions* options)
{
	if(_debugger)
	{
		QMainWindow* win = _debugger->standardWindow();
		win->setFont(instruments::firstFont());
		QWidget* main_widg = new QWidget();
		QHBoxLayout* h_layout = new QHBoxLayout(main_widg);

		QDockWidget *log_window = new QDockWidget(win);
		log_window->setWindowTitle(tr("Журнал и протокол"));
		LogView* log_w = new LogView(options);
		h_layout->addWidget(new LogWindow(log_w));
		Log_Widget* log_widg = new Log_Widget(log_w);
		log_widg->setFixedWidth(300);
		h_layout->addWidget(log_widg);
		log_window->setWidget(main_widg);
		win->addDockWidget(Qt::TopDockWidgetArea, log_window);
	}
}
void AutoPage::debug_btn_clicked()
{
	emit chgQueueOptionsButtonsStatus(false);
	if(!MKPASTATE::Instance().isTested())
		return (void)QMessageBox::critical(0, "Ошибка", "МКПА не протестировано. Выполнение директив запрещено. Протестируйте МКПА.", QMessageBox::Ok);

	QList<int> int_list = ui.getIndexFocusCommandFromChosenModel();
	
	if(int_list.count() > 0)
	{

		qStableSort(int_list.begin(), int_list.end());

		foreach(auto i, int_list)
		{
			QScriptEngineDebugger deb;
			addLogWindowToDebugger(&deb, op);
			connect(&deb, SIGNAL(editor(QString)), this, SLOT(debuggerFileToEditor(QString)));
			QString fileName = processQueue[i]->path;
			debugFile(fileName, mainWidget, this, deb, op, needRestart);
			makeAutoProtocolFile(fileName);
		}
	}

	ITCObject::Instance().getAutoExecThread().setDebug(false);
	emit chgQueueOptionsButtonsStatus(true);
}

/*void AutoPage::debugFile(QString fileName)
{
	if(fileName.isEmpty())
		return;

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
	QScriptEngineDebugger deb;
			
	deb.attachTo(&eng);
	deb.action(QScriptEngineDebugger::InterruptAction)->trigger();
	addLogWindowToDebugger(&deb, op);
	
	parentForToastMsg = deb.standardWindow();

	connect(&deb,					SIGNAL(restart()),				 this,										 SLOT(restartDebugger()));
	connect(&deb,					SIGNAL(editor(QString)),		 this,										 SLOT(debuggerFileToEditor(QString)));
	connect(&ITCObject::Instance(),	SIGNAL(setDebuggerBlock(bool)),	 &deb,										 SIGNAL(block(bool)));
	connect(&deb,					SIGNAL(closeStdWindow(QString)), &LOGSMODEL::Instance(),					 SLOT(addProtocol(QString)));
	connect(&deb,					SIGNAL(disableExceptionMsg()),	 &ITCObject::Instance().getAutoExecThread(), SLOT(disableExceptionMsg()));

	ITCObject::Instance().setFilePath(fileName);
	ITCObject::Instance().getAutoExecThread().setEngine(&eng);

	connect(&LOGSMODEL::Instance(), SIGNAL(protocolsLineAdded(QString)), this, SLOT(addLineToProtocolList(QString)));

	ITCObject::Instance().getAutoExecThread().evaluateFile(fileName, &eng, true);
			
	deb.detach();
	parentForToastMsg = this;

	makeAutoProtocolFile(fileName);
	if(needRestart)
	{
		needRestart = false;
		LOGSMODEL::Instance().addProtocol("Повторный запуск отладчика.");
		debugFile(fileName);
	}
}*/

void AutoPage::restartDebugger()
{
	needRestart = true;
}

void AutoPage::check_btn_clicked()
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
		QMetaObject::invokeMethod(mainWidget, "toPage",		 Qt::QueuedConnection, Q_ARG(int, confdlg_ui::EDITOR_PAGE));
	}
	else
	{
		QMessageBox msg(QMessageBox::Information,"Проверка на ошибки","Синтаксических ошибок не обнаружено!");
		msg.setFont(instruments::firstFont());
		msg.exec();
	}
}
void AutoPage::debuggerFileToEditor(const QString& fileName)
{
	LOGSMODEL::Instance().addProtocol("Переход из отладчика в редактор.");
	QVariantMap filesWithErrors;
	//QStringList errors = instruments::checkFile(fileName);
	filesWithErrors.insert(fileName, QStringList()/*errors*/);
	QMetaObject::invokeMethod(mainWidget, "filesToEditor", Qt::QueuedConnection, Q_ARG(QVariantMap, filesWithErrors));
	QMetaObject::invokeMethod(mainWidget, "toPage",		 Qt::QueuedConnection, Q_ARG(int, confdlg_ui::EDITOR_PAGE));
}
void AutoPage::setDebugStatus()
{
	executed ? emit debugStatusChanged(false) : emit debugStatusChanged(ui.getChosenSelectionModel()->selectedIndexes().count()!=0);
}
void AutoPage::addLineToProtocolList(QString line)
{
	if(line.contains("Ошибка") || line.contains("НЕ НОРМА") || line.contains("Нет доступа к серверу"))
		isNormal = false;
	dataListForProtocol.append(line);
}
void AutoPage::makeAutoProtocolFile(const QString& processPath)
{
	disconnect(&LOGSMODEL::Instance(), SIGNAL(protocolsLineAdded(QString)), this, SLOT(addLineToProtocolList(QString)));

	QString proc_start_dt = instruments::getCurDT();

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
	QString tmp_str = QString("%1_%2").arg(proc_start_dt).arg(prot_res);
	/////////////////////////////////////////////////////////////////////////////////////////////////

	//Запись в данных протокола в файл//////////////////////////////////////////////////////////////
	int n = proc_dir.entryList(QStringList() << QString("%1_%2*.log").arg(proc->name).arg(tmp_str), QDir::NoDotAndDotDot|QDir::Files).count();
	if(n != 0)
		tmp_str += QString("(%1)").arg(n);
	
	QString f_name = QString("%1_%2.log").arg(proc->name).arg(tmp_str);

	QFile file(QString("%1/%2").arg(protocolsPath).arg(f_name));

	file.open(QIODevice::WriteOnly | QIODevice::Text);

	while(dataListForProtocol.count() > 0)
		file.write("\n" + dataListForProtocol.takeFirst().toUtf8());

	file.close();
	/////////////////////////////////////////////////////////////////////////////////////////////////
	ui.addProtocolToTree(processPath,proc_start_dt,prot_res); 
	
	makeInputQueryToDB(proc_start_dt, f_name, proc->internalPath);	//Сборка строки запроса в БД для добавления данных.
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
	update_timer->stop();
	ui.serverErrorDialogInAutoMode(error);
	update_timer->start();
}

void AutoPage::updateCommandDelayTime()
{
	int m = processQueue.count();
	((m > 0) && (ec_ind < m)) ? ui.updateTime(ec_ind) : update_timer->stop();
}

void AutoPage::exeTimeChanged(int row)
{	
	processQueue[row]->time_delay = QTime(0,0,0,0).msecsTo(ui.getTimeDelay(row));
}

void AutoPage::shiftCommands(int old_ind, int new_ind)
{
	processQueue.insert(new_ind,processQueue[old_ind]);
	
	if(new_ind < old_ind)
		++old_ind;

	processQueue.removeAt(old_ind);
}

int AutoPage::getCurrentCommandIndex(QList<int>& ind_list)
{
	ind_list = ui.getCheckedRows();
	return (ind_list.count() > increment) ? ind_list[increment] : -1;
}

void AutoPage::makeChoiceDlg(QString text, QStringList vals)
{
	QMessageBox msg(QMessageBox::Information,"Выберите значение",text);
	msg.setFont(instruments::firstFont());
	for(QStringList::const_iterator begin(vals.begin()), itr(begin), end(vals.end()); itr != end; ++itr)
	{
		QPushButton* btn = new QPushButton(*itr);
		btn->setProperty("my_btn_role", itr - begin);
		msg.addButton(btn,QMessageBox::AcceptRole);
	}
	msg.exec();
	ITCObject::Instance().writeRes(msg.clickedButton()->property("my_btn_role").toInt());
	(ITCObject::Instance().getAutoExecThread().isDebug()) ? ITCObject::Instance().getAutoExecThread().userDialogClosed() : SetEvent(ITCObject::Instance().inputDataEvent);
}
void AutoPage::debugFile(const QString& fileName, QWidget* toastMsgParent, QWidget* parent, QScriptEngineDebugger& deb, const ClientOptions* op, bool& restart)
{
	if(fileName.isEmpty())
		return;

	ITCObject::Instance().getAutoExecThread().setDebug(true);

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
	QMetaObject::invokeMethod(toastMsgParent, "changeToastMsgParent", Qt::DirectConnection, Q_ARG(QWidget*, deb.standardWindow()));
	connect(&deb, SIGNAL(restart()), parent, SLOT(restartDebugger()));
	connect(&deb, SIGNAL(closeStdWindow(QString)), &LOGSMODEL::Instance(), SLOT(addProtocol(QString)));
	connect(&deb, SIGNAL(disableExceptionMsg()), &ITCObject::Instance().getAutoExecThread(), SLOT(disableExceptionMsg()));
	connect(&ITCObject::Instance(),	SIGNAL(setDebuggerBlock(bool)),	 &deb, SIGNAL(block(bool)));

	ITCObject::Instance().setFilePath(fileName);
	ITCObject::Instance().getAutoExecThread().setEngine(&eng);


	ITCObject::Instance().getAutoExecThread().evaluateFile(fileName, &eng, true);
			
	deb.detach();
	QMetaObject::invokeMethod(toastMsgParent, "changeToastMsgParent", Qt::DirectConnection, Q_ARG(QWidget*, parent));
	if(restart)
	{
		restart = false;
		LOGSMODEL::Instance().addProtocol("Повторный запуск отладчика.");
		debugFile(fileName, toastMsgParent, parent, deb, op, restart);
	}
}

