#include <QApplication>

#include "mod_testing/init_dialog.h"
#include "main_page/configdialog.h"

int main(int argc, char *argv[])
{
	QApplication app(argc, argv);

	QTextCodec::setCodecForCStrings(QTextCodec::codecForName("CP1251"));
    QTextCodec::setCodecForTr(QTextCodec::codecForName("CP1251"));
    QTextCodec::setCodecForLocale(QTextCodec::codecForName("CP1251"));

	AppServer& srv = TheServer::Instance();

	if(srv.isNull())
	{
		if(argc > 1)
			srv.setControl(argv[1]);
		if(srv.isNull())
		{
			QMessageBox::critical(NULL,"Ошибка обнаружения ПУОП","Невозможно обратиться к функциям СПО МКПА на ПУОП", QMessageBox::Ok);
			return -1;
		}
	}

    Q_INIT_RESOURCE(configdialog);

	init_dialog().exec();

	ConfigDialog dialog;
	dialog.showMaximized();
    
	return app.exec();
}
