#include "configdialog.h"
#include "../AppServer.h"
#include "../MKPA_state.h"
#include "../mod_testing/init_dialog.h"
#include <QScriptEngine>
#include "../additional_thread/execThread.h"

ConfigDialog::ConfigDialog(QWidget* parent) : QWidget(parent), ui(this)
{
	ui.setUpDialog();
	
	MKPASTATE::Instance().defaultData();
	mko_monitor = new Mko_Monitor;
	connect(mko_monitor, SIGNAL(mko_log(const QString&)), this, SLOT(mko_log(const QString&)));
	//mko_monitor->start();
	connect(mko_monitor,SIGNAL(omniBusError(const QString&)),this,SLOT(mkoMonitorError(const QString&)));
	connect(&ITCObject::Instance(),SIGNAL(changeMode(QString)),this,SLOT(toPage(QString)));

	connect(ui.getStatusGroup()->getTestButton(),SIGNAL(clicked()),this,SLOT(initTest()));

	ITCObject::Instance().getModulesStatus();
}
ConfigDialog::~ConfigDialog()
{
	mko_monitor->end_thread();
}

void ConfigDialog::changePage(QListWidgetItem *current, QListWidgetItem *previous)
{
    if (!current)
        current = previous;
	
	ui.SetPage(current);
	//сделан для обновления состояния radiobuttons при смене страницы, что приводит к переключения режима LOGSMODEL индивидуально для страниц
	emit pageChanged(current->text());
}
void ConfigDialog::toPage(QString pageName)
{
	QString text;
	bool enabled = true;
	if(pageName == instruments::dialPN())
	{
		enabled = false;
		emit retBtnStatus(true);
	}
	ui.setAutoPageEnable(enabled);
	ui.goToPage(pageName);
}

void ConfigDialog::mko_log(const QString &str)
{
	LOGSMODEL::Instance().addLog(str);
}

void ConfigDialog::mkoMonitorError(const QString& error)
{
	QMessageBox::critical(0,"Ошибка", error,QMessageBox::Ok);
}
void ConfigDialog::initTest()
{
	ITCObject::Instance().updateModuleList();
	WaitForSingleObject(ITCObject::Instance().mainThreadStopExe,INFINITE);
	ResetEvent(ITCObject::Instance().mainThreadStopExe);
	init_dialog().exec();
	ITCObject::Instance().getModulesStatus();
}