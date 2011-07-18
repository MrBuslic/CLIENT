#include <QtCore>
#include <QtGui>
#include <Qsci/qsciscintilla.h>
#include <Qsci/qscilexercpp.h>
#include <Qsci/qscilexerjavascript.h>
#include <Qsci/qsciapis.h>

class EditorPage_ui
{
public:
	EditorPage_ui(QWidget *parent = 0);
	QWidget* host_widget;
	void setUpDialog();
private:
	QString filename;
    QMenu *fileMenu;
    QMenu *editMenu;
    QToolBar *fileToolBar;
    QToolBar *editToolBar;
    QWidget *centralWidget;
    QGroupBox *groupBox;
    QRadioButton *radioButton;
    QRadioButton *radioButton_2;
    QsciLexerCPP *lexer_cpp;
    QsciLexerJavaScript *lexer_javascript;
    QsciAPIs *api_cpp;
    QsciAPIs *api_javascript;
	QList<QsciScintilla*> textEditors;
    QStringList filenames;
    QStringList show_filenames;
    int cur_editor;
    void createActions();
    void createMenus();
    void createToolBars();
    void createStatusBar();
    void readSettings();
    void writeSettings();
    bool maybeSave();
    bool saveFile(const QString &fileName);
    void setCurrentFile(const QString &fileName);
    QString formDisplayFile(const QString &fileName);
    QString strippedName(const QString &fullFileName);
    void load_java_api();
    void create_editor();
	void disableActs();
public:
	QMainWindow* main;
	QAction *newAct;
    QAction *openAct;
    QAction *closeAct;
    QAction *saveAct;
    QAction *saveAsAct;
    QAction *exitAct;
    QAction *cutAct;
    QAction *copyAct;
    QAction *pasteAct;
	QTabWidget *tab_widget;
	void newFile();
    bool closeTab();
    bool save();
    bool saveAs();
	void loadFile(QFile* file);
    void documentWasModified();
    void callTipShowed(QString _line);
	void tabChanged(int index);
	void onTabClose(int index);
	QsciScintilla* getCurrentTextEditor();
	QStatusBar* getMWstatusBar()
	{
		return main->statusBar();
	}
};