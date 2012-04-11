#include "configdialog.h"
#include "../AppServer.h"
#include "../MKPA_state.h"
#include "../mod_testing/init_dialog.h"
#include <QScriptEngine>
#include "../additional_thread/execThread.h"

ConfigDialog::ConfigDialog(ClientOptions* options, QWidget* parent) : QWidget(parent), ui(options, this)
{
	ui.setUpDialog();
	
	connect(&ITCObject::Instance(),SIGNAL(changemode(QString)),this,SLOT(toPage(QString)));
	connect(ui.getSGTestButton(),SIGNAL(clicked()),this,SLOT(initTest()));
	connect(ui.getEmergencyButton(),SIGNAL(pressed()),this,SLOT(emergency_btn_pressed()));
	connect(ui.getEmergencyButton(),SIGNAL(released()),this,SLOT(emergency_btn_released()));

	if(!QFile::exists(options->path_settings_fname))
	{
		QString proc_path = instruments::fullPath(options->get(ClientOptions::PROCESSES).toString());
		options->setPath(ClientOptions::CUR_IOK_PATH, proc_path);
		options->setPath(ClientOptions::CUR_DIALOG_PATH, proc_path);
		options->setPath(ClientOptions::CUR_IOK_PATH, QCoreApplication::applicationDirPath());
	}
	
	ITCObject::Instance().getModulesStatus();
}
ConfigDialog::~ConfigDialog()
{
}

void ConfigDialog::changePage(QListWidgetItem *current, QListWidgetItem *previous)
{
    if (!current)
        current = previous;
	
	ui.SetPage(current);
	if(current->text()==instruments::dialPN())
		emit focusToTree();
	if(current->text()==instruments::autoPN())//||current->text()==instruments::dialPN())
		emit updateTree();
	if(current->text()==instruments::archPN())//||current->text()==instruments::dialPN())
		emit updateArchiveList();
}
void ConfigDialog::toPage(QString pageName)
{
	QString text;
	bool enabled = true;
	if(pageName == instruments::dialPN())
	{
		enabled = false;
		emit retBtnStatus(true);
		instruments::changeModeMsg("Переход в диалоговый режим");
	}
	ui.setAutoPageEnable(enabled);
	ui.goToPage(pageName);
}

void ConfigDialog::initTest()
{
	//ITCObject::Instance().updateModuleList();
	//WaitForSingleObject(ITCObject::Instance().mainThreadStopExe,INFINITE);
	init_dialog iniDlg;
	iniDlg.hideInitBtn();
	iniDlg.exec();
	ITCObject::Instance().getModulesStatus();
}
void ConfigDialog::emergency_btn_pressed()
{
	ui.getEmergencyButton()->setIcon(QIcon(":images/emergency_push.png"));
	QApplication::processEvents();
	bool noNotification = false;
	if(!instruments::showAdvanceMsg(MKPASTATE::Instance().isTested(),noNotification,"Вы уверены что хотите продолжить аварийный останов?"))
		return;

	ITCObject::Instance().writeStructure("ОТКЛ_ИБП","OTKL_IBP()",QVariantList(),"",true);
	ITCObject::Instance().getMainExecThread()->exe();
}
void ConfigDialog::emergency_btn_released()
{
	ui.getEmergencyButton()->setIcon(QIcon(":images/emergency_pop.png"));
}

void ConfigDialog::closeEvent(QCloseEvent *event)
{
	bool flag;
	emit closeEditorFiles(flag);
	(flag) ? event->accept() : event->ignore();
}