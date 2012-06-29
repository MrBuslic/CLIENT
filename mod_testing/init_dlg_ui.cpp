#include "init_dlg_ui.h"
#include "../common_functions/instruments.h"

init_dlg_ui::init_dlg_ui(QDialog* host) : host_widget(host)
{

}

init_dlg_ui::~init_dlg_ui()
{
}

void init_dlg_ui::setUpDialog()
{
	QVBoxLayout* v_layout = new QVBoxLayout(host_widget);

    host_widget->setFont(instruments::firstFont());
	host_widget->setStyleSheet("QDialog {background-image: url(\":/images/splash.png\");}");
	
	host_widget->setFixedSize(690,430);
	
	QHBoxLayout* h_layout = new QHBoxLayout;

	test_button = new QPushButton(host_widget);
	test_button->setText("Протестировать МКПА");

	QObject::connect(test_button, SIGNAL(clicked()), host_widget, SLOT(test_mkpa()));

	init_button = new QPushButton;
	init_button->setText("Вход без тестирования");
	QObject::connect(init_button, SIGNAL(clicked()), host_widget, SLOT(no_test_mkpa()));

	test_options_button = new QPushButton;
	test_options_button->setText("Настроить");
	QObject::connect(test_options_button, SIGNAL(clicked()), host_widget, SLOT(test_options_mkpa()));
	
	h_layout->addWidget(test_button);
	h_layout->addWidget(test_options_button);
	h_layout->addWidget(init_button);

    status_lab = new QLabel("Тестирование МКПА...");
	status_lab->setHidden(true);
	status_lab->setGraphicsEffect(instruments::getTextShadowEffect());
	status_lab->setWordWrap(true);

	progressBar = new QProgressBar;
    progressBar->setHidden(true);

	v_layout->addItem(new QSpacerItem(100,200,QSizePolicy::Minimum,QSizePolicy::Expanding));
	v_layout->addWidget(progressBar);
	v_layout->addWidget(status_lab);
	v_layout->addLayout(h_layout);
}

void init_dlg_ui::TestStarted(int num_modules)
{
	try
	{
		progressBar->setMaximum(num_modules);
	
		progressBar->show();
		test_button->hide();
		init_button->hide();
		test_options_button->hide();
		status_lab->setText("Тестирование МКПА ...");
		status_lab->show();
		QApplication::processEvents();
	}
	CATCH_EXCEPTION("init_dlg_ui::TestStarted()");
}

void init_dlg_ui::NthTestFinished(int N,QString msg)
{
	try
	{
		if(N >= progressBar->maximum())
		{
			status_lab->hide();
			progressBar->setHidden(true);
			QMetaObject::invokeMethod(&ITCObject::Instance(),"closeInit");
		}
		progressBar->setValue(N);
		setLogLabelText(msg);
		QApplication::processEvents();
	}
	CATCH_EXCEPTION("init_dlg_ui::NthTestFinished()");
}

void init_dlg_ui::deleteInitBtn()
{
	try
	{
		init_button->hide();
	}
	CATCH_EXCEPTION("init_dlg_ui::deleteInitBtn()");
}
