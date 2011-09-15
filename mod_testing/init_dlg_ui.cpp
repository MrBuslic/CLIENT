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

	QString styleSheet("QDialog {background-image: url(\":/images/splash.png\");}");

    host_widget->setFont(instruments::firstFont());
	host_widget->setStyleSheet(styleSheet);
	QLabel* image = new QLabel();
	host_widget->setFixedSize(700,450);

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

	QGroupBox* grb = new QGroupBox;
	
	QVBoxLayout* v_layout2 = new QVBoxLayout(grb);

    status_lab = new QLabel("Тестирование МКПА...");
    status_lab->setHidden(true);

    progressBar = new QProgressBar;
    progressBar->setHidden(true);

	v_layout2->addWidget(progressBar);
	v_layout2->addWidget(status_lab);

	v_layout->addWidget(image);
	v_layout->addLayout(h_layout);
	v_layout->addLayout(v_layout2);
}

void init_dlg_ui::TestStarted(int num_modules)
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

void init_dlg_ui::NthTestFinished(int N,QString msg)
{
	if(N < progressBar->maximum())
	{
		status_lab->setText(msg);
		progressBar->setValue(N);
	}
	else
	{
		status_lab->hide();
		progressBar->setHidden(true);
		progressBar->setValue(progressBar->maximum());
		ITCObject::Instance().closeIniDial();
	}
}
void init_dlg_ui::deleteInitBtn()
{
	delete init_button;
}