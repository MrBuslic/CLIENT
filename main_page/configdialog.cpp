#include "configdialog.h"
#include "../pages/autopage.h"
#include "../pages/dialogpage.h"
#include "../pages/editorpage.h"
#include "../AppServer.h"
#include "../MKPA_state.h"
#include "../mod_testing/init_dialog.h"
#include <QScriptEngine>
#include "../additional_thread/execThread.h"
#include "../logindialog.h"

ConfigDialog::ConfigDialog(ClientOptions* options, QWidget* parent) 
	: QWidget(parent), ui(this), parentForToastMsg(this), askLogin(true)
{
	ui.setUpDialog(options);
	
	connect(&ITCObject::Instance(),	 SIGNAL(changemode(int)), this, SLOT(changeMode(int)));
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
		ExecParams::threadMode prev_mode = ITCObject::Instance().getCurrentThreadMode();
		ITCObject::Instance().setCurrentThreadMode(static_cast<ExecParams::threadMode>(exe_mode));
		switch(exe_mode)
		{
			case ExecParams::DM:
			{
				emit retBtnStatus(true);
				emit fromAMMode();
				instruments::changeModeMsg("Переход в диалоговый режим");
				ui.goToPage(confdlg_ui::DIALOG_PAGE);
				ui.blockPageExe<AutoPage>(confdlg_ui::DIALOG_PAGE, true);
				(prev_mode == ExecParams::AM) ? ui.blockPageExe<AutoPage>(confdlg_ui::AUTO_PAGE, false) 
											  :	ui.blockPageExe<EditorPage>(confdlg_ui::EDITOR_PAGE, false);
			}
			break;
			case ExecParams::AM :
			{
				ui.blockPageExe<AutoPage>(confdlg_ui::AUTO_PAGE, true);
				ui.goToPage(confdlg_ui::AUTO_PAGE);
			}
			break;
			case ExecParams::ED :
			{
				ui.blockPageExe<AutoPage>(confdlg_ui::EDITOR_PAGE, true);
				ui.goToPage(confdlg_ui::EDITOR_PAGE);
			}
		}
	}
	CATCH_EXCEPTION("ConfigDialog::changeMode()");
}

void ConfigDialog::toPage(int page_ind)
{
	ui.goToPage(static_cast<confdlg_ui::pages>(page_ind));
}

void ConfigDialog::initTest()
{
	try
	{
		ITCObject::Instance().updateModuleList();
		init_dialog iniDlg;
		iniDlg.hideInitBtn();
		iniDlg.exec();
		ITCObject::Instance().getModulesStatus();
	}
	CATCH_EXCEPTION("ConfigDialog::initTest()");
}

void ConfigDialog::emergency_btn_pressed()
{
	try
	{
		ui.getEmergencyButton()->setIcon(QIcon(":images/emergency_push.png"));
		QApplication::processEvents();

		bool confirm_msg = true;
		if(!instruments::showAdvanceMsg(MKPASTATE::Instance().isTested(), confirm_msg, "Вы уверены что хотите продолжить аварийный останов?"))
			return;

		if(ITCObject::Instance().getCurrentThreadMode() == ExecParams::AM)
		{
			ITCObject::Instance().getAutoExecThread().getEngine()->abortEvaluation();
			ITCObject::Instance().setCurrentThreadMode(ExecParams::DM);
			emit closeUserDialogs();
		}
		ITCObject::Instance().writeStructure(ExecParams("ОТКЛ_ИБП","OTKL_IBP()", ExecParams::DM, QVariantList(), QStringList(), true));
		ITCObject::Instance().getMainExecThread()->exe();
	}
	CATCH_EXCEPTION("ConfigDialog::emergency_btn_pressed()");
}

void ConfigDialog::emergency_btn_released()
{
	ui.getEmergencyButton()->setIcon(QIcon(":images/emergency_pop.png"));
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

void ConfigDialog::blockPages(bool enabled)
{
	switch(ui.getCurrentPage())
	{
		case confdlg_ui::DIALOG_PAGE :
		{
			ui.blockPageExe<AutoPage>(confdlg_ui::AUTO_PAGE, enabled);
			ui.blockPageExe<EditorPage>(confdlg_ui::EDITOR_PAGE, enabled);
		}
		break;
		case confdlg_ui::AUTO_PAGE :
		{
			ui.blockPageExe<DialogPage>(confdlg_ui::DIALOG_PAGE, enabled);
			ui.blockPageExe<EditorPage>(confdlg_ui::EDITOR_PAGE, enabled);
		}
		break;
		case confdlg_ui::EDITOR_PAGE :
		{
			ui.blockPageExe<DialogPage>(confdlg_ui::AUTO_PAGE, enabled);
			ui.blockPageExe<AutoPage>(confdlg_ui::DIALOG_PAGE, enabled);
		}
	}
}