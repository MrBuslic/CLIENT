#include "configdialog.h"
#include "../AppServer.h"
#include "../MKPA_state.h"
#include "../mod_testing/init_dialog.h"
ConfigDialog::ConfigDialog(QWidget* parent) : QWidget(parent), ui(this)
{
	ui.setUpDialog();
	
	MKPASTATE::Instance().defaultData();

	mko_monitor = new Mko_Monitor;
	connect(mko_monitor, SIGNAL(mko_log(const QString&)), this, SLOT(mko_log(const QString&)));
	mko_monitor->start();
	
	connect(mko_monitor,SIGNAL(omniBusError(const QString&)),this,SLOT(mkoMonitorError(const QString&)));
	connect(&TheServer::Instance(),SIGNAL(toProtocols(QString)),this,SLOT(toProtocols(QString)));
	connect(&TheServer::Instance(),SIGNAL(toLogs(QString)),this,SLOT(toLogs(QString)));
	connect(&TheServer::Instance(),SIGNAL(changeStatus(QString,QString)),this,SLOT(changeDeviceStatus(QString,QString)));
	connect(&TheServer::Instance(),SIGNAL(QueryOption(QString, bool&)),this,SLOT(userAccept(QString, bool&)));
	connect(ui.getStatusGroup()->getTestButton(),SIGNAL(clicked()),this,SLOT(initTest()));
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
}

void ConfigDialog::mko_log(const QString &str)
{
	LOGSMODEL::Instance().addLog(str);
}

void ConfigDialog::mkoMonitorError(const QString& error)
{
	QMessageBox::critical(0,"Ошибка", error,QMessageBox::Ok);
}
void ConfigDialog::changeDeviceStatus(QString device, QString Msg)
{
	MKPASTATE::Instance().SetModuleState(device, Msg);
}
void ConfigDialog::userAccept(QString Msg, bool& flag)
{
	QFont font;
    font.setPointSize(11);
    font.setBold(true);
    font.setFamily(QString::fromUtf8("Arial"));

	QMessageBox msgBox;
	msgBox.addButton("Да",QMessageBox::AcceptRole);
	msgBox.addButton("Нет",QMessageBox::RejectRole);
	msgBox.setText(Msg);
	msgBox.setFont(font);
	if(msgBox.exec() != QDialog::Accepted)
		flag = true;
	else
		flag = false;
}
void ConfigDialog::initTest()
{
	init_dialog().exec();
}