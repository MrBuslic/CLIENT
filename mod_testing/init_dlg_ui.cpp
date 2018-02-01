#include "init_dlg_ui.h"
#include "../common_functions/instruments.h"
#include "../MKPA_state.h"

init_dlg_ui::init_dlg_ui(QDialog* host) : host_widget(host)
{

}

init_dlg_ui::~init_dlg_ui()
{
	delete test_res_model;
}

void init_dlg_ui::setUpDialog()
{
	//Trace T("init_dlg_ui::setUpDialog");
	QVBoxLayout* v_layout = new QVBoxLayout(host_widget);

    host_widget->setFont(instruments::mainFont());
	host_widget->setStyleSheet("QDialog {background-image: url(\":/images/splash.png\");}");
	
	host_widget->setFixedSize(690, 430);
	
	QHBoxLayout* h_layout = new QHBoxLayout;

	QFont font;
	font.setPointSize(32);
    font.setBold(true);
    font.setFamily(QString::fromUtf8("Arial"));

	center_label = new QLabel("<font color='white'>ОАО \"КОРПОРАЦИЯ \n\"КОМЕТА\"</font>");
	center_label->setAttribute(Qt::WA_NoSystemBackground);
	center_label->setFont(font);
	
	test_button = new QPushButton(host_widget);
	test_button->setText("Протестировать МКПА");
	test_button->setFont(instruments::mainFont());

	QObject::connect(test_button, SIGNAL(clicked()), host_widget, SLOT(test_mkpa()));

	init_button = new QPushButton;
	init_button->setText("Вход без тестирования");
	init_button->setFont(instruments::mainFont());
	
	QObject::connect(init_button, SIGNAL(clicked()), host_widget, SLOT(no_test_mkpa()));

	test_options_button = new QPushButton;
	test_options_button->setText("Настроить");
	test_options_button->setFont(instruments::mainFont());

	QObject::connect(test_options_button, SIGNAL(clicked()), host_widget, SLOT(test_options_mkpa()));
	
	h_layout->addWidget(test_button);
	h_layout->addWidget(test_options_button);
	h_layout->addWidget(init_button);

	test_res_model = new QStandardItemModel;
	test_res_view = new QListView;
	test_res_view->setModel(test_res_model);
	test_res_view->setFont(instruments::mainFont());
	test_res_view->setFixedHeight(220);
	test_res_view->setFixedWidth(660);
	test_res_view->setAutoScroll(true);
	test_res_view->setSelectionMode(QAbstractItemView::SingleSelection);
	test_res_view->setWordWrap(true);
	test_res_view->hide();

	progressBar = new QProgressBar;
    progressBar->setHidden(true);
	progressBar->setFixedWidth(660);
	progressBar->setTextVisible(false);
	QSpacerItem * spacer = new QSpacerItem(10, 20, QSizePolicy::Minimum,QSizePolicy::Expanding);
	QSpacerItem * spacer2 = new QSpacerItem(10, 20, QSizePolicy::Minimum,QSizePolicy::Expanding);
	v_layout->addItem(spacer);
	v_layout->addWidget(center_label, 0 , Qt::AlignVCenter);
	v_layout->addItem(spacer2);
	v_layout->addWidget(test_res_view, 0, Qt::AlignBottom | Qt::AlignHCenter);
	v_layout->addWidget(progressBar, 0, Qt::AlignBottom | Qt::AlignHCenter);
	v_layout->addLayout(h_layout);

	QObject::connect(&ITCObject::Instance(), SIGNAL(testDevicesFinished()), 
					 host_widget,			 SLOT(testFinishedSlot()));
}

void init_dlg_ui::addTestLog(const QString& text)
{
	//Trace T(QString("init_dlg_ui::addTestLog text %1").arg(text).toStdString());
	QStandardItem* item = new QStandardItem(text);
	item->setEditable(false);
	test_res_model->appendRow(item);
	test_res_view->scrollToBottom();
}


void init_dlg_ui::TestStarted(int num_modules)
{
	try
	{
		//Trace T(QString("init_dlg_ui::TestStarted num_modules %1").arg(num_modules).toStdString());
		progressBar->setMaximum(num_modules);
		progressBar->show();
		test_button->hide();
		init_button->hide();
		test_options_button->hide();
		center_label->clear();
		QApplication::processEvents();
		addTestLog("Тестирование МКПА...");
		test_res_view->show();
		QApplication::processEvents();
	}
	CATCH_EXCEPTION("init_dlg_ui::TestStarted()");
}

void init_dlg_ui::NthTestFinished(int N, QString msg)
{
	try
	{
		//Trace T(QString("init_dlg_ui::NthTestFinished N %1 msg %2").arg(N).arg(msg).toStdString());
		progressBar->setValue(N);
		addTestLog(msg);
		QApplication::processEvents();
	}
	CATCH_EXCEPTION("init_dlg_ui::NthTestFinished()");
}
bool init_dlg_ui::initBtnIsHide()
{
	//Trace T("init_dlg_ui::initBtnIsHide");
	return init_button->isHidden();
}
void init_dlg_ui::deleteInitBtn()
{
	try
	{
		//Trace T("init_dlg_ui::deleteInitBtn");
		init_button->hide();
	}
	CATCH_EXCEPTION("init_dlg_ui::deleteInitBtn()");
}

void init_dlg_ui::testFinished()
{
	test_res_view->hide();
	progressBar->setHidden(true);
	QMetaObject::invokeMethod(&ITCObject::Instance(),"closeInit");
	test_button->show();
	test_options_button->show();
	if(ITCObject::Instance().hasDevices())
		MKPASTATE::Instance().setTestState(true);
	LOGSMODEL::Instance().addProtocol(QString("Тестирование завершено. %1 %2")
							.arg(ITCObject::Instance().getTime(true))
							.arg(QDate::currentDate().toString("dd.MM.yyyy")));

}