#include "EditorPage_ui.h"
#include "../logs/logs_model.h"
#include "../additional_thread/itc_object.h"

EditorPage_ui::EditorPage_ui(QWidget* host) 
	: host_widget(host), cur_editor(-1), previous_exec_state(false), previous_stop_state(false), block_exe(false)
{
}

EditorPage_ui::~EditorPage_ui()
{
	delete error_model;
	//delete lexer_cpp;
	delete lexer_javascript;
}

void EditorPage_ui::setUpDialog(const ClientOptions* options)
{
	op = options;
    host_widget->setFont(instruments::mainFont());
	
	find_replace_w = new FindReplaceWidget(host_widget);

	QVBoxLayout* v_layout = new QVBoxLayout(host_widget);
	
	errorList = new QListView();
	errorList->setFont(instruments::mainFont());
	errorList->setMinimumHeight(100);
	error_model = new QStandardItemModel();
	errorList->setModel(error_model);

	QGroupBox* gb = new QGroupBox();
	QVBoxLayout* gb_lay = new QVBoxLayout(gb);
	gb_lay->setSpacing(0);
	gb_lay->setMargin(0);
	gb_lay->addWidget(errorList);

	tbr = new QTabBar;
	tbr->addTab("Список ошибок");
	tbr->addTab("Окно сообщений");

	tab_widget = new QTabWidget;
    tab_widget->setTabsClosable(true);
	
	QWidget	*centralWidget = new QWidget();
    QVBoxLayout* v_lay = new QVBoxLayout(centralWidget);
	v_lay->setMargin(0);
   	v_lay->addWidget(tab_widget);
	v_lay->addWidget(tbr, 0, Qt::AlignLeft | Qt::AlignBottom);

	main = new QMainWindow;
    main->setCentralWidget(centralWidget);
	
	error_dock = new QDockWidget(main);
	error_dock->setAllowedAreas(Qt::BottomDockWidgetArea);
	error_dock->setFeatures(QDockWidget::NoDockWidgetFeatures);
	error_dock->setWidget(gb);
	error_dock->setTitleBarWidget(new QWidget());
	error_dock->titleBarWidget()->close();

	QWidget* log_main_widg = new QWidget();
	
	log_w = new LogWindow(options);
	log_w->setShortcutContext(Qt::WidgetShortcut);

	Log_Widget* l_widget =  new Log_Widget();
	log_w->makeInteraction(l_widget);

	QHBoxLayout* h_layout = new QHBoxLayout(log_main_widg);
	h_layout->addWidget(log_w);
	h_layout->addWidget(l_widget, 0, Qt::AlignRight);

	log_dock = new MyDockWidget(log_main_widg);
	log_dock->setTitleBarWidget(new QWidget());
	log_dock->titleBarWidget()->close();

	main->addDockWidget(Qt::BottomDockWidgetArea, error_dock);
	main->addDockWidget(Qt::BottomDockWidgetArea, log_dock);

	log_dock->hide();


	v_layout->addWidget(main);

	/*lexer_cpp = new QsciLexerCPP;
    lexer_cpp->setFoldComments(true);*/
    lexer_javascript = new QsciLexerJavaScript;
    lexer_javascript->setFoldComments(true);
	lexer_javascript->setFont(instruments::editorFont());
    //api_cpp = new QsciAPIs(lexer_cpp);
    api_javascript = new QsciAPIs(lexer_javascript);
    load_java_api();
    lexer_javascript->setAPIs(api_javascript);
    //lexer_cpp->setAPIs(api_cpp);

	createActions();
    createMenus();
    createToolBars();
    createStatusBar();
	new QShortcut(QKeySequence("Ctrl+Tab"), host_widget, SLOT(changeTab()), 0, Qt::WidgetShortcut);

	QObject::connect(host_widget->parent(), SIGNAL(hotkeysChanged()), log_w,  SLOT(updateHotKeys()));
	QObject::connect(errorList,	 SIGNAL(clicked(QModelIndex)),	 host_widget, SLOT(errorListItemClick(QModelIndex)));
	QObject::connect(tab_widget, SIGNAL(currentChanged(int)),	 host_widget, SLOT(tabChanged(int)));
    QObject::connect(tab_widget, SIGNAL(tabCloseRequested(int)), host_widget, SLOT(closeTab(int)));

	QObject::connect(newAct,	 SIGNAL(triggered()), host_widget, SLOT(newFile()));
	QObject::connect(openAct,	 SIGNAL(triggered()), host_widget, SLOT(open()));
	QObject::connect(closeAct,	 SIGNAL(triggered()), host_widget, SLOT(actionCloseTab()));
	QObject::connect(saveAct,	 SIGNAL(triggered()), host_widget, SLOT(save()));
	QObject::connect(saveAsAct,  SIGNAL(triggered()), host_widget, SLOT(saveAs()));
	QObject::connect(pasteAct,	 SIGNAL(triggered()), host_widget, SLOT(paste()));
    QObject::connect(copyAct,	 SIGNAL(triggered()), host_widget, SLOT(copy()));
    QObject::connect(cutAct,	 SIGNAL(triggered()), host_widget, SLOT(cut()));
	QObject::connect(checkAct,	 SIGNAL(triggered()), host_widget, SLOT(check()));
	QObject::connect(execAct,	 SIGNAL(triggered()), host_widget, SLOT(execute()));
	QObject::connect(debugAct,	 SIGNAL(triggered()), host_widget, SLOT(debug()));
	QObject::connect(stopAct,	 SIGNAL(triggered()), host_widget, SLOT(stop()));
	QObject::connect(findAct,	 SIGNAL(triggered()), host_widget, SLOT(showFindReplaceWidget()));
	QObject::connect(printAct,	 SIGNAL(triggered()), host_widget, SLOT(print()));
	QObject::connect(wordwrapAct, SIGNAL(triggered(bool)), host_widget, SLOT(updateWordWrap(bool)));

	QObject::connect(find_replace_w->getSearchBtn(),	 SIGNAL(clicked()), host_widget, SLOT(findText()));
	QObject::connect(find_replace_w->getReplaceBtn(),	 SIGNAL(clicked()), host_widget, SLOT(replaceText()));
	QObject::connect(find_replace_w->getReplaceAllBtn(), SIGNAL(clicked()), host_widget, SLOT(replaceAll()));

	QObject::connect(tbr, SIGNAL(currentChanged(int)), host_widget, SLOT(changeLogTB(int)));
	QObject::connect(ITCObject::Instance().getAutoExecThread().getEvaluator(), SIGNAL(finishEditorExec()), host_widget, SLOT(finishExec()));
}


void EditorPage_ui::documentWasModified()
{
	Trace T("EditorPage_ui::documentWasModified");
    //setWindowModified(textEditors[cur_editor]->isModified());
	try
	{
		if(cur_editor != -1)
			tab_widget->setTabText(cur_editor, formDisplayFile(show_filenames[cur_editor]));
	}
	CATCH_EXCEPTION("EditorPage_ui::documentWasModified()");
}

void EditorPage_ui::createActions()
{
	Trace T("EditorPage_ui::createActions");
    newAct = new QAction(QIcon(":/images/new.png"), "Новый", main);
    newAct->setShortcut(QString("Ctrl+N"));
    newAct->setStatusTip("Создать новый файл");

    openAct = new QAction(QIcon(":/images/open.png"), "Открыть...", main);
    openAct->setShortcut(QString("Ctrl+O"));
    openAct->setStatusTip("Oткрыть существующий файл");

    closeAct = new QAction("Закрыть", main);
    closeAct->setShortcut(QString("Ctrl+W"));
    closeAct->setStatusTip("Закрыть текущий файл");

    saveAct = new QAction(QIcon(":/images/save.png"), "Сохранить", main);
    saveAct->setShortcut(QString("Ctrl+S"));
    saveAct->setStatusTip("Сохранить файл на диске");

    saveAsAct = new QAction("Сохранить как...", main);
    saveAsAct->setStatusTip("Сохранить файл под другим именем");

    cutAct = new QAction(QIcon(":/images/cut.png"), "Вырезать", main);
    cutAct->setShortcut(QString("Ctrl+X"));
    cutAct->setStatusTip("Вырезать выделеннный текст в буфер");

    copyAct = new QAction(QIcon(":/images/copy.png"), "Копировать", main);
    copyAct->setShortcut(QString("Ctrl+C"));
    copyAct->setStatusTip("Скопировать выделеннный текст в буфер");

    pasteAct = new QAction(QIcon(":/images/paste.png"), "Вставить", main);
    pasteAct->setShortcut(QString("Ctrl+V"));
    pasteAct->setStatusTip("Вставить содержимое буфера в текущее выделение");
	
	checkAct = new QAction(QIcon(":/images/check.png"), "Проверка", main);
	checkAct->setShortcut(QString("Ctrl+H"));
	checkAct->setStatusTip("Проверить содержимое текущего файла на ошибки");

    findAct = new QAction(QIcon(":/images/find.png"), "Поиск(F3)", main);
    findAct->setShortcut(QString("Ctrl+F"));
    findAct->setStatusTip("Поиск в файле");

	execAct = new QAction(QIcon(":/images/execute.png"), "Выполнить(Ctrl+E)", main);
    execAct->setShortcut(QString("Ctrl+E"));
    execAct->setStatusTip("Исполнение файла");

	debugAct = new QAction(QIcon(":/images/debug.png"), "Отладить(Ctrl+D)", main);
    debugAct->setShortcut(QString("Ctrl+D"));
    debugAct->setStatusTip("Исполнение файла");

	stopAct = new QAction(QIcon(":/images/stop.png"), "Прервать(Shift+F5)", main);
    stopAct->setShortcut(QString("Shift+F5"));
    stopAct->setStatusTip("Прервать исполнение");
	
	printAct = new QAction(QIcon(":/images/print.png"), "Печать(Ctrl+P)", main);
    printAct->setShortcut(QString("Ctrl+P"));
    printAct->setStatusTip("Печать файла");
	
	undefAct = new QAction("Необъявленные переменные", main);
	undefAct->setCheckable(true);

	unusedAct = new QAction("Неиспользуемые переменные", main);
	unusedAct->setCheckable(true);

	wordwrapAct = new QAction("Перенос слов", main);
	wordwrapAct->setCheckable(true);
	wordwrapAct->setChecked(true);
	disableActs();
}

void EditorPage_ui::availableExec(bool available)
{
	Trace T(QString("EditorPage_ui::availableExec available %1").arg(available).toStdString());
	auto eng = ITCObject::Instance().getEngine();
	ExecParams::threadMode mode = ITCObject::Instance().getCurrentThreadMode();
	bool need_start = (mode != ExecParams::DM) ? false : !(eng && eng->isEvaluating());
	block_exe = !available;
	if(mode != ExecParams::ED)
	{
		if(tbr->count())
		{
			execAct->setEnabled(available);
			debugAct->setEnabled(available);
			stopAct->setEnabled(!available);
		}
		else
		{
			execAct->setEnabled(!available);
			debugAct->setEnabled(!available);
			stopAct->setEnabled(!available);
		}
	}
	else
	{
		execAct->setEnabled(need_start);
		debugAct->setEnabled(need_start);
		stopAct->setEnabled((block_exe) ? available : !need_start);
	}
}

void EditorPage_ui::disableActs()
{
	try
	{
		Trace T("EditorPage_ui::disableActs");
		cutAct->setEnabled(false);
		copyAct->setEnabled(false);
		closeAct->setEnabled(false);
		saveAct->setEnabled(false);
		saveAsAct->setEnabled(false);
		pasteAct->setEnabled(false);
		checkAct->setEnabled(false);
		findAct->setEnabled(false);
		execAct->setEnabled(false);
		debugAct->setEnabled(false);
		stopAct->setEnabled(false);
		printAct->setEnabled(false);

		previous_exec_state = false;
		previous_stop_state = false;
	}
	CATCH_EXCEPTION("EditorPage_ui::disableActs()");
}

void EditorPage_ui::createMenus()
{
	try
	{
		Trace T("EditorPage_ui::createMenus");
		fileMenu = main->menuBar()->addMenu("Файл");
		fileMenu->addAction(newAct);
		fileMenu->addAction(openAct);
		fileMenu->addAction(printAct);
		fileMenu->addAction(saveAct);
		fileMenu->addAction(saveAsAct);
		fileMenu->addAction(closeAct);
		fileMenu->addAction(execAct);
		fileMenu->addAction(debugAct);
		fileMenu->addAction(stopAct);
		fileMenu->setFont(instruments::mainFont());
		main->menuBar()->setFont(instruments::mainFont());
		editMenu = main->menuBar()->addMenu("Правка");
		editMenu->addAction(cutAct);
		editMenu->addAction(copyAct);
		editMenu->addAction(pasteAct);
		editMenu->addAction(findAct);
		editMenu->setFont(instruments::mainFont());
		viewMenu = main->menuBar()->addMenu("Вид");
		viewMenu->addAction(wordwrapAct);
		viewMenu->setFont(instruments::mainFont());
		QMenu* extraMenu = editMenu->addMenu(QIcon(":/images/check.png"), "Проверка");
		extraMenu->addAction(checkAct);
		extraMenu->addAction(undefAct);
		extraMenu->addAction(unusedAct);
		extraMenu->setFont(instruments::mainFont());
	
	}
	CATCH_EXCEPTION("EditorPage_ui::createMenus()");
}

void EditorPage_ui::createToolBars()
{
	try
	{
		Trace T("EditorPage_ui::createToolBars");
		fileToolBar = main->addToolBar("Файл");
		fileToolBar->addAction(newAct);
		fileToolBar->addAction(openAct);
		fileToolBar->addAction(printAct);
		fileToolBar->addAction(saveAct);
		fileToolBar->addAction(execAct);
		fileToolBar->addAction(debugAct);
		fileToolBar->addAction(stopAct);
		fileToolBar->setFont(instruments::mainFont());
	
		editToolBar = main->addToolBar("Правка");
		editToolBar->addAction(cutAct);
		editToolBar->addAction(copyAct);
		editToolBar->addAction(pasteAct);
		editToolBar->addAction(checkAct);
		editToolBar->addAction(findAct);
		
	}
	CATCH_EXCEPTION("EditorPage_ui::createToolBars()");
}

void EditorPage_ui::createStatusBar()
{
	try
	{
		main->statusBar()->showMessage("Готово");
	}
	CATCH_EXCEPTION("EditorPage_ui::createStatusBar()");
}

bool EditorPage_ui::maybeSave()
{
	try
	{
		Trace T("EditorPage_ui::maybeSave");
		if (textEditors[cur_editor]->isModified()) 
		{
			QMessageBox msg(QMessageBox::Question, "Редактор", 
				QString("Документ %1 был модифицирован.\n Хотите сохранить изменения?").arg(show_filenames[cur_editor]));

			QPushButton* acceptButton = msg.addButton("Да",QMessageBox::YesRole);
			msg.addButton("Нет",QMessageBox::NoRole);
			QPushButton* cancelButton = msg.addButton("Отмена",QMessageBox::RejectRole);
			msg.setFont(instruments::mainFont());
			msg.exec();

			if (msg.clickedButton() == acceptButton)
				return save();

			else if (msg.clickedButton() == cancelButton)
				return false;
		}
	}
	CATCH_EXCEPTION("EditorPage_ui::maybeSave()");
	return true;
}

void EditorPage_ui::loadFile(QFile* file)
{
	try
	{
		Trace T(QString("EditorPage_ui::loadFile filename %1").arg(file->fileName()).toStdString());
		if(filenames.contains(file->fileName(),Qt::CaseInsensitive))
		{
			for(int i = 0, end = filenames.count(); i < end; ++i)
			{
				if(!file->fileName().compare(filenames[i], Qt::CaseInsensitive))
				{
					cur_editor = i;
					break;
				}
			}
			if (instruments::showSimpleMsg("Предупреждение","Данный файл "+strippedName(file->fileName())+" уже открыт. Хотите переоткрыть его?") && maybeSave())
			{
				textEditors.erase(textEditors.begin() + cur_editor);
				filenames.erase(filenames.begin() + cur_editor);
				show_filenames.erase(show_filenames.begin() + cur_editor);
				tab_widget->removeTab(cur_editor);
			}
			else
				return;
		}
		create_editor();

		QFileInfo f_info(*file);
		/*if ((f_info.suffix() == QString("cpp")) || (f_info.suffix() == QString("c")) || (f_info.suffix() == QString("hpp"))||(f_info.suffix() == QString("h")))
    		textEditors[cur_editor]->setLexer(lexer_cpp);*/

		if (f_info.suffix() == QString("js"))
    		textEditors[cur_editor]->setLexer(lexer_javascript);

		QTextStream in(file);
		in.setCodec("utf-8");
		QApplication::setOverrideCursor(Qt::WaitCursor);
		setCurrentFile(file->fileName());
		textEditors[cur_editor]->setText(in.readAll());
		QApplication::restoreOverrideCursor();
		textEditors[cur_editor]->setModified(false);
		//setWindowModified(false);
		tab_widget->addTab(textEditors[cur_editor], formDisplayFile(show_filenames[cur_editor]));
		tab_widget->setTabToolTip(cur_editor,file->fileName());
		tab_widget->setCurrentIndex(cur_editor);

		main->statusBar()->showMessage(QString("Файл %1 загружен").arg(file->fileName()), 2000);
		//api_javascript->savePrepared("prerpared.api");
	}
	CATCH_EXCEPTION("EditorPage_ui::loadFile()");
}

bool EditorPage_ui::saveFile(const QString &fileName)
{
	try
	{
		Trace T(QString("EditorPage_ui::saveFile filename %1").arg(fileName).toStdString());
		QFile file(fileName);
		bool res = file.open(QFile::WriteOnly);
		if (!res) 
			QMessageBox::warning(host_widget, "Редактор", QString("Не удалось записать в файл %1:\n%2.").arg(fileName).arg(file.errorString()));
		else
		{
			QTextStream out(&file);
			out.setCodec("utf-8");
			QApplication::setOverrideCursor(Qt::WaitCursor);
			out << textEditors[cur_editor]->text();
			QApplication::restoreOverrideCursor();

			setCurrentFile(fileName);

			textEditors[cur_editor]->setModified(false);
			tab_widget->setTabText(cur_editor, formDisplayFile(show_filenames[cur_editor]));
			main->statusBar()->showMessage("Файл сохранен", 2000);
		}
		return res;
	}
	CATCH_EXCEPTION("EditorPage_ui::saveFile()");
	return false;
}

void EditorPage_ui::setCurrentFile(const QString &fileName)
{
	try
	{
		Trace T(QString("EditorPage_ui::setCurrentFile fileName %1").arg(fileName).toStdString());
		filenames[cur_editor] = fileName;
		if (filenames[cur_editor].isEmpty())
			show_filenames[cur_editor] = "untitled.js";
		else
			show_filenames[cur_editor] = strippedName(filenames[cur_editor]);
		tab_widget->setTabText(cur_editor, formDisplayFile(show_filenames[cur_editor]));
	}
	CATCH_EXCEPTION("EditorPage_ui::saveFile()");
}

QString EditorPage_ui::strippedName(const QString &fullFileName)
{
    return QFileInfo(fullFileName).fileName();
}

void EditorPage_ui::load_java_api()
{
	try
	{
		Trace T("EditorPage_ui::load_java_api");
		QFileInfo tmp_file_info(QCoreApplication::applicationDirPath()+"/prepared.api");
		if (tmp_file_info.exists())
			api_javascript->loadPrepared(QCoreApplication::applicationDirPath()+"/prepared.api");
		else
		{
			QDir _dir(QCoreApplication::applicationDirPath()+"/operators");
			QStringList _files = _dir.entryList(QStringList("*.js"), QDir::NoDotAndDotDot|QDir::Files);
			QString tmp_str2 = "function ";
			for (int i = 0; i< _files.size(); i++)
			{
				QFile file(_dir.filePath(_files[i]));
				file.open(QIODevice::ReadOnly);
				QTextStream in(&file);
				in.setCodec("utf-8");
				while(!in.atEnd())
				{
					QString tmp_str = in.readLine();
					if (tmp_str.contains(tmp_str2))
						api_javascript->add(tmp_str.remove(0, tmp_str.indexOf("f")+tmp_str2.size()));
				}
			}
			api_javascript->prepare();
		}
	}
	CATCH_EXCEPTION("EditorPage_ui::load_java_api()");
}

void EditorPage_ui::create_editor()
{
	try
	{
		Trace T("EditorPage_ui::create_editor");
		QsciScintilla *tmp_editor = new QsciScintilla;
		tmp_editor->setUtf8(true);
		tmp_editor->setFolding(QsciScintilla::BoxedTreeFoldStyle);
		tmp_editor->setBackspaceUnindents(true);
		tmp_editor->setTabIndents(true);
		tmp_editor->setAutoIndent(true);
		tmp_editor->setIndentationGuides(true);
		tmp_editor->setIndentationsUseTabs(true);
		tmp_editor->setBraceMatching(QsciScintilla::SloppyBraceMatch);
		tmp_editor->setAutoCompletionShowSingle(true);
		tmp_editor->setBackspaceUnindents(true);
		tmp_editor->setAutoCompletionFillupsEnabled(true);
		//tmp_editor->setAutoCompletionFillups(">");
		//tmp_editor->setAutoCompletionThreshold(1);
		tmp_editor->setMarginType(1, QsciScintilla::NumberMargin);
		tmp_editor->setMarginWidth(1, "000000");
		tmp_editor->setMarginType(2, QsciScintilla::SymbolMargin);
		tmp_editor->setWrapMode(QsciScintilla::WrapWord);
		tmp_editor->setEdgeMode(QsciScintilla::EdgeLine);
		tmp_editor->setCaretLineVisible(true);


		textEditors.push_back(tmp_editor);
		filenames.push_back(QString());
		show_filenames.push_back(QString());
		cur_editor = textEditors.size()-1;
	
		printAct->setEnabled(true);
		saveAsAct->setEnabled(true);
		saveAct->setEnabled(true);
		pasteAct->setEnabled(true);
		closeAct->setEnabled(true);
		checkAct->setEnabled(true);
		findAct->setEnabled(true);

		if(!block_exe)
		{
			execAct->setEnabled(true);
			debugAct->setEnabled(true);
		}
	}
	CATCH_EXCEPTION("EditorPage_ui::create_editor()");
}

QString EditorPage_ui::formDisplayFile(const QString &fileName)
{
	try
	{
		Trace T(QString("EditorPage_ui::formDisplayFile fileName %1").arg(fileName).toStdString());
   		return textEditors[cur_editor]->isModified() ? "*"+ fileName : fileName;
	}
	CATCH_EXCEPTION("EditorPage_ui::formDisplayFile()");
	return "";
}

void EditorPage_ui::newFile()
{
	try
	{
		Trace T("EditorPage_ui::newFile");
		create_editor();
		setCurrentFile("");
		textEditors[cur_editor]->setLexer(lexer_javascript);
		textEditors[cur_editor]->setModified(false);
		filenames.push_back(filenames[cur_editor]);
		show_filenames.push_back(show_filenames[cur_editor]);
		tab_widget->addTab(textEditors[cur_editor], formDisplayFile(show_filenames[cur_editor]));
		tab_widget->setCurrentIndex(cur_editor);
	}
	CATCH_EXCEPTION("EditorPage_ui::newFile()");
}

bool EditorPage_ui::closeTab(int index)
{	
	try
	{
		Trace T(QString("EditorPage_ui::closeTab index %1").arg(index).toStdString());
		int tmp_index = cur_editor;
		if(index >= 0)
			cur_editor = index;
		bool res = maybeSave();
		if (res)
		{
			textEditors.erase(textEditors.begin()+cur_editor);
			filenames.erase(filenames.begin()+cur_editor);
			show_filenames.erase(show_filenames.begin()+cur_editor);
			tab_widget->removeTab(cur_editor);
		}
		if (tmp_index>cur_editor)
			--tmp_index;
		cur_editor = tmp_index;

		if (!textEditors.count())
			disableActs();

		return res;
	}
	CATCH_EXCEPTION("EditorPage_ui::closeTab()");
	return false;
}

bool EditorPage_ui::save()
{
	try
	{
		Trace T("EditorPage_ui::save");
		return (filenames[cur_editor].isEmpty()) ? saveAs() : saveFile(filenames[cur_editor]);
	}
	CATCH_EXCEPTION("EditorPage_ui::save()");
	return false;
}

bool EditorPage_ui::saveAs()
{
	try
	{
		Trace T("EditorPage_ui::saveAs");
		QString fileName = QFileDialog::getSaveFileName(host_widget, 
														"Сохранение файла", 
														instruments::fullPath(op->get(ClientOptions::PROCESSES).toString()), 
														"Файлы ИОК(*.js);;Все файлы(*.*)");
		if (!fileName.isEmpty())
		{
			filenames[cur_editor] = strippedName(fileName);
			show_filenames[cur_editor] = strippedName(fileName);
			return saveFile(fileName);
		}
	}
	CATCH_EXCEPTION("EditorPage_ui::saveAs()");
	return false;
}

void EditorPage_ui::makeErrorList()
{
	try
	{
		Trace T("EditorPage_ui::makeErrorList");
		error_model->clear();
		if(cur_editor < 0 || !strMap.count())
		{
			strMap.clear();
			return;
		}

		if(!strMap.contains(filenames[cur_editor]))
			return;
		QStringList errors = strMap.value(filenames[cur_editor]);
		if(errors.count())
		{
			foreach(QString error, errors)
			{
				QStandardItem* stdItem = new QStandardItem(error);
				stdItem->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
				error_model->appendRow(stdItem);
			}
		}
		else
			error_model->appendRow(new QStandardItem("Синтаксических ошибок не обнаружено!"));
	}
	CATCH_EXCEPTION("EditorPage_ui::makeErrorList()");
}

void EditorPage_ui::tabChanged(int index)
{
	Trace T(QString("EditorPage_ui::tabChanged index %1").arg(index).toStdString());
	cur_editor = index;
	makeErrorList();
	
}

void EditorPage_ui::setCursorErrorLine(int line, int column)
{
	try
	{
		Trace T(QString("EditorPage_ui::setCursorErrorLine line %1 column %2").arg(line).arg(column).toStdString());
		getCurrentTextEditor()->setFocus(Qt::MouseFocusReason);
		getCurrentTextEditor()->setCursorPosition(line - 1, column);
	}
	CATCH_EXCEPTION("EditorPage_ui::setCursorErrorLine()");
}

void EditorPage_ui::setConnectsToEditor()
{
	Trace T("EditorPage_ui::setConnectsToEditor");
	QObject::connect(getCurrentTextEditor(), SIGNAL(textChanged()),				 host_widget,		SLOT(documentWasModified()));
	QObject::connect(getCurrentTextEditor(), SIGNAL(callTipShowed(QString)),	 main->statusBar(), SLOT(showMessage(QString)));
	QObject::connect(getCurrentTextEditor(), SIGNAL(callTipClosed()),			 main->statusBar(), SLOT(clearMessage()));
	QObject::connect(getCurrentTextEditor(), SIGNAL(copyAvailable(bool)),		 cutAct,			SLOT(setEnabled(bool)));
	QObject::connect(getCurrentTextEditor(), SIGNAL(copyAvailable(bool)),		 copyAct,			SLOT(setEnabled(bool)));
	QObject::connect(getCurrentTextEditor(), SIGNAL(SCNMOUSE__DOUBLE_CLICKED()), host_widget,		SLOT(make_function_desc()));
}

QsciScintilla* EditorPage_ui::getCurrentTextEditor()
{
	try
	{
		Trace T("EditorPage_ui::getCurrentTextEditor");
		return (cur_editor < 0) ? NULL : textEditors[cur_editor];
	}
	CATCH_EXCEPTION("EditorPage_ui::getCurrentTextEditor()");
	return 0;
}

QString EditorPage_ui::getCurrentFileName()
{
	try
	{
		Trace T("EditorPage_ui::getCurrentFileName");
		return (cur_editor < 0) ? "" : filenames[cur_editor];
	}
	CATCH_EXCEPTION("EditorPage_ui::getCurrentFileName()");
	return 0;
}

bool EditorPage_ui::setCurrentEditor(int i)
{
	try
	{
		Trace T(QString("EditorPage_ui::setCurrentEditor index %1").arg(i).toStdString());
		if((i >= 0) && (i < textEditors.count()))
		{
			cur_editor = i;
			return true;
		}
	}
	CATCH_EXCEPTION("EditorPage_ui::getCurrentFileName()");
	return false;
}

bool EditorPage_ui::doFind(QString text, bool from_start)
{
	try
	{
		Trace T(QString("EditorPage_ui::doFind text %1 from_start %2").arg(text).arg(from_start).toStdString());
		int line = -1, index = -1;
		int flags = find_replace_w->getFlags();
		if(from_start || (flags & FR_FROMSTART))
		{
			line = 0;
			index = 0;
		}
		else if(!(flags & FR_FORWARD))
			{
				int line_to = 0, index_to = 0;
				getCurrentTextEditor()->getSelection(&line, &index, &line_to, &index_to);
			}
		return getCurrentTextEditor()->findFirst(text,
												 flags & FR_REGEXP,
												 true,
												 flags & FR_WHOLEWORD,
												 true,
												 flags & FR_FORWARD,
												 line,
												 index);
	}
	CATCH_EXCEPTION("EditorPage_ui::doFind()");
	return false;
}

void EditorPage_ui::findText()
{
	try
	{
		Trace T("EditorPage_ui::findText");
		QString text = find_replace_w->getSearchText();
		if((getCurrentTextEditor() != NULL) && !text.isEmpty())
			doFind(text);
	}
	CATCH_EXCEPTION("EditorPage_ui::findText()");
}

void EditorPage_ui::replaceText()
{
	try
	{
		Trace T("EditorPage_ui::replaceText");
		QString text = find_replace_w->getSearchText();
		if((getCurrentTextEditor() != NULL) && !text.isEmpty())
		{
			bool flag = true;

			if(!getCurrentTextEditor()->selectedText().contains(text))
				flag = doFind(text);

			if(flag)
				getCurrentTextEditor()->replaceSelectedText(find_replace_w->getReplaceText());

			else
			{
				QMessageBox msg(QMessageBox::Information, "Редактор", QString("Не удается найти \"%1\"").arg(text));
				msg.exec();
			}
		}
	}
	CATCH_EXCEPTION("EditorPage_ui::replaceText()");
}

void EditorPage_ui::replaceAll()
{
	try
	{
		Trace T("EditorPage_ui::replaceAll");
		QString text = find_replace_w->getSearchText();
		QString r_text = find_replace_w->getReplaceText();
		int i = 0;
		int prev_pos = 0;
		if((getCurrentTextEditor() != NULL) && !text.isEmpty())
		{
			if(doFind(text, true))
			{
				do{
					long pos = getCurrentTextEditor()->SendScintilla(QsciScintilla::SCI_GETCURRENTPOS);

					if(pos < prev_pos) 
						break;
					else
						prev_pos = pos;
					
					++i;
					getCurrentTextEditor()->replaceSelectedText(r_text);
				} 
				while(getCurrentTextEditor()->findNext());

				QMessageBox::information(0, "Операция замены", QString("Выполнено замен: %1").arg(i));
			}
		}
	}
	CATCH_EXCEPTION("EditorPage_ui::replaceAll()");
}

void EditorPage_ui::execute()
{
	try
	{
		Trace T("EditorPage_ui::execute");
		enableExecAndDebug(false);
		QString fileName = getCurrentFileName();
		ITCObject::Instance().setCurrentThreadMode(ExecParams::ED);
		ITCObject::Instance().setEvalParam(Evaluator::DEBUG, false);
		ITCObject::Instance().evalFile(fileName);
	}
	CATCH_EXCEPTION("EditorPage_ui::execute()");
}

void EditorPage_ui::stop()
{
	try
	{
		Trace T("EditorPage_ui::stop");
		if(!ITCObject::Instance().getEngine())
			ITCObject::Instance().getEngine()->abortEvaluation();
		
		LOGSMODEL::Instance().addProtocol("Исполнение ИОК было прервано.");
		
		enableExecAndDebug();
	}
	CATCH_EXCEPTION("EditorPage::stop()");
}

void EditorPage_ui::enableExecAndDebug(bool enable)
{
	Trace T(QString("EditorPage_ui::enableExecAndDebug enable %1").arg(enable).toStdString());
	execAct->setEnabled(enable);
	debugAct->setEnabled(enable);
	stopAct->setEnabled(!enable);
}

void EditorPage_ui::changeTab()
{
	Trace T("EditorPage_ui::changeTab");
	int tabs_count = tab_widget->count();
	if(tabs_count > 0)
	{
		int prev_ind = tab_widget->currentIndex();
		tab_widget->setCurrentIndex((prev_ind == (tabs_count - 1)) ? 0 : prev_ind + 1);
	}
}

void EditorPage_ui::showLogs(bool show)
{
	Trace T(QString("EditorPage_ui::showLogs show %1").arg(show).toStdString());
	if(log_dock->isVisible())
		log_w->updateTab(show);
	else
		log_w->updateTab(false);
}

void EditorPage_ui::logTabChanged(int index)
{
	Trace T(QString("EditorPage_ui::logTabChanged index %1").arg(index).toStdString());
	if(index)
	{
		log_dock->show();
		log_w->setFocus();
		log_w->updateTab(true);
		error_dock->hide();
	}
	else
	{
		log_w->updateTab(false);
		log_dock->hide();
		error_dock->show();
	}
}

int EditorPage_ui::getCheckerFlags()
{
	Trace T("EditorPage_ui::getCheckerFlags");
	int ret_val = 0;
	if(undefAct->isChecked())
		ret_val |= instruments::UNDEF;
	if(unusedAct->isChecked())
		ret_val |= instruments::UNUSED;
	return ret_val;
}

void EditorPage_ui::showFindReplaceWidget()
{
	Trace T("EditorPage_ui::showFindReplaceWidget");
	find_replace_w->getFindField()->setFocus();
	find_replace_w->getFindField()->selectAll();
	getCurrentTextEditor()->selectedText();
	
	if(getCurrentTextEditor() !=NULL)
	{
		QString text = getCurrentTextEditor()->selectedText();
		if(!text.isEmpty())
			find_replace_w->getFindField()->setText(text);
	}
	find_replace_w->show();
}

void EditorPage_ui::updateWordWrap(bool checked)
{
	foreach(QsciScintilla* tmp_editor, textEditors)
		tmp_editor->setWrapMode(checked ? QsciScintilla::WrapWord : QsciScintilla::WrapNone);
}