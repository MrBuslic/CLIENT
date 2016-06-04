#include "editorpage.h"
#include "../tmp/modcompar.h"
#include "../js_description/js_desc_widget.h"
#include "autopage.h"
#include "../MKPA_state.h"

QString EditorPage::msg_err_splitter = "; Error: ";

EditorPage::EditorPage(const ClientOptions* options, QWidget *parent) : mainWidget(parent), base_page(parent), ui(this), op(options), needRestart(false)
{
	connect(parent, SIGNAL(filesToEditor(QVariantMap)), this, SLOT(openFilesAndShowErrors(QVariantMap)));
	connect(parent, SIGNAL(closeEditorFiles(bool&)),	this, SLOT(closeFiles(bool&)));
	connect(parent, SIGNAL(editorFontChanged()),		this, SLOT(updateEditorFont()));

	ui.setUpDialog(options);

	w_list.push_back(WIDGETS_POS());
	Loki::Field<0>(w_list.back()) = new JSDescW(this);
	Loki::Field<1>(w_list.back()) = 2;


	/*w_list.push_back(WIDGETS_POS());
	QWidget* widg = new QWidget;
	Loki::Field<0>(w_list.back()) =
	Loki::Field<1>(w_list.back()) = 3;*/
	
	
	new QShortcut(QKeySequence("Ctrl+Space"), this, SLOT(autoCompleteFromAll()));
    new QShortcut(QKeySequence("Ctrl+Right"), this, SLOT(callTip()));
    new QShortcut(QKeySequence("Ctrl+Left"), this, SLOT(moveToMatchingBrace()));
	new QShortcut(QKeySequence("F3"), this, SLOT(findNext()));
	new QShortcut(QKeySequence("F5"), this, SLOT(execute()));
	new QShortcut(QKeySequence("F7"), this, SLOT(debug()));
}

void EditorPage::newFile()
{
	//Trace T("EditorPage::newFile");
	ui.newFile();
	ui.setConnectsToEditor();
}

void EditorPage::open()
{
	try
	{
		//Trace T("EditorPage::open");
		QStringList fileNames = QFileDialog::getOpenFileNames(this, "Открытие файла", op->getPath(ClientOptions::CUR_IOK_PATH), "Файлы ИОК(*.js);;Все файлы(*.*)");
		
	 for(int i=0; i<=fileNames.count()-1;i++) //тут был вася, и по вопросам обращаться к нему.
	  {
		QString fileName = fileNames[i];
		if (!fileName.isEmpty())
		{
			op->setPath(ClientOptions::CUR_IOK_PATH, QFileInfo(fileName).absoluteDir().path());
			QFile file(fileName);
			if (!file.open(QFile::ReadOnly)) 
				QMessageBox::warning(this, "Редактор", QString("Не удалось открыть файл %1:\n%2.").arg(fileName).arg(file.errorString()));
			else
			{
				ui.removeFileErrors(fileName);
				ui.loadFile(&file);
				ui.setConnectsToEditor();
			}
		} 
	  }
	}
	CATCH_EXCEPTION("EditorPage::open()");
}

void EditorPage::check()
{
	try
	{
		ui.maybeSave();
		QString fileName = ui.getCurrentFileName();

		QMap<QString, QStringList> errors_map;
		QWidget widg;

		QCoreApplication::processEvents();
		instruments::fullFileCheck(fileName, QFileInfo(fileName).absolutePath(), 
							QStringList(), errors_map, 0, ui.getCheckerFlags());
		QMetaObject::invokeMethod(&ITCObject::Instance(), "hideWaitingImage",
			Qt::ConnectionType::DirectConnection);
		QStringList all_errors;
		for(auto itr(errors_map.begin()), end(errors_map.end()); itr != end; ++itr)
		{
			foreach(const QString& err, itr.value())
			{
				if(fileName != itr.key())
					all_errors.push_back(QString("%1%2%3").arg(itr.key()).arg(msg_err_splitter).arg(err));
				else
					all_errors.push_back(err);
			}
		}
		ui.setFileErrors(fileName, all_errors);
		ui.makeErrorList();
	}
	CATCH_EXCEPTION("EditorPage::check()");
}

void EditorPage::openFilesAndShowErrors(QVariantMap filesWithErrors)
{
	try
	{
		//Trace T("EditorPage::openFilesAndShowErrors");
		for(QVariantMap::iterator itr(filesWithErrors.begin()), end(filesWithErrors.end()); itr != end; ++itr)
		{
			ui.setFileErrors(itr.key(), itr.value().toStringList());
			QFile file(itr.key());
			file.open(QIODevice::ReadOnly);
			ui.loadFile(&file);
			ui.setConnectsToEditor();
			file.close();
		}
	}
	CATCH_EXCEPTION("EditorPage::openFilesAndShowErrors()");
}

void EditorPage::errorListItemClick(const QModelIndex &index)
{
	try
	{
		static QRegExp rx(QString("^((.*)%1)?(.*):(.*)$").arg(msg_err_splitter));

		QString str = index.data().toString();
		rx.indexIn(str, 0);

		QString f_name = rx.cap(2);
		QString pos_str = rx.cap(3);
		QString msg = rx.cap(4);
		QStringList tmp_list = pos_str.split(":").first().split(" ");
		if(!f_name.isEmpty() && (ui.getCurrentFileName() != f_name))
		{
			QFile file(f_name);
			if (!file.open(QFile::ReadOnly)) 
				QMessageBox::warning(this, "Редактор", QString("Не удалось открыть файл %1:\n%2.").arg(f_name).arg(file.errorString()));
			else
			{
				ui.loadFile(&file, false);
				ui.setConnectsToEditor();
				check();
			}
		}
		if(tmp_list.count() >= 3)
			ui.setCursorErrorLine(tmp_list.first().toInt(), tmp_list.at(2).toInt());
	}
	CATCH_EXCEPTION("EditorPage::errorListItemClick()");
}

void EditorPage::make_function_desc()
{
	try
	{
		//Trace T("EditorPage::make_function_desc");
		QString func_name = ui.getCurrentTextEditor()->selectedText();
		QString desc_str;
	
		QFile descFile(QCoreApplication::applicationDirPath()+"/doc/out/symbols/_global_.html");
		if(descFile.open(QIODevice::ReadOnly))
		{
			QTextStream in(&descFile);
			in.setCodec("UTF-8");
			while(!in.atEnd())
			{
				QString line = in.readLine();
				if(line.contains(QString("<a name=\"%1\">").arg(func_name)))
				{
					desc_str += line;
					QString tmp_line;
					while(!tmp_line.contains("<hr />"))
					{
						tmp_line = in.readLine();
						desc_str += tmp_line;
					}
					break;
				}
			}
			if(desc_str == "")
				desc_str = "<h5>Невозможно загрузить информацию</h5>";
		}
		else
			desc_str = "<h5>Ошибка загрузки файла содержащего описания функций</h5>";

		emit changeFuncDesc(desc_str);
	}
	CATCH_EXCEPTION("EditorPage::make_function_desc()");
}

void EditorPage::showFindReplaceWidget()
{
	//Trace T("EditorPage::showFindReplaceWidget");
	ui.showFindReplaceWidget();
}

void EditorPage::findNext()
{
	try
	{
		//Trace T("EditorPage::findNext");
		ui.getCurrentTextEditor()->findNext();
	}
	CATCH_EXCEPTION("EditorPage::findNext()");
}

void EditorPage::findText()
{
	//Trace T("EditorPage::findText");
	ui.findText();
}

void EditorPage::replaceAll()
{
	//Trace T("EditorPage::replaceAll");
	ui.replaceAll();
}

void EditorPage::replaceText()
{
	//Trace T("EditorPage::replaceText");
	ui.replaceText();
}

void EditorPage::closeFiles(bool& flag)
{
	try
	{
		//Trace T("EditorPage::closeFiles");
		flag = true;
		for (int i = 0, end = ui.getTextEditorsCount(); i < end; ++i)
		{
			ui.setCurrentEditor(i);
			if (!ui.maybeSave())
			{
				flag = false;
				break;
			}
		}
	}
	CATCH_EXCEPTION("EditorPage::closeFiles()");
}

void EditorPage::debug()
{
	try
	{
		//Trace T("EditorPage::debug");
		static_cast<ConfigDialog*>(mainWidget)->blockPages(true);
		if(!MKPASTATE::Instance().isTested())
			return (void)QMessageBox::critical(0, "Ошибка", "МКПА не протестировано. Выполнение директив запрещено. Протестируйте МКПА.", QMessageBox::Ok);
	

		//if (ui.getCurrentTextEditor() != NULL)
			//ui = ui.getCurrentTextEditor();
		ui.enableExecAndDebug(false);
		ui.setExecFlag(true);
		QScriptEngineDebugger deb;
		ITCObject::Instance().setCurrentThreadMode(ExecParams::ED);
		AutoPage::addLogWindowToDebugger(&deb, op);
 		AutoPage::debugFile(ui.getCurrentFileName(), mainWidget, this, deb, op, needRestart);
		ui.enableExecAndDebug(true);
		static_cast<ConfigDialog*>(mainWidget)->blockPages(false);
	}
	CATCH_EXCEPTION("EditorPage::debug()");
}
void EditorPage::execute()
{
	try
	{

		//Trace T("EditorPage::execute");
		ui.maybeSave();
		static_cast<ConfigDialog*>(mainWidget)->blockPages(true);
		if(!MKPASTATE::Instance().isTested())
			return (void)QMessageBox::critical(0, "Ошибка", "МКПА не протестировано. Выполнение директив запрещено. Протестируйте МКПА.", QMessageBox::Ok);
		
		//if (ui.getCurrentTextEditor() != NULL)
		//ui = ui.getCurrentTextEditor();
		ui.execute();
	}
	CATCH_EXCEPTION("EditorPage::execute()");
}

void EditorPage::stop()
{
	try
	{
		//Trace T("EditorPage::stop");
		ui.stop();
		static_cast<ConfigDialog*>(mainWidget)->blockPages(true);
		QMetaObject::invokeMethod(mainWidget, "closeUserDialogs", Qt::DirectConnection);
	}
	CATCH_EXCEPTION("EditorPage::stop()");
}

void EditorPage::finishExec()
{
	//Trace T("EditorPage::finishExec");
	//ui.enableExecAndDebug();
	ui.setExecFlag(false);
	static_cast<ConfigDialog*>(mainWidget)->blockPages(false);
}

void EditorPage::print()
{
	//Trace T("EditorPage::print");
	QTextDocument document(ui.getCurrentTextEditor()->text());
	QPrinter printer;
	printer.setDocName(ui.getCurrentFileName());
	
	QPrintDialog dialog(&printer, this);
	if (dialog.exec() == QDialog::Accepted)
		document.print(&printer);
}

void EditorPage::changeTab()
{
	//Trace T("EditorPage::changeTab");
	ui.changeTab();
}

void EditorPage::focusToTB()
{
	//Trace T("EditorPage::focusToTB");
	ui.setFocusTB();
	if (ui.getTextEditorsCount() == 0)
		newFile();
}

void EditorPage::blockExe(bool blocked)
{
	//Trace T("EditorPage::blockExe");
	ui.availableExec(!blocked);
}

void EditorPage::updateSearchFlags(int flags)
{
	ui.setSearchFlags(flags);
}

void EditorPage::wasDrop(QString FileName)
{
	ui.Drop(FileName);
}