#include "editorpage.h"
#include <QScriptSyntaxCheckResult>
#include <QScriptEngineDebugger>
#include "../tmp/modcompar.h"
#include "../js_description/js_desc_widget.h"

EditorPage::EditorPage(QWidget *parent) : base_page(parent), ui(this)
{
	connect(parent,SIGNAL(toEPAndCheckFiles(QStringList)),this,SLOT(checkFiles(QStringList)));
	ui.setUpDialog();

	w_list.push_back(WIDGETS_POS());
	Loki::Field<0>(w_list.back()) = new JSDescW(this);
	Loki::Field<1>(w_list.back()) = 1;

	connect(this,SIGNAL(changeFuncDesc(QString)),static_cast<JSDescW*>(Loki::Field<0>(w_list.back()))->getTextEdit(),SLOT(clear()));
	connect(this,SIGNAL(changeFuncDesc(QString)),static_cast<JSDescW*>(Loki::Field<0>(w_list.back()))->getTextEdit(),SLOT(insertHtml(QString)));

	new QShortcut(QKeySequence("Ctrl+Space"), this, SLOT(autoCompleteFromAll()));
    new QShortcut(QKeySequence("Ctrl+Right"), this, SLOT(callTip()));
    new QShortcut(QKeySequence("Ctrl+Left"), this, SLOT(moveToMatchingBrace()));
	new QShortcut(QKeySequence("F3"), this, SLOT(findNext()));
}

void EditorPage::newFile()
{
	ui.newFile();
	ui.setConnectsToEditor();
}

void EditorPage::open()
{
	///	ИОК - программа "Информационное обеспечение контроля (испытаний) БКУПИ"
	QString fileName = QFileDialog::getOpenFileName(this, "Открытие файла", QCoreApplication::applicationDirPath()+"/processes", "Файлы ИОК(*.js);;Все файлы(*.*)");
	if (!fileName.isEmpty())
	{
		QFile file(fileName);
		if (!file.open(QFile::ReadOnly)) 
			QMessageBox::warning(this, "Редактор",QString("Не удалось открыть файл %1:\n%2.").arg(fileName).arg(file.errorString()));
		else
		{
			ui.removeFileErrors(fileName);
			ui.loadFile(&file);
			ui.setConnectsToEditor();
		}
	}
}
void EditorPage::callTipShowed(QString _line)
{
	ui.callTipShowed(_line);
}
void EditorPage::check()
{
	QStringList errors;
	ui.maybeSave();
	if(!instruments::checkFile(ui.getCurrentFileName(),errors))
		return;
	ui.setFileErrors(ui.getCurrentFileName(),errors);
	ui.makeErrorList();

}

void EditorPage::checkFiles(const QStringList& filesList)
{
	foreach(QString fileName,filesList)
	{
		QStringList errors;
		if(!instruments::checkFile(fileName,errors))
			continue;
		ui.setFileErrors(fileName,errors);
		QFile file(fileName);
		file.open(QIODevice::ReadOnly);
		ui.loadFile(&file);
		ui.setConnectsToEditor();
	}
}
void EditorPage::setCursorErrorPosition(const QModelIndex &index)
{
	QString str = index.data().toString().split(":").at(0);
	ui.setCursorErrorLine(str.split(" ").at(0).toInt(),str.split(" ").at(2).toInt());
}

void EditorPage::make_function_desc()
{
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
			if(line.contains("<a name=\""+func_name+"\">"))
			{
				desc_str+=line;
				QString tmp_line;
				while(!tmp_line.contains("<hr />"))
				{
					tmp_line = in.readLine();
					desc_str+=tmp_line;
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

void EditorPage::findNext()
{
	ui.getCurrentTextEditor()->findNext();
}

void EditorPage::findText()
{
	QString text = ui.getFindFieldText();
	if(ui.getCurrentTextEditor()!=NULL && text!= "")
		ui.getCurrentTextEditor()->findFirst(text,true,false,true,true);
}