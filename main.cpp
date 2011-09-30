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
	img.getDialog()->show();
	
	MKPASTATE::Instance().defaultData();
	
	commonLib::MonAppl monitorchik;
	QString con_str;
	if(argc==3)
	{	
		con_str = QString(argv[2]);
	}
	con_str += QString("{e05be27a-d9b9-4898-9589-5008b0cbed55}");
#ifdef FAST_CONNECT_MONITOR
	monitorchik.setControl(con_str);
#endif
	while(monitorchik.isNull())
	{
		if(monitorchik.isNull())
		{
			ask_reconnect a(0, "монитор");
			a.exec();
			if(a.result() == QDialog::Rejected)
				break;
			if(a.result() == 2)
				return 0;
		}
		monitorchik.setControl(con_str);
	}

	img.setLabelText(" Поиск сервера...");
	if(!monitorchik.isNull())
	{
		MKPASTATE::Instance().SetModuleState("МКО-0","МОН");
		MKPASTATE::Instance().SetModuleState("МКО-1","МОН");
	}
	QObject::connect(&monitorchik,SIGNAL(toLog(QString)),&ITCObject::Instance(),SLOT(toLogs(QString)));

	QString fileName = QCoreApplication::applicationDirPath()+"/Directives/directive.xml";
	QString error_str = XMLReader::Instance().openFile(fileName);
	if(QString("SUCCESS!")!= error_str)
		QMessageBox::critical(0,"Ошибка загрузки списка директив!",error_str,QMessageBox::Ok);
	//Поток исполнения ждет пока не будет прочтен ХМЛ файл
	SetEvent(ITCObject::Instance().userThreadExec);

	Q_INIT_RESOURCE(configdialog);
	while(!ITCObject::Instance().allTryToConnectFinished())
	{
		QApplication::processEvents();
	}
	
	bool no_devices = false;
	if(!ITCObject::Instance().getServerConnectResult())
	{
		QMessageBox::critical(NULL,"Ошибка обнаружения ПУОП","Невозможно обратиться к функциям СПО МКПА на ПУОП.\nПроверьте питание на ПУОП, если питание подано, перезапустить службу сервера.", QMessageBox::Ok);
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
		init_dialog init;
		init.setWindowTitle(title);
		if(init.exec() == QDialog::Rejected)
			return 0;

		if(!MKPASTATE::Instance().tested)
			QMessageBox::warning(0, "Запуск без тестирования", "Запуск процессов без тестирования МКПА запрещен. Тестирование можно провести в любой момент нажатием на кнопку \"Протестировать МКПА\"");
	}
	ConfigDialog dialog;
	dialog.showMaximized();
	dialog.setWindowTitle(title);

	instruments::make_JSDescription();

	int ret_exe = app.exec();
	::CoUninitialize();
	return ret_exe;
}
