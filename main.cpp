#include <QApplication>
#include "main_page/configdialog.h"
#include "mod_testing/init_dialog.h"
#include "startimage.h"
#include "tmp/modcompar.h"
#include "additional_thread/execThread.h"
#include "../xmlreader/myxmlreader.h"

int main(int argc, char *argv[])
{

	//HRESULT hr = ::CoInitializeEx(0,COINIT_MULTITHREADED); - убивает copy в Qscintilla O_o >_< >o<

	QApplication app(argc, argv);
	
	QTextCodec::setCodecForCStrings(QTextCodec::codecForName("UTF-8"));
    QTextCodec::setCodecForTr(QTextCodec::codecForName("UTF-8"));
    QTextCodec::setCodecForLocale(QTextCodec::codecForName("UTF-8"));

	//QMessageBox::warning(0,"КРАБ-ОТЛАДЧИК","\\/(^__^)\\/");
	QString title = "Клиентское приложение. ";
	QDir appDir(QCoreApplication::applicationDirPath());
	if(appDir.exists("PV.ver"))
	{
		QFile verFile(appDir.path()+"/PV.ver");
		if(verFile.open(QIODevice::Text|QIODevice::ReadOnly))
		{
			QTextStream in(&verFile);
			title += in.readLine(100);
		}
	}
	ITCObject::Instance().startThreads();
	ITCObject::Instance().writeServerConnectParam(argv[1]);
	
	MyLoadImage img;
	QObject::connect(&ITCObject::Instance(),SIGNAL(askReconnect(int*,QString)),&img,SLOT(slotAskReconnect(int*,QString)));
	QObject::connect(&ITCObject::Instance(),SIGNAL(userAccept(bool*,QString)),&img,SLOT(slotQueryOption(bool*,QString)));
	img.setLabelText(" Поиск сервера...");

	img.show();
	
	MKPASTATE::Instance().defaultData();


	ITCObject::Instance().setConnectToServer();
	while(!ITCObject::Instance().isConnectedToServer())
	{
		QApplication::processEvents();
		Sleep(50);
		if(ITCObject::Instance().getMainExecThread()->isFinished())
			return 0;
	}
	
	bool no_devices = false;
	if(!ITCObject::Instance().getServerConnectionResult())
	{
//		QMessageBox::critical(NULL,"Ошибка обнаружения ПУОП","Невозможно обратиться к функциям СПО МКПА на ПУОП.\nПроверьте питание на ПУОП, если питание подано, перезапустить службу сервера.", QMessageBox::Ok);
		no_devices = true;
	}else

		if(!ITCObject::Instance().getModules().count())
		{
			QMessageBox::warning(0,"Устройства не обнаружены","Устройства ПУОП не обнаружены.\nПроверьте питание на ПУОП, если питание подано, перезапустить службу сервера.");
			no_devices = true;
		}


	img.close();
	if(!no_devices)
	{
		init_dialog init;
		init.setWindowTitle(title);
		if(init.exec() == QDialog::Rejected)
			return 0;

		if(!MKPASTATE::Instance().tested)
			QMessageBox::warning(0, "Запуск без тестирования", "Запуск процессов без тестирования МКПА запрещен. Тестирование можно провести в любой момент нажатием на кнопку \"Протестировать МКПА\"");
	}

	QString fileName = QCoreApplication::applicationDirPath()+"/Directives/directive.xml";
	QString error_str = XMLReader::Instance().openFile(fileName);
	if(QString("SUCCESS!")!= error_str)
		QMessageBox::critical(0,"Ошибка загрузки списка директив!",error_str,QMessageBox::Ok);
	//Поток исполнения ждет пока не будет прочтен ХМЛ файл
	SetEvent(ITCObject::Instance().autoThreadExec);

	Q_INIT_RESOURCE(configdialog);

	
	ConfigDialog dialog;
	dialog.showMaximized();
	dialog.setWindowTitle(title);

	instruments::make_JSDescription();

	int ret_exe = app.exec();
	ITCObject::Instance().stopThreads();
	while(ITCObject::Instance().getMainExecThread()->isRunning())
	{
		Sleep(200);	
		QApplication::processEvents();
	}
	return ret_exe;
}
