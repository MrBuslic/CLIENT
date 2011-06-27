#include "init_dlg_ui.h"

init_dlg_ui::init_dlg_ui(QDialog* host) : host_widget(host)
{
}

init_dlg_ui::~init_dlg_ui()
{
}

void init_dlg_ui::setUpDialog()
{
    QFont font;
    font.setPointSize(11);
    font.setBold(true);
    font.setFamily(QString::fromUtf8("Arial"));
    host_widget->setFont(font);

	test_button = new QPushButton(host_widget);
	test_button->setText(QObject::tr("Протестировать МКПА"));
	test_button->setGeometry(QRect(50, 510, 181, 23));
	QObject::connect(test_button, SIGNAL(clicked()), host_widget, SLOT(test_mkpa()));


	init_button = new QPushButton(host_widget);
	init_button->setText(QObject::tr("Вход без тестирования"));
	init_button->setGeometry(QRect(450, 510, 181, 23));
	QObject::connect(init_button, SIGNAL(clicked()), host_widget, SLOT(no_test_mkpa()));

	test_options_button = new QPushButton(host_widget);
	test_options_button->setText(QObject::tr("Настроить"));
	test_options_button->setGeometry(QRect(250, 510, 181, 23));
	QObject::connect(test_options_button, SIGNAL(clicked()), host_widget, SLOT(test_options_mkpa()));

    host_widget->resize(700, 550);
    status_lab = new QLabel(host_widget);
    status_lab->setGeometry(10, 530, 371, 16);
    status_lab->setText(QObject::tr("Тестирование МКПА..."));
    status_lab->setHidden(true);

    progressBar = new QProgressBar(host_widget);
    progressBar->setGeometry(QRect(10, 505, 681, 23));
    progressBar->setHidden(true);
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
		//progressBar->setValue(0);
	}
}