#include "configdialog.h"
#include "../AppServer.h"
#include "../MKPA_state.h"
#include "../mod_testing/init_dialog.h"
#include <QScriptEngine>

ConfigDialog::ConfigDialog(QWidget* parent) : QWidget(parent), ui(this)
{
	statusLogFile = new QFile(QDir::currentPath()+"/StatusLogs/"+QDate::currentDate().toString("dd.MM.yyyy")+"_statusLog.txt");
	statusLogFile->open(QIODevice::Append | QIODevice::Text);
	ui.setUpDialog();
	
	MKPASTATE::Instance().defaultData();
	mko_monitor = new Mko_Monitor;
	connect(mko_monitor, SIGNAL(mko_log(const QString&)), this, SLOT(mko_log(const QString&)));
	mko_monitor->start();
	connect(mko_monitor,SIGNAL(omniBusError(const QString&)),this,SLOT(mkoMonitorError(const QString&)));
	connect(&TheServer::Instance(),SIGNAL(toProtocols(QString)),this,SLOT(toProtocols(QString)));
	connect(&TheServer::Instance(),SIGNAL(toLogs(QString)),this,SLOT(toLogs(QString)));
	connect(&TheServer::Instance(),SIGNAL(changeStatus(QString,QString,QString)),this,SLOT(changeDeviceStatus(QString,QString,QString)));
	connect(&TheServer::Instance(),SIGNAL(QueryOption(QString, bool&)),this,SLOT(userAccept(QString, bool&)));
	connect(ui.getStatusGroup()->getTestButton(),SIGNAL(clicked()),this,SLOT(initTest()));

	TheServer::Instance().getStatus();

}
ConfigDialog::~ConfigDialog()
{
	mko_monitor->end_thread();
	statusLogFile->close();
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
	if(pageName == "Диалог")
		ui.setAutoPageEnable(false);
	else
		ui.setAutoPageEnable(true);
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
void ConfigDialog::changeDeviceStatus(QString device, QString Msg,QString time)
{
	MKPASTATE::Instance().SetModuleState(device, Msg);
	statusChangeToFile(time);
}
void ConfigDialog::userAccept(QString Msg, bool& flag)
{
	QMessageBox msgBox;
	msgBox.addButton("Да",QMessageBox::AcceptRole);
	msgBox.addButton("Нет",QMessageBox::RejectRole);
	msgBox.setText(Msg);
	msgBox.setFont(instruments::firstFont());
	if(msgBox.exec() != QDialog::Accepted)
		flag = true;
	else
		flag = false;
}
void ConfigDialog::initTest()
{
	init_dialog().exec();
}
void ConfigDialog::statusChangeToFile(const QString& time)
{
	QTextStream out(statusLogFile);
	out<<"Дата: "+QDate::currentDate().toString("dd.MM.yyyy")+";Время: "+time+"\n";
	QString str;
	for(int i=0;i<MKPASTATE::Instance().rowCount(QModelIndex());i++)
		str+=MKPASTATE::Instance().data(MKPASTATE::Instance().index(i,0),0).toString()+"="+MKPASTATE::Instance().data(MKPASTATE::Instance().index(i,1),0).toString()+"|";
	str.chop(1);
	out<<str+"\n";
}
