#include "configdialog.h"
#include "../pages/autopage.h"
#include "../pages/dialogpage.h"
#include "../pages/editorpage.h"
#include "../AppServer.h"
#include "../MKPA_state.h"
#include <QScriptEngine>
#include "../additional_thread/itc_object.h"
#include "../logindialog.h"
#include <bitset>

ConfigDialog::ConfigDialog(ClientOptions* options, QWidget* parent) 
	: QWidget(parent), ui(this), parentForToastMsg(this), askLogin(true), confirm_msg(true), block_testing(false)
{
	ui.setUpDialog(options);
	
	connect(&ITCObject::Instance(),	 SIGNAL(changemode(int)), this, SLOT(changeMode(int)));
	connect(&ITCObject::Instance(),  SIGNAL(updateSrvParams()), this, SLOT(returnSrvSettings()));
	connect(&ITCObject::Instance(),	 SIGNAL(makeToastMsg(QString, QString)), this, SLOT(showToastMsg(QString, QString)));
	
	ITCObject::Instance().getModulesStatus();
}

void ConfigDialog::changePage(QListWidgetItem *current, QListWidgetItem *previous)
{
	try
	{
		
		if (!current)
			current = previous;

		//Trace T(QString("ConfigDialog::changePage current %1 previous %2").arg(current ? current->text() : "").arg(previous ? previous->text() : "").toStdString());
		int cur_page = current->data(Qt::UserRole).toInt();
		if(cur_page == confdlg_ui::ARCHIVE_PAGE)
		{
			///Диалоговое окно аутентификации оператора в для доступа в Архив
			LoginDialog login_dialog;			
			connect(&login_dialog, SIGNAL(rememberPassword(bool)), this, SLOT(changeLoginFlag(bool)));
			if(askLogin && (QDialog::Rejected == login_dialog.exec()))
			{
				current = previous;
				cur_page = current->data(Qt::UserRole).toInt();
				QMessageBox::information(0, "Информация", "Доступ к архиву запрещен.");

			}
			disconnect(&login_dialog, SIGNAL(rememberPassword(bool)), this, SLOT(changeLoginFlag(bool)));
		}
		ui.SetPage(current);
	
		switch(cur_page)
		{
			
			case confdlg_ui::DIALOG_PAGE:  ui.pageSlot(confdlg_ui::DIALOG_PAGE, "focusToTree");		  break;
			case confdlg_ui::AUTO_PAGE:	   ui.pageSlot(confdlg_ui::AUTO_PAGE, "updateTree");		  break;
			case confdlg_ui::ARCHIVE_PAGE: ui.pageSlot(confdlg_ui::ARCHIVE_PAGE, "updateFilesTree");  break;
			case confdlg_ui::EDITOR_PAGE:  ui.pageSlot(confdlg_ui::EDITOR_PAGE, "focusToTB");		  break;
			case confdlg_ui::OPTIONS_PAGE: ui.pageSlot(confdlg_ui::OPTIONS_PAGE, "updateAllOptions"); break;
		}
	}
	CATCH_EXCEPTION("ConfigDialog::changePage()");
}

void ConfigDialog::changeMode(int exe_mode)
{
	try
	{
		//Trace T(QString("ConfigDialog::changeMode exe_mode %1").arg(exe_mode).toStdString());
		ITCObject::Instance().setCurrentThreadMode(static_cast<ExecParams::threadMode>(exe_mode));
		switch(exe_mode)
		{
			case ExecParams::DM:
			{
				emit fromAMMode();
				instruments::changeModeMsg("Переход в диалоговый режим");
				ui.goToPage(confdlg_ui::DIALOG_PAGE);
				blockPages(true);
			}
			break;
			case ExecParams::AM : ui.goToPage(confdlg_ui::AUTO_PAGE);  break;
			case ExecParams::ED :ui.goToPage(confdlg_ui::EDITOR_PAGE); break;
		}
		QScriptEngine* engine = ITCObject::Instance().getEngine();
		if((exe_mode != ExecParams::DM) && engine && engine->isEvaluating())
			blockPages(true);
	}
	CATCH_EXCEPTION("ConfigDialog::changeMode()");
}

void ConfigDialog::toPage(int page_ind)
{
	//Trace T(QString("ConfigDialog::toPage page_ind %1").arg(page_ind).toStdString());
	ui.goToPage(static_cast<confdlg_ui::pages>(page_ind));
}

void ConfigDialog::returnSrvSettings()
{
	//Trace T("ConfigDialog::returnSrvSettings");
	block_testing = false;
	initTest();
	block_testing = true;
}

void ConfigDialog::initTest()
{
	try
	{
		QWidget widg;
		instruments::showWaitMsg(&widg, "Запрос списка устройств...");
		QCoreApplication::processEvents();
		//Trace T("ConfigDialog::initTest");
		if(block_testing)
		{
			QMessageBox::critical(0, "Ошибка тестирования устройтсв", "Тестирование устройств во время исполнения запрещено");
			return;
		}
		ITCObject::Instance().updateModuleList();
		init_dialog iniDlg;
		iniDlg.hideInitBtn();
		widg.close();
		iniDlg.exec();
		
		while(!MKPASTATE::Instance().isTested())
		{
			Sleep(20);
			QApplication::processEvents();
		}
		ITCObject::Instance().getModulesStatus();
	}
	CATCH_EXCEPTION("ConfigDialog::initTest()");
}


void ConfigDialog::reconfigTest()
{
	try
	{
		//Trace T("ConfigDialog::reconfigTest");
		if(block_testing)
		{
			QMessageBox::critical(0, "Ошибка реконфигурации устройтсв", "Реконфигурация устройств во время исполнения заперещена");
			return;
		}
		ITCObject::Instance().updateModuleList();

		testOptionsDialog testDialog;
		testDialog.SaveModules();
		if(testDialog.exec() != QDialog::Accepted)
			testDialog.RestoreModules();

		int count = 0;
		ITCObject::Instance().setDepModules(testDialog.GetDepModules());
		ITCObject::Instance().setReconfigModules(testDialog.GetModulesForTest(count));

		ITCObject::Instance().reconfigModules();


		ITCObject::Instance().getModulesStatus();
	}
	CATCH_EXCEPTION("ConfigDialog::initTest()");
}

void ConfigDialog::emergency_btn_pressed()
{
	try
	{
		//Trace T("ConfigDialog::emergency_btn_pressed");
		QPushButton* em_btn = ui.getEmergencyButton();
		em_btn->setIcon(QIcon(":images/emergency_push.png"));
		QApplication::processEvents();

		if(!instruments::showAdvanceMsg(MKPASTATE::Instance().isTested(), confirm_msg, 
					"Вы уверены что хотите продолжить аварийный останов?"\
					"\nБудут отключены обе БС."))
			return;

		LOGSMODEL::Instance().addProtocol("Подтверждено нажатие кнопки аварийной остановки");

		em_btn->setEnabled(false);
		ExecParams::threadMode cur_th_mode = ITCObject::Instance().getCurrentThreadMode();

		QScriptEngine* engine = ITCObject::Instance().getEngine();

		bool need_direct_exec = (engine && engine->isEvaluating());

		ITCObject::Instance().getAutoExecThread().getEvaluator()->abortAll();
		if((cur_th_mode == ExecParams::ED)  || (cur_th_mode == ExecParams::AM)) 
		{
			emit closeUserDialogs();
			LOGSMODEL::Instance().addProtocol("Исполнение ИОК было прервано.");
		}

		LOGSMODEL::Instance().addProtocol("Аварийное снятие питания");
		Evaluator* ev = ITCObject::Instance().getAutoExecThread().getEvaluator();
		ev->connectToIbep(0,0);
		ev->disconnectNotSwitchedBus(0,0);
		//QScriptEngine eng;
		//ITCObject::Instance().getAutoExecThread().getEvaluator()->connectVarsToEngine(&eng);
		

		//ITCObject::Instance().evalProgram("ПОДКЛ_К_ИБЭП(); ОТКЛ_НЕКОММУТ_БС(); ОТКЛ_ИБЭП();");
		/*if(need_direct_exec)
		{
			//ITCObject::Instance().getAutoExecThread().getEvaluator()->setEngine(&eng);
			ITCObject::Instance().evalProgram("ПОДКЛ_К_ЦВК(); ПОДКЛ_К_ИБЭП(); ОТКЛ_КОММУТ_БС(); ОТКЛ_НЕКОММУТ_БС(); ОТКЛ_ИБЭП(); ОТКЛ_ЦВК()");
		}
		else
			ITCObject::Instance().directEvalFile("аварийное_выключение.js", &eng);*/

		em_btn->setEnabled(true);
		em_btn->setIcon(QIcon(":images/emergency_pop.png"));
	}
	CATCH_EXCEPTION("ConfigDialog::emergency_btn_pressed()");
}

void ConfigDialog::closeEvent(QCloseEvent *ev)
{
	try
	{
		//Trace T("ConfigDialog::closeEvent");
		bool close_flag = true;

		if(block_testing)
		{
			QString cur_exe =  (ITCObject::Instance().getCurrentThreadMode() == ExecParams::DM) 
								? "процесса" : "оператора";
			close_flag = instruments::showSimpleMsg("Закрытие приложения", QString("Вы уверены "\
							"что хотите прервать выполнение %1 \nи закрыть программу?")
							.arg(cur_exe));
		}
		if(!close_flag)
			return ev->ignore();

		LOGSMODEL::Instance().addProtocol("Закрытие приложения оператором");

		bool flag;
		emit closeEditorFiles(flag);
		ITCObject::Instance().getAutoExecThread().getEvaluator()->abortAll();
		(flag) ? ev->accept() : ev->ignore();
	}
	CATCH_EXCEPTION("ConfigDialog::closeEvent()");
}

void ConfigDialog::showToastMsg(QString device, QString state)
{
	try
	{
		//Trace T(QString("ConfigDialog::showToastMsg device %1 state %2").arg(device).arg(state).toStdString());
		MyToastMsg* mtm = new MyToastMsg(parentForToastMsg);
		if (device.contains("БКУПИ"))
			ITCObject::Instance().set_bkupi_on(state.contains("ВКЛЮЧЕНО"));
		mtm->startShow(device, state);
	}
	CATCH_EXCEPTION("ConfigDialog::showToastMsg()");
}

void ConfigDialog::changeToastMsgParent(QWidget* _parent)
{
	//Trace T("ConfigDialog::changeToastMsgParent");
	parentForToastMsg = (_parent == NULL) ? this : _parent;
}

void ConfigDialog::changeLoginFlag(bool login_flag)
{
	//Trace T(QString("ConfigDialog::changeLoginFlag login_flag %1").arg(login_flag).toStdString());
	askLogin = login_flag;
}

void ConfigDialog::blockPages(bool blocked)
{
	//Trace T(QString("ConfigDialog::blockPages blocked %1").arg(blocked).toStdString());
	std::bitset<3> block_flags = 0;
	block_testing = blocked;
	if(blocked)
	{
		switch(ui.getCurrentPage())
		{
			case confdlg_ui::AUTO_PAGE	 : block_flags = 3;	break;//011
			case confdlg_ui::DIALOG_PAGE : block_flags = 5; break;//101
			case confdlg_ui::EDITOR_PAGE : block_flags = 6;	break;//110
		}
	}
	ui.blockPageExe<AutoPage>(confdlg_ui::AUTO_PAGE, block_flags.at(2));
	ui.blockPageExe<DialogPage>(confdlg_ui::DIALOG_PAGE, block_flags.at(1));
	ui.blockPageExe<EditorPage>(confdlg_ui::EDITOR_PAGE, block_flags.at(0));
}

