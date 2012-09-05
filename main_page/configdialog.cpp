#include "configdialog.h"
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
	
	connect(&ITCObject::Instance(),	 SIGNAL(changemode(bool)),				 this, SLOT(changeMode(bool)));
	connect(ui.getSGTestButton(),	 SIGNAL(clicked()),						 this, SLOT(initTest()));
	connect(ui.getEmergencyButton(), SIGNAL(pressed()),						 this, SLOT(emergency_btn_pressed()));
	connect(ui.getEmergencyButton(), SIGNAL(released()),					 this, SLOT(emergency_btn_released()));
	connect(&ITCObject::Instance(),	 SIGNAL(makeToastMsg(QString, QString)), this, SLOT(showToastMsg(QString, QString)));
	
	if(!QFile::exists(options->path_settings_fname))
	{
		QString proc_path = instruments::fullPath(options->get(ClientOptions::PROCESSES).toString());
		options->setPath(ClientOptions::CUR_IOK_PATH, proc_path);
		options->setPath(ClientOptions::CUR_DIALOG_PATH, proc_path);
		options->setPath(ClientOptions::CUR_PROT_PATH, QCoreApplication::applicationDirPath());
	}
	ITCObject::Instance().getModulesStatus();
}
/*ConfigDialog::~ConfigDialog()
{
}*/

void ConfigDialog::changePage(QListWidgetItem *current, QListWidgetItem *previous)
{
	try
	{
		if (!current)
			current = previous;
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
			case confdlg_ui::DIALOG_PAGE:  emit focusToTree();		 break;
			case confdlg_ui::AUTO_PAGE:	   emit updateTree();		 break;
			case confdlg_ui::ARCHIVE_PAGE: emit updateArchiveList(); break;
			case confdlg_ui::OPTIONS_PAGE: emit updateOptions();	 break;

		}
	}
	CATCH_EXCEPTION("ConfigDialog::changePage()");
}

void ConfigDialog::changeMode(bool isAM)
{
	try
	{
		QString text;
		if(!isAM)
		{
			emit retBtnStatus(true);
			emit fromAMMode();
			instruments::changeModeMsg("Переход в диалоговый режим");
		}
		ui.setAutoPageEnable(isAM);
		ui.goToPage(isAM ? confdlg_ui::AUTO_PAGE : confdlg_ui::DIALOG_PAGE);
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

		ITCObject::Instance().writeStructure("ОТКЛ_ИБП","OTKL_IBP()", QVariantList(), QStringList(), true);
		ITCObject::Instance().getMainExecThread()->exe();
	}
	CATCH_EXCEPTION("ConfigDialog::emergency_btn_pressed()");
}

void ConfigDialog::emergency_btn_released()
{
	ui.getEmergencyButton()->setIcon(QIcon(":images/emergency_pop.png"));
}

void ConfigDialog::closeEvent(QCloseEvent *event)
{
	bool flag;
	emit closeEditorFiles(flag);
	(flag) ? event->accept() : event->ignore();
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