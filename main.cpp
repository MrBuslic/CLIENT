#include <QApplication>
#include <windows.h>
#include "main_page/configdialog.h"
#include "mod_testing/init_dialog.h"
#include "startimage.h"
#include "tmp/modcompar.h"
#include "additional_thread/execThread.h"
#include "../xmlreader/myxmlreader.h"



int main(int argc, char *argv[])
{
	//HRESULT hr = ::CoInitializeEx(0,COINIT_MULTITHREADED); - убивает copy в Qscintilla O_o >_< >o<
	::CoInitialize(0);

	QApplication app(argc, argv);

	QTextCodec::setCodecForCStrings(QTextCodec::codecForName("CP1251"));
    QTextCodec::setCodecForTr(QTextCodec::codecForName("UTF-8"));
    QTextCodec::setCodecForLocale(QTextCodec::codecForName("CP1251"));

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

	ITCObject::Instance().writeServerConnectParam(argv[1]);

	MyLoadImage img;

	img.setLabelText(" Поиск сервера...");

	img.getDialog()->show();
	
	MKPASTATE::Instance().defaultData();


	ITCObject::Instance().setConnectToServer();
	while(!ITCObject::Instance().isConnectedToServer())
	{
		QApplication::processEvents();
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


	img.getDialog()->close();
	if(!no_devices)
	{
		ITCObject::Instance().getMainExecThread()->make_connections();
		QObject::connect(ITCObject::Instance().getMainExecThread(),SIGNAL(toProtocols(QString)),&ITCObject::Instance(),SLOT(toProtocols(QString)));
		QObject::connect(ITCObject::Instance().getMainExecThread(),SIGNAL(toLogs(QString)),&ITCObject::Instance(),SLOT(toLogs(QString)));
		//QObject::connect(ITCObject::Instance().getMainExecThread(),SIGNAL(emitAskReconnect(int&, QString)),&ITCObject::Instance(),SLOT(slotAskReconnect(int&, QString)));
		//QString ghg = ITCObject::Instance().getMainExecThread()->get_srv()->time_stamp();
		//QString ftf = ITCObject::Instance().getMainExecThread()->get_str();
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
	::CoUninitialize();
	return ret_exe;
}
