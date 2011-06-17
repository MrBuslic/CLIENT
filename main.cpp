#include <QApplication>

#include "mod_testing/init_dialog.h"
#include "main_page/configdialog.h"

int main(int argc, char *argv[])
{
    Q_INIT_RESOURCE(configdialog);

    QTextCodec::setCodecForCStrings(QTextCodec::codecForName("CP1251"));
    QTextCodec::setCodecForTr(QTextCodec::codecForName("CP1251"));
    QTextCodec::setCodecForLocale(QTextCodec::codecForName("CP1251"));
    
	QApplication app(argc, argv);
	init_dialog().exec();

	ConfigDialog dialog;
	dialog.showMaximized();
    
	return app.exec();
}
