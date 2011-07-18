#ifndef EDITORPAGE_H
#define EDITORPAGE_H
#include "base_page.h"
#include "EditorPage_ui.h"

class EditorPage: public base_page
{
	Q_OBJECT
public:
	EditorPage(QWidget *parent = 0);
private:
	EditorPage_ui ui;
	void setConnectsToEditor(QsciScintilla* editor);
public slots:
    void newFile();
    void open();
    void closeTab(){ui.closeTab();}
	void save(){ui.save();}
    void saveAs(){ui.saveAs();}
	void paste(){ui.getCurrentTextEditor()->paste();}
	void copy(){ui.getCurrentTextEditor()->copy();}
	void cut(){ui.getCurrentTextEditor()->cut();}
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