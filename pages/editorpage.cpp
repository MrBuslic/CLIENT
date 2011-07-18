#include "editorpage.h"

EditorPage::EditorPage(QWidget *parent) : base_page(parent), ui(this)
{
	ui.setUpDialog();
	connect(ui.newAct, SIGNAL(triggered()), this, SLOT(newFile()));
	connect(ui.openAct, SIGNAL(triggered()), this, SLOT(open()));
	connect(ui.closeAct, SIGNAL(triggered()), this, SLOT(closeTab()));
	connect(ui.saveAct, SIGNAL(triggered()), this, SLOT(save()));
	connect(ui.saveAsAct, SIGNAL(triggered()), this, SLOT(saveAs()));
	connect(ui.exitAct, SIGNAL(triggered()), this, SLOT(close()));
	connect(ui.pasteAct, SIGNAL(triggered()), this, SLOT(paste()));
    connect(ui.copyAct, SIGNAL(triggered()), this, SLOT(copy()));
    connect(ui.cutAct, SIGNAL(triggered()), this, SLOT(cut()));
	connect(ui.tab_widget, SIGNAL(currentChanged(int)), this, SLOT(tabChanged(int)));
    connect(ui.tab_widget, SIGNAL(tabCloseRequested(int)), this, SLOT(onTabClose(int)));
	new QShortcut(QKeySequence("Ctrl+Space"), this, SLOT(autoCompleteFromAll()));
    new QShortcut(QKeySequence("Ctrl+Right"), this, SLOT(callTip()));
    new QShortcut(QKeySequence("Ctrl+Left"), this, SLOT(moveToMatchingBrace()));
}

void EditorPage::newFile()
{
	ui.newFile();
	setConnectsToEditor(ui.getCurrentTextEditor());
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
			ui.loadFile(&file);
			setConnectsToEditor(ui.getCurrentTextEditor());
		}
	}
}
void EditorPage::callTipShowed(QString _line)
{
	ui.callTipShowed(_line);
}
void EditorPage::setConnectsToEditor(QsciScintilla * editor)
{
	connect(editor, SIGNAL(textChanged()),this, SLOT(documentWasModified()));
	connect(editor, SIGNAL(callTipShowed(QString)), ui.getMWstatusBar(), SLOT(showMessage(QString)));
	connect(editor, SIGNAL(callTipClosed()), ui.getMWstatusBar(), SLOT(clearMessage()));
	connect(editor, SIGNAL(copyAvailable(bool)),ui.cutAct, SLOT(setEnabled(bool)));
	connect(editor, SIGNAL(copyAvailable(bool)),ui.copyAct, SLOT(setEnabled(bool)));
}