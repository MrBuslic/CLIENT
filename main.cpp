#include <QApplication>
#include "main_page/configdialog.h"
#include "mod_testing/init_dialog.h"
#include "start_image/startimage.h"
#include "tmp/modcompar.h"
#include "additional_thread/itc_object.h"
#include "xmlreader/myxmlreader.h"
#include <boost/regex.hpp>
#include <boost/program_options.hpp>
#include <boost/exception/diagnostic_information.hpp>
#include "scriptExecutor.h"
#include "client_options.h"
#include "../MKPA_state.h"
#include <fstream>
#include "pages/optionspage.h"
//#include "translator/translatorLib.h"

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
	try
	{
		QApplication app(argc, argv);

		QTextCodec::setCodecForCStrings(QTextCodec::codecForName("UTF-8"));
		QTextCodec::setCodecForTr(QTextCodec::codecForName("UTF-8"));
		QTextCodec::setCodecForLocale(QTextCodec::codecForName("UTF-8"));

		wchar_t mutex_name[] = L"Global\\MKPAClientSpyMutex";
		SingleAppChecker sap(mutex_name);
		if(sap.InstanceExists())
		{
			QMessageBox::information(0, "Ошибка", "Запуск программы невозможен : программа уже запущена, удалите программу из процессов.");
			return 0;
		}
		else
			sap.LockInit();

		QString crash_dir_path = QString("%1/crash_logs").arg(QCoreApplication::applicationDirPath());
		QDir crash_dir = QDir(crash_dir_path);
		if(!crash_dir.exists())
			crash_dir.mkpath(crash_dir_path);

		std::fstream code_logging(QString("%1/%2_client_logging.log").arg(crash_dir_path).arg(instruments::getCurDT()).toLocal8Bit(), std::ios::out | std::ios::app);
		Trace::SetOutputStream(code_logging);
		Trace::SetOutputLevel(Trace::MSG_DEBUG);

		////Чтение настроек клиента
		QSettings* settings = new QSettings(QCoreApplication::applicationDirPath()+"/client_settings.ini", QSettings::IniFormat);
	
		bool need_make_config = false;

		if(!QFile::exists(settings->fileName()))
		{
			need_make_config = instruments::showSimpleMsg("Файл настроек", "Файл настроек отсутствует. Создать файл с настроками по умолчанию?(при отказе, чтение настроек из реестра.)");
			if(!need_make_config)
			{
				delete settings;
				settings = new QSettings(QString("HKEY_LOCAL_MACHINE\\SOFTWARE\\Cometa\\СПО МКПА для БКУПИ"), QSettings::NativeFormat);
			}
		}
		settings->setIniCodec("UTF-8");
		ClientOptions options = ClientOptions(settings);
		options.updateConfig(need_make_config);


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
		////////////////////////////////////////////////////////////

		namespace po = boost::program_options;
		po::options_description desc("Options");

		desc.add_options()
			("help,h","Помощь")
			("run,r", po::value<std::vector<std::string>>()->multitoken(),"Запуск ИОКов")
			("noremote","Запуск с подключением к локальному серверу")
			("local,l", "Запуск без подключения к серверам")
			("debug,d", "Запуск с сообщения для подключения отладки");

		po::variables_map vm;
		po::store(po::parse_command_line(argc, argv, desc), vm);
		po::notify(vm);

		if(vm.count("debug"))
			QMessageBox::critical(0, "Внимание", "Присоедините отладчик");
		
		
		if(options.get(ClientOptions::SHOW_KITS).toBool())
		{
			MySrvChooseDialog mscd(&options);
			mscd.startKit(options.get(ClientOptions::CURRENT_KIT).toString());
			if(mscd.exec() == QDialog::Rejected)
				return 0;
			mscd.saveChoosenServers();
		}
		if(vm.count("help"))
		{
			std::cout << desc << std::endl;
			return 0; 
		}
		
		if(!vm.count("noremote") || vm.count("run"))
		{
			QMap<ServerController::Servers, int> srv_op_map;
			srv_op_map.insert(ServerController::SRV1, ClientOptions::FIRST_SERVER_IP);
			srv_op_map.insert(ServerController::SRV2, ClientOptions::SECOND_SERVER_IP);
			srv_op_map.insert(ServerController::SRV3, ClientOptions::THIRD_SERVER_IP);
			
			for(auto itr(srv_op_map.begin()), end(srv_op_map.end()); itr != end; ++itr)
				ITCObject::Instance().writeServerConnectParam(QString("mkpa:mkpa@%1/").arg(options.get(itr.value()).toString()), itr.key());

			QString con_str_mon = QString("mkpa:mkpa@%1/").arg(options.get(ClientOptions::MONITOR_IP).toString());
			ITCObject::Instance().writeMonitorConnectParam(con_str_mon);

		}
		if(vm.count("run"))
		{
			LOGSMODEL::Instance().setConsoleMode(true);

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
			return 0;
		}


		QString err_str = "";
		bool directives_err = false;
		if(!XMLReader::Instance().openFile(fileName, err_str))
			directives_err = true;
		//Установка отображения начального состояния устройств

		MKPASTATE::Instance().defaultData();

		MyLoadImage img;
		//В локальном режиме исполнение запрещено
		if(!vm.count("local") && !directives_err)
		{
			//Отображение подключения сервера
			/////////////////////////////////////////////////////
			QObject::connect(&ITCObject::Instance(), SIGNAL(askReconnect(int*, QString)), &ITCObject::Instance(), SLOT(slotAskReconnect(int* ,QString)));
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
	
			if(has_devices)
			{
				img.hide();
				//Вызов диалога инициализации устройств МКПА
				init_dialog init;
				init.setWindowTitle(title);
				if(init.exec() == QDialog::Rejected)
					return 0;

				img.setLabelText("Загрузка графического интерфейса");
				img.show();

				if(!MKPASTATE::Instance().isTested())
					QMessageBox::warning(0, "Запуск без тестирования", "Запуск процессов без тестирования МКПА запрещен. Тестирование можно провести в любой момент нажатием на кнопку \"Протестировать МКПА\"");
			}
		}
		else
		{
			LOGSMODEL::Instance().addProtocol("Локальный запуск клиента");
			LOGSMODEL::Instance().Init(QStringList());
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
		dialog.showMaximized();
		dialog.setWindowTitle(title);
		if(directives_err)
			dialog.toPage(confdlg_ui::OPTIONS_PAGE);
	
		////////////////////////////////////////////////////////////
		img.close();
		
		int ret_exe =  app.exec();
		QObject::connect(&ITCObject::Instance().getAutoExecThread(), SIGNAL(finished()), &app, SLOT(quit()));
		//Ожидание закрытия всех потоков приложения
		////////////////////////////////////////////////////////////
		ITCObject::Instance().stopThreads();
		delete settings;
		Sleep(3000);
		ITCObject::Instance().getAutoExecThread().terminate();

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














