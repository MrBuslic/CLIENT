#include "init_dialog.h"
#include "../logs/logs_model.h"


ask_reconnect::ask_reconnect(QWidget* parent, QString msg) : QDialog(parent)
{	
	setWindowTitle(QString("Нет соединения с ")+msg+QString("ом"));
	continue_btn = new QPushButton("Продолжить");
	reconnect_btn = new QPushButton("Переподключиться");
	cancel_btn = new QPushButton("Отмена");
	msg_label = new QLabel(QString("Нет соединения с ")+msg+QString("ом. Нажмите продолжить для локальной работы"));
	QVBoxLayout* main_layout = new QVBoxLayout;
	QHBoxLayout* btns_layout = new QHBoxLayout;
	btns_layout->addWidget(reconnect_btn);
	btns_layout->addWidget(continue_btn);
	btns_layout->addWidget(cancel_btn);
	main_layout->addWidget(msg_label);
	main_layout->addLayout(btns_layout);
	setLayout(main_layout);
	connect(continue_btn, SIGNAL(clicked()), this, SLOT(reject()));
	connect(reconnect_btn, SIGNAL(clicked()), this, SLOT(accept()));
	connect(cancel_btn, SIGNAL(clicked()), this, SLOT(done(2)));
}



//*******************************************************************
//*************************init_dialog*******************************
//*******************************************************************
init_dialog::init_dialog(QWidget* parent) : QDialog(parent), testDialog(testOptionsDialog(this))/*, pixmap(":/images/splash.png")*/, 
											ui(this), N(0)
{
	ui.setUpDialog();
	connect(&ITCObject::Instance(), SIGNAL(testRes(QString, QString, QString)), this, SLOT(test_result(QString, QString, QString)));
	connect(&ITCObject::Instance(), SIGNAL(closeInit()), this, SLOT(accept()));
}

/*void init_dialog::paintEvent(QPaintEvent *)
{
	QPainter painter(this);
	painter.save();
	painter.drawPixmap(QRect(0, 0, 700, 500),pixmap);
	painter.restore();
}*/

void init_dialog::test_options_mkpa()
{
	testDialog.SaveModules();

	if(testDialog.exec() != Accepted)
		testDialog.RestoreModules();
}

void init_dialog::test_mkpa()
{
	N = 0;
	int count = 0;
	if(testDialog.needToAssign())
	{
		testDialog.refreshTree(0);
		testDialog.exec();
	}
	ITCObject::Instance().setDepModules(testDialog.GetDepModules());
	ITCObject::Instance().sendDepModules();
	ITCObject::Instance().setOptModules(testDialog.GetModulesForTest(count));
	if(count>0)
	{
		ui.TestStarted(count);
		ITCObject::Instance().testModules();
	}
	else
		accept();
}
//Функция запуска без тестирования МКПА
void init_dialog::no_test_mkpa()
{
	accept();
}
///Функция подтверждения окончания тестирования устройства.
void init_dialog::test_result(QString module, QString device, QString Msg)
{
	if(ITCObject::Instance().getModules().count()>0)
		MKPASTATE::Instance().tested = true;
	ui.NthTestFinished(++N,Msg);
	LOGSMODEL::Instance().addLog(Msg);
}
