#include "init_dialog.h"

//*******************************************************************
//*************************init_dialog*******************************
//*******************************************************************
init_dialog::init_dialog(QWidget* parent) : QDialog(parent), testDialog(testOptionsDialog(this)), pixmap(":/images/splash.png"), 
											ui(this), srv(TheServer::Instance()), d_info(MKPASTATE::Instance()), N(0)
{
	ui.setUpDialog();

	connect(&srv, SIGNAL(SelfTestPassed(QString, QString, QString)), this, SLOT(test_result(QString, QString, QString)));
	connect(&srv, SIGNAL(SelfTestFailed(QString, QString, QString)), this, SLOT(test_result(QString, QString, QString)));
	connect(this,SIGNAL(test(QVariantList)),this,SLOT(ttt(QVariantList)));
}

void init_dialog::paintEvent(QPaintEvent *)
{
	QPainter painter(this);
	painter.save();
	painter.drawPixmap(QRect(0, 0, 700, 500),pixmap);
	painter.restore();
}

void init_dialog::test_options_mkpa()
{
//	testDialog.buildTree();//Если много раз вызывать, то грохнется
	testDialog.SaveModules();
	if(testDialog.exec() != Accepted)
		testDialog.RestoreModules();
}

void init_dialog::test_mkpa()
{
	N = 0;
	int count = 0;
	QVariantList modules_list = testDialog.GetModulesForTest(count);
	ui.TestStarted(count);
	srv.TestModules(modules_list);
	accept();
}
//Функция запуска без тестирования МКПА
void init_dialog::no_test_mkpa()
{
	QMessageBox::information(0, tr("Запуск без тестирования"), tr("Запуск процессов без тестирования МКПА запрещен. Тестирование можно провести в любой момент нажатием на кнопку \"Протестировать МКПА\""));
	reject();
}

void init_dialog::test_result(QString module, QString device, QString Msg)
{
	d_info.SetModuleState(module, device, Msg);
	ui.NthTestFinished(++N,Msg);
}