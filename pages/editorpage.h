#ifndef EDITORPAGE_H
#define EDITORPAGE_H
#include "base_page.h"
#include "EditorPage_ui.h"
#include <QScriptEngine>
class EditorPage: public base_page
{
	Q_OBJECT
public:
	EditorPage(QWidget *parent = 0);
private:
	EditorPage_ui ui;
	QString findString;
signals:
	void changeFuncDesc(const QString&);
public slots:
	void findNext();
	void findText();
	void make_function_desc();
	void setCursorErrorPosition(const QModelIndex& index);
	void checkFiles(const QString& pageName, const QStringList& filesList);
    void newFile();
    void open();
    void closeTab(){ui.closeTab();}
	void save(){ui.save();}
    void saveAs(){ui.saveAs();}
	void check();
	void paste()
	{
		if(ui.getCurrentTextEditor()!=NULL)
			ui.getCurrentTextEditor()->paste();
	}
	void copy()
	{
		if(ui.getCurrentTextEditor()!=NULL)
			ui.getCurrentTextEditor()->copy();
	}
	void cut()
	{
		if(ui.getCurrentTextEditor()!=NULL)
			ui.getCurrentTextEditor()->cut();
	}
	void autoCompleteFromAll()
	{
		if(ui.getCurrentTextEditor()!=NULL)
			ui.getCurrentTextEditor()->autoCompleteFromAll();
	}
	void moveToMatchingBrace()
	{
		if(ui.getCurrentTextEditor()!=NULL)	
			ui.getCurrentTextEditor()->moveToMatchingBrace();
	}
	void about(){}
	void documentWasModified(){ui.documentWasModified();}
    void callTipShowed(QString _line);
    void callTipClosed(){}
    void callTip()
	{
		if(ui.getCurrentTextEditor()!=NULL)
			ui.getCurrentTextEditor()->callTip();
	}
    void tabChanged(int index){ui.tabChanged(index);}
    void onTabClose(int index){ui.onTabClose(index);}
};

#endif