#include "configdialog.h"
#include "../pages/autopage.h"
#include "../pages/dialogpage.h"
#include "../pages/editorpage.h"
#include "../AppServer.h"
#include "../MKPA_state.h"
#include <QScriptEngine>
#include "../additional_thread/itc_object.h"
#include "../logindialog.h"

ConfigDialog::ConfigDialog(ClientOptions* options, QWidget* parent) 
	: QWidget(parent), ui(this), parentForToastMsg(this), askLogin(true), confirm_msg(true), block_testing(false)
{
	ui.setUpDialog(options);
	
	connect(&ITCObject::Instance(),	 SIGNAL(changemode(int)), this, SLOT(changeMode(int)));
	connect(&ITCObject::Instance(),  SIGNAL(updateSrvParams()), this, SLOT(returnSrvSettings()));
	connect(&ITCObject::Instance(),	 SIGNAL(makeToastMsg(QString, QString)), this, SLOT(showToastMsg(QString, QString)));
	
	if(!QFile::exists(options->path_settings_fname))
	{
		QString proc_path = instruments::fullPath(options->get(ClientOptions::PROCESSES).toString());
		options->setPath(ClientOptions::CUR_IOK_PATH, proc_path);
		options->setPath(ClientOptions::CUR_DIALOG_PATH, proc_path);
		options->setPath(ClientOptions::CUR_PROT_PATH, QCoreApplication::applicationDirPath());
	}
	ITCObject::Instance().getModulesStatus();
	ui.changeLogsVisiable(confdlg_ui::AUTO_PAGE, true);
}

void ConfigDialog::changePage(QListWidgetItem *current, QListWidgetItem *previous)
{
	try
	{
		if (!current)
			current = previous;
		int prev_page = (previous) ? previous->data(Qt::UserRole).toInt() : confdlg_ui::AUTO_PAGE;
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
		if(current != previous)
		{
			ui.changeLogsVisiable(confdlg_ui::pages(prev_page), false);
			ui.changeLogsVisiable(confdlg_ui::pages(cur_page), true);
		}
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
		ITCObject::Instance().setCurrentThreadMode(static_cast<ExecParams::threadMode>(exe_mode));
		switch(exe_mode)
		{
			case ExecParams::DM:
			{
				emit fromAMMode();
				instruments::changeModeMsg("Переход в диалоговый режим");
				ui.goToPage(confdlg_ui::DIALOG_PAGE);
			}
			break;
			case ExecParams::AM : ui.goToPage(confdlg_ui::AUTO_PAGE);  break;
			case ExecParams::ED :ui.goToPage(confdlg_ui::EDITOR_PAGE); break;
		}
		blockPages(true);
	}
	CATCH_EXCEPTION("ConfigDialog::changeMode()");
}

void ConfigDialog::toPage(int page_ind)
{
	ui.goToPage(static_cast<confdlg_ui::pages>(page_ind));
}

void ConfigDialog::returnSrvSettings()
{
	block_testing = false;
	initTest();
	block_testing = true;
}

void ConfigDialog::initTest()
{
	try
	{
		if(block_testing)
		{
			QMessageBox::critical(0, "Ошибка тестирования устройтсв", "Тестирование устройств во время исполнения заперещено");
			return;
		}
		ITCObject::Instance().updateModuleList();
		init_dialog iniDlg;
		iniDlg.hideInitBtn();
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
		QPushButton* em_btn = ui.getEmergencyButton();
		em_btn->setIcon(QIcon(":images/emergency_push.png"));
		QApplication::processEvents();

		if(!instruments::showAdvanceMsg(MKPASTATE::Instance().isTested(), confirm_msg, "Вы уверены что хотите продолжить аварийный останов?"))
			return;

		em_btn->setEnabled(false);
		ExecParams::threadMode cur_th_mode = ITCObject::Instance().getCurrentThreadMode();
		ITCObject::Instance().getAutoExecThread().getEvaluator()->abortAll();

		if((cur_th_mode == ExecParams::ED)  || (cur_th_mode == ExecParams::AM)) 
			emit closeUserDialogs();

		ITCObject::Instance().execCommand("ОТКЛ_ИБП()");

		em_btn->setEnabled(true);
		em_btn->setIcon(QIcon(":images/emergency_pop.png"));
	}
	CATCH_EXCEPTION("ConfigDialog::emergency_btn_pressed()");
}

void ConfigDialog::closeEvent(QCloseEvent *ev)
{
	bool flag;
	emit closeEditorFiles(flag);
	(flag) ? ev->accept() : ev->ignore();
}

void ConfigDialog::showToastMsg(QString device, QString state)
{
	try
	{
		MyToastMsg* mtm = new MyToastMsg(parentForToastMsg);
		mtm->startShow(device, state);
	}
	CATCH_EXCEPTION("ConfigDialog::showToastMsg()");
}

void ConfigDialog::changeToastMsgParent(QWidget* _parent)
{
	parentForToastMsg = (_parent == NULL) ? this : _parent;
}

void ConfigDialog::changeLoginFlag(bool login_flag)
{
	askLogin = login_flag;
}

void ConfigDialog::blockPages(bool blocked)
{
	std::bitset<3> block_flags = 0;
	block_testing = blocked;
	if(blocked)
	{
		switch(ui.getCurrentPage())
		{
			case confdlg_ui::AUTO_PAGE	 : block_flags = 3;	break;//011
			case confdlg_ui::DIALOG_PAGE : block_flags = 5; break;//101
			case confdlg_ui::EDITOR_PAGE : block_flags = 7;	break;//111
		}
	}
	ui.blockPageExe<AutoPage>(confdlg_ui::AUTO_PAGE, block_flags.at(2));
	ui.blockPageExe<DialogPage>(confdlg_ui::DIALOG_PAGE, block_flags.at(1));
	ui.blockPageExe<EditorPage>(confdlg_ui::EDITOR_PAGE, block_flags.at(0));
}

void ConfigDialog::makeConnectsToRemoteController(QObject* rem_ctrl)
{
	QWidget* auto_page_widg = ui.getPageWidget(confdlg_ui::AUTO_PAGE);
	//QWidget* options_page_widg = ui.getPageWidget(confdlg_ui::OPTIONS_PAGE);

	//connect(rem_ctrl, SIGNAL(remoteState(QString& stateStr, int& res)), ???, SLOT());
	//connect(rem_ctrl,  SIGNAL(remoteResetState(int& res)), ???, SLOT());
	connect(rem_ctrl, SIGNAL(remoteShowMsg(QString, QStringList, int&, int&)), auto_page_widg, SLOT(remoteShowMsg(QString, QStringList, int&, int&)));
	connect(rem_ctrl, SIGNAL(remoteAddProcess(QString, int, int&)), auto_page_widg, SLOT(remoteAddProcess(QString, int, int&)));
	connect(rem_ctrl, SIGNAL(remoteStartExec(int&)), auto_page_widg, SLOT(remoteStartExec(int&)));
	connect(rem_ctrl, SIGNAL(remotePauseExec(int&)), auto_page_widg, SLOT(remotePauseExec(int&)));
	connect(rem_ctrl, SIGNAL(remoteContinueExec(int&)), auto_page_widg, SLOT(remoteContinueExec(int&)));
	connect(rem_ctrl, SIGNAL(remoteStopExec(int&)), auto_page_widg, SLOT(remoteStopExec(int&)));
	//connect(rem_ctrl, SIGNAL(remoteLoadPoCBK(QString, QString, QString, int&)), options_page_widg, SLOT());
	//connect(rem_ctrl, SIGNAL(remoteComparePoCBK(QString, QString, QString, int&)), auto_page_widg, SLOT());
}