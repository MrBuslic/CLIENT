#include <QApplication>
#include <windows.h>
#include "main_page/configdialog.h"
#include "mod_testing/init_dialog.h"
#include "startimage.h"
#include "tmp/modcompar.h"
#include "additional_thread/execThread.h"
#include "../xmlreader/myxmlreader.h"

HANDLE dialogModeEvent = CreateEventA(0,true,false,"DialogModeExecThread");
HANDLE autoModeEvent = CreateEventA(0,true,false,"AutoModeExecThread");
HANDLE backToAutoModeEvent = CreateEventA(0,true,false,"stopAutoModeEvent");

DialogModeExecThread d_th; 
AutoModeExecThread a_th;


int main(int argc, char *argv[])
{

	QApplication app(argc, argv);

	QTextCodec::setCodecForCStrings(QTextCodec::codecForName("CP1251"));
    QTextCodec::setCodecForTr(QTextCodec::codecForName("UTF-8"));
    QTextCodec::setCodecForLocale(QTextCodec::codecForName("CP1251"));
	MyLoadImage img;
	img.getDialog()->show();
	AppServer& srv = TheServer::Instance();
	
	

	QApplication::processEvents();

	if(srv.isNull())
	{
		//srv.setControl("sham:sham@172.16.0.209/{B50A71DB-C4A7-4551-8D14-49983566AFEE}");
		if(argc > 1)
			srv.setControl(argv[1]);
		if(srv.isNull())
			QMessageBox::critical(NULL,"Ошибка обнаружения ПУОП","Невозможно обратиться к функциям СПО МКПА на ПУОП", QMessageBox::Ok);
	}
	
	img.getDialog()->close();
	
	QString fileName ="Directives/directive.xml";
	QString error_str = XMLReader::Instance().openFile(fileName);
	if(QString("SUCCESS!")!= error_str)
		QMessageBox::critical(0,"Ошибка загрузки списка директив!",error_str,QMessageBox::Ok);


	
	a_th.start();
	d_th.start();
	

	Q_INIT_RESOURCE(configdialog);

	if(init_dialog().exec() == QDialog::Rejected)
		QMessageBox::warning(0, "Запуск без тестирования", "Запуск процессов без тестирования МКПА запрещен. Тестирование можно провести в любой момент нажатием на кнопку \"Протестировать МКПА\"");
	
	ConfigDialog dialog;
	dialog.showMaximized();
	QObject::connect(&a_th,SIGNAL(changeMode(QString)),&dialog,SLOT(toPage(QString)));

	instruments::make_JSDescription();
	

	int out = app.exec();
	d_th.stopThread();
	a_th.stopThread();
	return 	out;
}
