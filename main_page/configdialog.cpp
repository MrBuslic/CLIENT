#include "configdialog.h"

ConfigDialog::ConfigDialog(QWidget* parent) : QWidget(parent), ui(this)
{
	ui.setUpDialog();
	mko_monitor = new Mko_Monitor;
	connect(mko_monitor, SIGNAL(mko_log(const QString&)), this, SLOT(mko_log(const QString&)));
	mko_monitor->start();
	connect(mko_monitor,SIGNAL(omniBusError(const QString&)),this,SLOT(mkoMonitorError(const QString&)));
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
	LOGSMODEL::Instance().addData(str);
}

void ConfigDialog::mkoMonitorError(const QString& error)
{
	QMessageBox::critical(0,"Ошибка", error,QMessageBox::Ok);
}
