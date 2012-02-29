#include <QApplication>
#include "main_page/configdialog.h"
#include "mod_testing/init_dialog.h"
#include "startimage.h"
#include "tmp/modcompar.h"
#include "additional_thread/execThread.h"
#include "xmlreader/myxmlreader.h"

int main(int argc, char *argv[])
{

	//HRESULT hr = ::CoInitializeEx(0,COINIT_MULTITHREADED); - убивает copy в Qscintilla O_o >_< >o< :]

	QApplication app(argc, argv);

	QTextCodec::setCodecForCStrings(QTextCodec::codecForName("UTF-8"));
    QTextCodec::setCodecForTr(QTextCodec::codecForName("UTF-8"));
    QTextCodec::setCodecForLocale(QTextCodec::codecForName("UTF-8"));

	//	QMessageBox::warning(0,"ХРЕН ТЕ, А НЕ ПОШАГОВАЯ ОТЛАДКА!","/(___.___)\\"); //Убивает пошаговую отладку О_О -____- 
	QString title = "Клиентское приложение. ";
	QDir appDir(QCoreApplication::applicationDirPath());
	//Чтение версии клиента из файла
	/////////////////////////////////////////////////////////////////

	if(appDir.exists("PV.ver"))
	{
		QFile verFile(appDir.path()+"/PV.ver");
		if(verFile.open(QIODevice::Text|QIODevice::ReadOnly))
		{
			QTextStream in(&verFile);
			title += in.readLine(100);
		}
	}

	if(!QFile::exists(instruments::getClientSettingsFilePath()))
		instruments::makeDefaultClientSettings();

	/////////////////////////////////////////////////////////////////
	QSettings mon_set_rus("Cometa", "СПО МКПА для БКУПИ");
	QString srv_addr = mon_set_rus.value("IP_srv").toString();
	QString srv2_addr = mon_set_rus.value("IP_srv2").toString();
	QString arbiter_addr = mon_set_rus.value("IP_arb").toString();

	/*Запускает 3 потока:
	 * 1) поток атоматического режима
	 * 2) поток диалогового режима
	 * 3) поток исполнения директив
	 */
	if(argc != 4)
	{
		ITCObject::Instance().writeServerConnectParam(srv_addr);//"");//Для отладки
		ITCObject::Instance().writeServer2ConnectParam(srv2_addr);//"");//Для отладки
	}
	else
	{
		ITCObject::Instance().writeServerConnectParam(argv[1]);
		ITCObject::Instance().writeServer2ConnectParam(argv[2]);
	}

	//ITCObject::Instance().writeArbiterAddress("172.16.0.120:27017");//ТЕСТ БД

	ITCObject::Instance().startThreads();
	//Отображение подключения сервера
	/////////////////////////////////////////////////////
	MyLoadImage img;
	QObject::connect(&ITCObject::Instance(),SIGNAL(askReconnect(int*,QString)),&img,SLOT(slotAskReconnect(int*,QString)));
	QObject::connect(&ITCObject::Instance(),SIGNAL(userAccept(bool*,QString)),&img,SLOT(slotQueryOption(bool*,QString)));
	img.setLabelText(" Поиск сервера...");

	img.show();
	/////////////////////////////////////////////////////

	//Установка отображения начального состояния устройств
	MKPASTATE::Instance().defaultData();

	//Попытка подключения к серверам и ожидание ответа
	//////////////////////////////////////////////////////
	ITCObject::Instance().setConnectToServer();
	while(!ITCObject::Instance().isConnectedToServer())
	{
		QApplication::processEvents();
		Sleep(50);//todo В настройки
		if(ITCObject::Instance().getMainExecThread()->isFinished())
			return 0;
	}
	//////////////////////////////////////////////////////

	img.close();

	bool has_devices = ITCObject::Instance().hasDevices();

	if( ITCObject::Instance().getServerConnectionResult() && !has_devices)
		QMessageBox::warning(0,"Устройства не обнаружены","Устройства ПУОП не обнаружены.\nПроверьте питание на ПУОП, если питание подано, перезапустить службу сервера.");
	
	if(has_devices)
	{
		//Вызов диалога инициализации устройств МКПА
		init_dialog init;
		init.setWindowTitle(title);
		if(init.exec() == QDialog::Rejected)
			return 0;

		if(!MKPASTATE::Instance().isTested())
			QMessageBox::warning(0, "Запуск без тестирования", "Запуск процессов без тестирования МКПА запрещен. Тестирование можно провести в любой момент нажатием на кнопку \"Протестировать МКПА\"");
	}

	//Чтение и разбор списка директив из файла
	////////////////////////////////////////////////////////////
	QString fileName = QCoreApplication::applicationDirPath()+"/Directives/directive.xml";
	QString error_str = XMLReader::Instance().openFile(fileName);
	if(QString("SUCCESS!")!= error_str)
		QMessageBox::critical(0,"Ошибка загрузки списка директив!",error_str,QMessageBox::Ok);
	
	//Поток исполнения ждет пока не будет прочтен ХМЛ файл
	SetEvent(ITCObject::Instance().autoThreadExec);
	
	////////////////////////////////////////////////////////////
	
	Q_INIT_RESOURCE(configdialog);

	//Запуск главного окна приложения
	////////////////////////////////////////////////////////////
	ConfigDialog dialog;
	dialog.showMaximized();
	dialog.setWindowTitle(title);
	////////////////////////////////////////////////////////////

	//Создает описание функций для окна редактора
	instruments::make_JSDescription();

	//Запускаем приложение
	int ret_exe = app.exec();

	//Ожидание закрытия всех потоков приложения
	////////////////////////////////////////////////////////////
	ITCObject::Instance().stopThreads();
	while(ITCObject::Instance().getMainExecThread()->isRunning())
	{
		Sleep(200);	
		QApplication::processEvents();
	}
	////////////////////////////////////////////////////////////

	return ret_exe;
}
