#include <QApplication>
#include "main_page/configdialog.h"
#include "mod_testing/init_dialog.h"
#include "start_image/startimage.h"
#include "tmp/modcompar.h"
#include "additional_thread/itc_object.h"
#include "xmlreader/myxmlreader.h"
//#include <boost/regex.hpp>
//#include <boost/program_options.hpp>
#include <qvector.h>
#include <boost/exception/diagnostic_information.hpp>
//#include "scriptExecutor.h"
#include "client_options.h"
#include "MKPA_state.h"
#include <fstream>
#include "pages/optionspage.h"
//#include "translator/translatorLib.h"
#include <QtCore/QCoreApplication>
#include "qaxfactory.h"
#include "qtservice.h"
#include "qtservice_p.h"

#include "client/windows/crash_generation/client_info.h"
#include "client/windows/handler/exception_handler.h"

#include "client/windows/common/ipc_protocol.h"
#include "common/scoped_ptr.h"
#include "google_breakpad/common/minidump_format.h"
#include "client/windows/crash_generation/crash_generation_client.h"

#include "common/windows/string_utils-inl.h"
#include "common/windows/guid_string.h"
//#include <tlhelp32.h>

using namespace google_breakpad;


#define QAXSERVICE \
	}\
	bool isService() const\
	{\
		return true;\


class ComService : public QtService<QApplication>
{
public:
  ComService(int argc, char **argv)
	: QtService<QApplication>(argc, argv, "QCOMClient")
    {
        setServiceDescription("Net Baryiga");
        setServiceFlags(NeedsStopOnShutdown);
    }
protected:
    void start()
    {
		QAxFactory::startServer();
    }
	void stop()
	{
		QAxFactory::stopServer();
	}
};



QAXFACTORY_BEGIN("{63FADA42-DE7E-4C45-B055-C991891EAB51}", "{6241A709-4DF7-4A2C-BA6F-0A1A36A84CAE}")
	QAXCLASS(ClientKika)
	QAXSERVICE
QAXFACTORY_END()

class KIKA_thr : public QThread
{
public:
	KIKA_thr() {}
	void run()
	{
		CoInitializeSecurity(NULL, 1, NULL, NULL, RPC_C_AUTHN_LEVEL_NONE, RPC_C_IMP_LEVEL_IMPERSONATE, NULL, EOAC_NONE, NULL);
		int kika_argc = 1;
		char * kika_argv = "-e";
		ComService service(kika_argc, &kika_argv);
		service.exec();
	}

};

class SingleAppChecker
{
public:
	SingleAppChecker(wchar_t* name) :  mutexEvent(NULL), mutexName(name)
	{ 
	}
	bool  InstanceExists()
	{
		return OpenMutex(MUTEX_ALL_ACCESS, TRUE, mutexName);
	};

	bool LockInit()
	{
		return (CreateMutex(NULL, FALSE, mutexName) != NULL);	
	};

	bool LockDeinit()
	{
		return (ReleaseMutex(mutexEvent) == TRUE);
	};
private :
	wchar_t* mutexName;
	HANDLE mutexEvent;
};


int main(int argc, char *argv[])
{
	KIKA_thr kika_thr;
	try
	{
		
		////////////////////////////////////////////////////////////
		
		//namespace po = boost::program_options;
		QApplication app(argc, argv);
		QCommandLineParser parser;
		//QCommandLineOption mode_option(QStringList() << "m" << "mode");

		QCommandLineOption help_Option(QStringList() << "h" << "help", QApplication::translate("main", "Помощь"));
		parser.addOption(help_Option);
		QCommandLineOption run_Option(QStringList() << "r" << "run", QApplication::translate("main", "апуск ИОКов"));	//TODO po::value<std::vector<std::string>>()->multitoken()
		parser.addOption(run_Option);
		QCommandLineOption noremote_Option(QStringList() << "noremote", QApplication::translate("main", "Запуск с подключением к локальному серверу"));
		parser.addOption(noremote_Option);
		QCommandLineOption local_Option(QStringList() << "l" << "local", QApplication::translate("main", "Запуск без подключения к серверам"));
		parser.addOption(local_Option);
		QCommandLineOption debug_Option(QStringList() << "d" << "debug", QApplication::translate("main", "Запуск с сообщения для подключения отладки"));
		parser.addOption(debug_Option);
		QCommandLineOption service_Option(QStringList() << "s" << "service", QApplication::translate("main", "Регистрация com объекта"));
		parser.addOption(service_Option);
		QCommandLineOption notest_Option(QStringList() << "notest", QApplication::translate("main", "Запуск без необходимости тестирования"));
		parser.addOption(notest_Option);
		

		parser.process(app);
		/*
		po::options_description desc("Options");

		desc.add_options()
			("help,h","Помощь")
			("run,r", po::value<std::vector<std::string>>()->multitoken(),"Запуск ИОКов")
			("noremote","Запуск с подключением к локальному серверу")
			("local,l", "Запуск без подключения к серверам")
			("debug,d", "Запуск с сообщения для подключения отладки")
			("service,s","Регистрация com объекта")
			("notest", "Запуск без необходимости тестирования");
		
		po::variables_map vm;
		po::store(po::parse_command_line(argc, argv, desc), vm);
		po::notify(vm);
		*/
		//QApplication app(argc, argv);

		
		//QMessageBox::critical(0, "crab", "<_^____^_>");

		wchar_t mutex_name[] = L"Global\\MKPAClientSpyMutex";
		SingleAppChecker sap(mutex_name);
		if(sap.InstanceExists())
		{
			QMessageBox::information(0, "Ошибка", "Запуск программы невозможен : программа уже запущена, удалите программу из процессов.");
			return 0;
		}
		else
			sap.LockInit();

///////////////////////////////////////////////////////////////////////////////////////////
		//std::wstring breakpad_command(L"crash_service.exe http://79.111.14.157:8080/breakpad/breakpad_servlet");
		std::wstring breakpad_command(L"crash_service.exe");
		
		STARTUPINFOW         siStartupInfo;
		PROCESS_INFORMATION piProcessInfo;
		memset(&siStartupInfo, 0, sizeof(siStartupInfo));
		siStartupInfo.cb = sizeof(siStartupInfo);
		memset(&piProcessInfo, 0, sizeof(piProcessInfo));

		/*
	    PROCESSENTRY32 entry;
		entry.dwSize = sizeof(PROCESSENTRY32);

		HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, NULL);

		if (Process32First(snapshot, &entry) == TRUE)
		{
			while (Process32Next(snapshot, &entry) == TRUE)
			{
				if (strcmp(entry.szExeFile, "crash_service.exe") == 0)
				{  
					HANDLE hProcess = OpenProcess(PROCESS_ALL_ACCESS, FALSE, entry.th32ProcessID);

					TerminateProcess(hProcess, 1);

					CloseHandle(hProcess);
				}
			}
		}

		CloseHandle(snapshot);
		*/

		
		if (!CreateProcessW(NULL, const_cast<LPWSTR>(breakpad_command.c_str()), NULL, NULL, FALSE, CREATE_NEW_CONSOLE, NULL, NULL, &siStartupInfo, &piProcessInfo))
		{
			//lg << MLoggingScope::logSeverity::lsCritical << "ERROR " << "unable to start breakpad service";
		}

		static int kCustomInfoCount = 2;
		static CustomInfoEntry kCustomInfoEntries[] =  {
															CustomInfoEntry(L"prod", L"Client"),
															CustomInfoEntry(L"ver", L"1.0"),
														};

		CustomClientInfo custom_info = {kCustomInfoEntries, kCustomInfoCount};
	
		CrashGenerationClient* crash_generation_client = new CrashGenerationClient(L"\\\\.\\pipe\\BreakpadCrashServices\\MKPABreakpad", MiniDumpNormal, &custom_info);

		ExceptionHandler* g_handler = nullptr;
		int i = 0;
		for (; i<5; i++)
		{
			if (crash_generation_client->Register())
			{
				// Registration with the crash generation server succeeded.
				// Out-of-process dump generation is guaranteed.
				g_handler = new ExceptionHandler(L"", nullptr, nullptr, NULL, ExceptionHandler::HANDLER_ALL, crash_generation_client);
				//g_handler->set_handle_debug_exceptions(true);
				break;
			}
			Sleep(200);
		}
		/*
		if (i==5)
			lg << MLoggingScope::logSeverity::lsCritical << "ERROR " << "unable to connect to breakpad";
		*/
		//////////////////////////////////////////
		//for breakpad debugging
		/*
		int* a = 0;
		*a = 5;
		*/
		//////////////////////////////////////////



		QString crash_dir_path = QString("%1/crash_logs").arg(QCoreApplication::applicationDirPath());
		QDir crash_dir = QDir(crash_dir_path);
		if(!crash_dir.exists())
			crash_dir.mkpath(crash_dir_path);

		std::fstream code_logging(QString("%1/%2_client_logging.log").arg(crash_dir_path).arg(instruments::getCurDT()).toLocal8Bit(), std::ios::out | std::ios::app);
		//Trace::SetOutputStream(code_logging);
		//Trace::SetOutputLevel(Trace::MSG_DEBUG);

		ClientOptions options;
		options.updateConfig();

		LOGSMODEL::Instance().setOptions(&options);
		ITCObject::Instance().setOptions(&options);


		QString title = "Клиентское приложение. ";
		QDir appDir(QCoreApplication::applicationDirPath());
		//Чтение версии клиента из файла
		/////////////////////////////////////////////////////////////////
		QString version="";
		if(appDir.exists("PV.ver"))
		{
			QFile verFile(appDir.path()+"/PV.ver");
			if(verFile.open(QIODevice::Text|QIODevice::ReadOnly))
			{
				QTextStream in(&verFile);
				version = in.readLine(100);
			}
		}
		title += version;
		/////////////////////////////////////////////////////////////////

		//Чтение и разбор списка директив из файла
		////////////////////////////////////////////////////////////
		QString fileName = options.get(ClientOptions::DIRECTIVES).toString();

		//if(vm.count("debug"))
		//	QMessageBox::critical(0, "Внимание", "Присоедините отладчик");
		if (parser.isSet(debug_Option))
			QMessageBox::critical(0, "Внимание", "Присоедините отладчик");
		
		if(options.get(ClientOptions::SHOW_KITS).toBool())
		{
			MySrvChooseDialog mscd(&options);
			mscd.startKit(options.get(ClientOptions::CURRENT_KIT).toString());
			if(mscd.exec() == QDialog::Rejected)
				return 0;
			mscd.saveChoosenServers();
		}
	//	if(vm.count("help"))
	//	{
	//		//std::cout << desc << std::endl;
	//		return 0; 
	//	}
		
		//if(!vm.count("noremote") || vm.count("run"))
		if (!parser.isSet(noremote_Option) || parser.isSet(run_Option))
		{
			QMap<ServerController::Servers, int> srv_op_map;
			srv_op_map.insert(ServerController::SRV1, ClientOptions::FIRST_SERVER_IP);
			srv_op_map.insert(ServerController::SRV2, ClientOptions::SECOND_SERVER_IP);
			srv_op_map.insert(ServerController::SRV3, ClientOptions::THIRD_SERVER_IP);
			srv_op_map.insert(ServerController::SRV5, ClientOptions::KPA_MCH_SERVER_IP);
			
			

			for(auto itr(srv_op_map.begin()), end(srv_op_map.end()); itr != end; ++itr)
				ITCObject::Instance().writeServerConnectParam(QString("mkpa:mkpa@%1/").arg(options.get(itr.value()).toString()), itr.key());

			QString con_str_mon = QString("mkpa:mkpa@%1/").arg(options.get(ClientOptions::MONITOR_IP).toString());
			ITCObject::Instance().writeMonitorConnectParam(con_str_mon);
		}
		//if(vm.count("run"))
		if (parser.isSet(run_Option))
		{
			/*LOGSMODEL::Instance().setConsoleMode(true);
			
			QString err_str = "";
			if(!XMLReader::Instance().openFile(fileName, err_str))
				LOGSMODEL::Instance().strToTestFile(err_str);
			else
			{
				ITCObject::Instance().startThreads();
				std::vector<std::string> files_vect = vm["run"].as<std::vector<std::string>>();
				ITCObject::Instance().setConnectToServer();
				int sys_mon_delay = options.get(ClientOptions::SYS_MON_DEL).toInt();
				while(!ITCObject::Instance().isConnectedToServer())
				{
					QApplication::processEvents();
					Sleep(sys_mon_delay);
					if(ITCObject::Instance().getAutoExecThread().isFinished())
					{
						ITCObject::Instance().stopThreads();
						return 0;
					}
				}
				if(ITCObject::Instance().getServerConnectionResult() && ITCObject::Instance().hasDevices())
				{
					CommandExecutor comexecutor;
					int sys_iok_delay = options.get(ClientOptions::SYS_IOK_DEL).toInt();

					foreach(std::string f_name, files_vect)
					{
						QTextCodec* codec = QTextCodec::codecForName("CP1251");
						comexecutor.start(codec->toUnicode(f_name.c_str()),LOGSMODEL::Instance().getTestPath());
						while(!comexecutor.isFinishExec())//ждем пока исполнится ИОК
						{
							QApplication::processEvents();
							Sleep(sys_iok_delay);
						}
					}
				}
				ITCObject::Instance().stopThreads();
			}
			return 0;*/
		}
	
		
		//coooooooooom
		
		//if(vm.count("service"))
		if (parser.isSet(service_Option))
		{
			CoInitializeSecurity(NULL, 1, NULL, NULL, RPC_C_AUTHN_LEVEL_NONE, RPC_C_IMP_LEVEL_IMPERSONATE, NULL, EOAC_NONE, NULL);
			ClientKika appobject;
			QAxFactory::registerActiveObject(&appobject);
		}

		QString err_str = "";
		bool directives_err = false;
		if(!XMLReader::Instance().openFile(fileName, err_str))
			directives_err = true;
		//Установка отображения начального состояния устройств

		MKPASTATE::Instance().defaultData();

		MyLoadImage img;
		//В локальном режиме исполнение запрещено
		//if(!vm.count("local") && !directives_err)
		if (!parser.isSet(local_Option) && !directives_err)
		{
			//Отображение подключения сервера
			/////////////////////////////////////////////////////
			QObject::connect(&ITCObject::Instance(), SIGNAL(askReconnect(int*, QString, int)), &ITCObject::Instance(), SLOT(slotAskReconnect(int* ,QString, int)));
			QObject::connect(&ITCObject::Instance(), SIGNAL(userAccept(int*, QString)),  &ITCObject::Instance(), SLOT(slotQueryOption(int*, QString)));
			QObject::connect(&LOGSMODEL::Instance(), SIGNAL(setImageText(QString)),		  &img, SLOT(setLabelText(QString)));
			//img.setLabelText(" Поиск сервера...");
			
			img.show();
			/////////////////////////////////////////////////////
			/*Запускает 3 потока:
			 * 1) поток атоматического режима
			 * 2) поток диалогового режима
			 * 3) поток исполнения директив
			 */
			ITCObject::Instance().startThreads();
			//Попытка подключения к серверам и ожидание ответа
			//////////////////////////////////////////////////////
			ITCObject::Instance().setConnectToServer();

			int start_image_delay = options.get(ClientOptions::SYS_START_IMAGE_DEL).toInt();
			while(!ITCObject::Instance().isConnectedToServer())
			{
				QApplication::processEvents();
				Sleep(start_image_delay);////Todo В настройки
				if(ITCObject::Instance().getAutoExecThread().isFinished())
				{
					ITCObject::Instance().stopThreads();
					return 0;
				}
			}
			//////////////////////////////////////////////////////

			bool has_devices = ITCObject::Instance().hasDevices();

			if(!ITCObject::Instance().getServerConnectionResult() && !has_devices)
				QMessageBox::warning(0,"Устройства не обнаружены","Устройства ПУОП не обнаружены.\nПроверьте питание на ПУОП, если питание подано, перезапустить службу сервера.");
	
			LOGSMODEL::Instance().Init();
			if(has_devices)
			{
				//img.hide();
				//Вызов диалога инициализации устройств МКПА
				init_dialog init;
				init.setWindowTitle(title);
				if(init.exec() == QDialog::Rejected)
					return 0;

				img.setLabelText("Загрузка графического интерфейса");
				//img.show();

				if(!MKPASTATE::Instance().isTested())
					QMessageBox::warning(0, "Запуск без тестирования", "Запуск процессов без тестирования МКПА запрещен. Тестирование можно провести в любой момент нажатием на кнопку \"Протестировать МКПА\"");
			}
		}
		else
		{
			LOGSMODEL::Instance().addProtocol("Локальный запуск клиента");
			ITCObject::Instance().startThreads();
			QMessageBox::warning(0, "Запуск без тестирования", "Запуск процессов без тестирования МКПА запрещен. Тестирование можно провести в любой момент нажатием на кнопку \"Протестировать МКПА\"");
		}

		//Создает описание функций для окна редактора
		instruments::make_JSDescription();
		////////////////////////////////////////////////////////////
	
		Q_INIT_RESOURCE(configdialog);
		//Запуск главного окна приложения
		////////////////////////////////////////////////////////////
		ConfigDialog dialog(&options);
		//if(vm.count("notest"))
		if (parser.isSet(notest_Option))
			MKPASTATE::Instance().setTestState(true);

		dialog.showMaximized();
		dialog.setWindowTitle(title);
		if(directives_err)
			dialog.toPage(confdlg_ui::OPTIONS_PAGE);
	
		////////////////////////////////////////////////////////////
		img.close();
		ITCObject::Instance().set_client_started(true);
		LOGSMODEL::Instance().showCHECKSUM();

		//if (!vm.count("service"))
		if (!parser.isSet(service_Option))
		{
			//kika_thr.start();
			CoInitializeSecurity(NULL, 1, NULL, NULL, RPC_C_AUTHN_LEVEL_NONE, RPC_C_IMP_LEVEL_IMPERSONATE, NULL, EOAC_NONE, NULL);
			int kika_argc = 1;
			char * kika_argv = "-e";
			ComService service(kika_argc, &kika_argv);
			service.exec();
		}
		int ret_exe =  app.exec();
		//QObject::connect(&ITCObject::Instance().getAutoExecThread(), SIGNAL(finished()), &app, SLOT(quit()));
		//Ожидание закрытия всех потоков приложения
		////////////////////////////////////////////////////////////
		ITCObject::Instance().stopThreads();

		return ret_exe;
	}
	catch(boost::exception& exp)
	{
		LOGSMODEL::Instance().clientCatcherError(QString("main() %1").arg(boost::diagnostic_information(exp).c_str()));
	}
	catch(std::exception exp) 
	{ 
		LOGSMODEL::Instance().clientCatcherError(QString("main() %1").arg(exp.what()));
	}
	catch(...)
	{
		LOGSMODEL::Instance().showError("НЕИЗВЕСТНАЯ ОШИБКА! в функции main()");
	}
	////////////////////////////////////////////////////////////
	
	
	return -1;
}














