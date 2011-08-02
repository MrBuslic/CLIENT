#include "editorpage.h"
#include <QScriptSyntaxCheckResult>
#include <QScriptEngineDebugger>
EditorPage::EditorPage(QWidget *parent) : base_page(parent), ui(this)
{
	ui.setUpDialog();
	new QShortcut(QKeySequence("Ctrl+Space"), this, SLOT(autoCompleteFromAll()));
    new QShortcut(QKeySequence("Ctrl+Right"), this, SLOT(callTip()));
    new QShortcut(QKeySequence("Ctrl+Left"), this, SLOT(moveToMatchingBrace()));
}

void EditorPage::newFile()
{
	ui.newFile();
	ui.setConnectsToEditor();
}

void EditorPage::open()
{
	QString fileName = QFileDialog::getOpenFileName(this, "Открытие файла", ".", "Файлы ИОК(*.js);;Все файлы(*.*)");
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
	if(!checkFile(ui.getCurrentFileName(),errors))
		return;
	ui.setFileErrors(ui.getCurrentFileName(),errors);
	ui.makeErrorList();

}
QScriptValue EditorPage::evaluateFile(QScriptEngine* engine,const QString& fileName)
{
	    QFile file(fileName);
        file.open(QIODevice::ReadOnly);
        QTextStream in(&file);
        in.setCodec("utf-8");
        return engine->evaluate(in.readAll(), fileName);
}
bool EditorPage::checkFile(const QString& fileName,QStringList& errors)
{
	QFile file(fileName);
	if (!file.open(QIODevice::ReadOnly))
		return false;
	QTextStream in(&file);
	in.setCodec("utf-8");
	QScriptEngine engine;
	evaluateFile(&engine,"../JSLint/jslint.js");
	QString option = "{plusplus: true,eqeq:true,white:true,undef:true}";//,unparam:true,devel:true,forin:true,maxlen:500,nomen:true}";
	QString program ="JSLINT(\""+in.readAll().replace('\n',"\\n").replace('\r',"  ").replace("\"","\\\"")+"\","+option+");\n JSLINT.report(true).replace(/(<([^>]+)>)/ig,\"\");";
	QScriptValue val = engine.evaluate(program).toString();
	errors = val.toString().split("Problem at line ");
	errors.removeFirst();
	file.close();

	return true;
}

void EditorPage::checkFiles(const QStringList& filesList)
{
	foreach(QString fileName,filesList)
	{
		QStringList errors;
		if(!checkFile(fileName,errors))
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

