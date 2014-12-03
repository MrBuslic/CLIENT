#include "init_dialog.h"
#include "../logs/logs_model.h"
#include "../MKPA_state.h"

//*******************************************************************
//*************************init_dialog*******************************
//*******************************************************************
init_dialog::init_dialog(QWidget* parent) : QDialog(parent), testDialog(testOptionsDialog(this))/*, pixmap(":/images/splash.png")*/, 
											ui(this), N(0)
{
	ui.setUpDialog();
	connect(&ITCObject::Instance(), SIGNAL(testRes(QString)),	this, SLOT(test_result(QString)));
	connect(&ITCObject::Instance(), SIGNAL(testStart(QString)),	this, SLOT(test_start(QString)));
	connect(&ITCObject::Instance(), SIGNAL(closeInit()),		this, SLOT(accept()));
}

void init_dialog::test_options_mkpa()
{
	Trace T("init_dialog::test_options_mkpa");
	testDialog.SaveModules();
	QString res = "";
	if(!testDialog.compareDepWithEtalon(res))
	{
		QStringList btns_list = QStringList() << "Продолжить" 
											  << "Сохранить как новый эталон"
											  << "Выход";

		int btn_clicked_ind = instruments::simpleMsgWithButtons(
									QString("Результат сравнения зависимостей устройств с эталоном"), 
									res, 
									btns_list
								);

		if(btn_clicked_ind == 1)
			testDialog.saveDependanceEtalons();

		if(btn_clicked_ind == 2)
			qApp->quit();
	}

	if(testDialog.exec() != Accepted)
		testDialog.RestoreModules();
}

void init_dialog::test_mkpa()
{
	try
	{
		Trace T("init_dialog::test_mkpa");
		N = 0;
		int count = 0;
		MKPASTATE::Instance().setTestState(false);
		if(testDialog.needToAssign())
		{
			testDialog.refreshTree(false);
			testDialog.setWindowTitle("Окно соответствий устройств");
			testDialog.exec();
			testDialog.setWindowTitle("Список тестов МКПА");
		}
		ITCObject::Instance().setDepModules(testDialog.GetDepModules());
		ITCObject::Instance().sendDepModules();
		ITCObject::Instance().setOptModules(testDialog.GetModulesForTest(count));
		if(count > 0)
		{
			ui.TestStarted(count);
			ITCObject::Instance().testModules();
		}
		else
			accept();
	}
	CATCH_EXCEPTION("init_dialog::test_mkpa()");
}
//Функция запуска без тестирования МКПА
void init_dialog::no_test_mkpa()
{
	Trace T("init_dialog::no_test_mkpa");
	accept();
}
///Функция подтверждения окончания тестирования устройства.
void init_dialog::test_result(QString Msg)
{
	try
	{
		/*if(ITCObject::Instance().hasDevices())
			MKPASTATE::Instance().setTestState(true);*/
		Trace T(QString("init_dialog::test_result Msg %1").arg(Msg).toStdString());
		ui.NthTestFinished(++N, Msg);
		LOGSMODEL::Instance().addLog(Msg);
	}
	CATCH_EXCEPTION("init_dialog::test_result()");
}

void init_dialog::test_start(QString msg)
{
	try
	{
		Trace T(QString("init_dialog::test_start msg %1").arg(msg).toStdString());
		ui.addTestLog(msg);
		LOGSMODEL::Instance().addLog(msg);
	}
	CATCH_EXCEPTION("init_dialog::test_result()");
}