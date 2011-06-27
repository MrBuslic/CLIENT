#include <QApplication>
#include <windows.h>

#include "mod_testing/init_dialog.h"
#include "main_page/configdialog.h"

class MyThread: public QThread
{
public:
	MyThread(QObject* parent = 0):QThread(parent){};
	~MyThread(){};
	QString err_msg;
	void run()
	{	
		CoInitialize(NULL);
		{
			
		}
		//CoUninitialize();
	}
	
};

int main(int argc, char *argv[])
{
	QApplication app(argc, argv);

	QTextCodec::setCodecForCStrings(QTextCodec::codecForName("CP1251"));
    QTextCodec::setCodecForTr(QTextCodec::codecForName("CP1251"));
    QTextCodec::setCodecForLocale(QTextCodec::codecForName("CP1251"));

	QDialog* startDialog = new QDialog;
	startDialog->setFixedSize(350,150);
	
	QVBoxLayout * v_layout = new QVBoxLayout(startDialog);
	
	QFont font;
	font.setPointSize(15);
	font.setBold(true);
	font.setFamily(QString::fromUtf8("Arial"));

	QLabel* lab = new QLabel(" Поиск сервера...");
	lab->setFont(font);
	lab->setWordWrap(true);
	lab->setFixedWidth(150);

	QLabel* label = new QLabel;

	QMovie *movie = new QMovie("images/loading.gif");
	label->setMovie(movie);
	movie->start();

	v_layout->addWidget(lab);
	v_layout->addWidget(label);

	startDialog->setWindowOpacity(0.5);
	
	//MyThread* th = new MyThread(&app);

	//QObject::connect(th,SIGNAL(finished()),startDialog,SLOT(accept()));
	//th->start();

	startDialog->show();

	/*if(th->err_msg!="")
		QMessageBox::critical(NULL,"Ошибка обнаружения ПУОП",th->err_msg, QMessageBox::Ok);*/
	QApplication::processEvents();
	AppServer& srv = TheServer::Instance();
	if(srv.isNull())
	{
		//if(argc > 1)
		srv.setControl("sham:sham@172.16.0.209/{B50A71DB-C4A7-4551-8D14-49983566AFEE}");
			//srv.setControl(argv[1]);
		if(srv.isNull())
			QMessageBox::critical(NULL,"Ошибка обнаружения ПУОП","Невозможно обратиться к функциям СПО МКПА на ПУОП", QMessageBox::Ok);
	}
	startDialog->close();
	Q_INIT_RESOURCE(configdialog);

	init_dialog().exec();
	ConfigDialog dialog;
	dialog.showMaximized();

	CoUninitialize();

	return app.exec();
}
