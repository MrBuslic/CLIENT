#ifndef ITC_OBJECT_H
#define ITC_OBJECT_H
#include <QtGui>
#include <QtCore>
#include <QTcpSocket>

#include "exec_thread.h"
#include <boost/noncopyable.hpp>
#include <windows.h>
#include <Objbase.h>
#include "../client_options.h"
#include "..\start_image\startimage.h"
#include "McaTmDbWriter.h"


///Список сокращений
///МИИП - механизм исполнения интерпретируемой программы
///ГПИД - главный поток исполнения директив
///ИКФ - исполняющийся командный файл
///МКПА - многоцелевая контрольно-проверочная аппаратуры 

class DataStructure;
typedef DataStructure ITCObject;
///Опредение глобального объекта межпотокового взаимодействия


/**
 *!\class ask_reconnect
 * \brief Диалоговое окно с альтернативами выбора при отсутствии подключения к серверу
 */
class ask_reconnect : public QDialog
{
	Q_OBJECT
public:
	enum ButtonFlags
	{
		bfReconnect = 1,
		bfContinue = 1 << 1,
		bfCancel = 1 << 2,
		bfAll = bfReconnect | bfContinue | bfCancel,
	};
	/**
	*	\brief Конструктор класса ask_reconnect
	*	\param host - родительский графический объект
	*	\param msg - сообщение
	*/
	ask_reconnect(QWidget* parent = 0, QString msg = "", int btnFlags = bfAll) : QDialog(parent)
	{	
		try
		{
			LOGSMODEL::Instance().addProtocol(QString("Нет соединения с %1").arg(msg));
			QVBoxLayout* main_layout = new QVBoxLayout(this);
			setFont(instruments::mainFont());
			setWindowTitle(QString("Нет соединения с %1").arg(msg));

			reconnect_btn = new QPushButton("Переподключиться",this);
			reconnect_btn->setVisible(false);
			continue_btn = new QPushButton("Продолжить",this);
			continue_btn->setVisible(false);
			cancel_btn = new QPushButton("Выход из программы",this);
			cancel_btn->setVisible(false);
			msg_label = new QLabel(QString("Нет соединения с ")+msg+QString(".\nНажмите продолжить для локальной работы"),this);
		
			QHBoxLayout* btns_layout = new QHBoxLayout;
			if (btnFlags & bfReconnect)
			{
				btns_layout->addWidget(reconnect_btn);
				reconnect_btn->setVisible(true);
			}
			if (btnFlags & bfContinue)
			{
				btns_layout->addWidget(continue_btn);
				continue_btn->setVisible(true);
			}
			if (btnFlags & bfCancel)
			{
				btns_layout->addWidget(cancel_btn);
				cancel_btn->setVisible(true);
			}

			main_layout->addWidget(msg_label);
			main_layout->addLayout(btns_layout);

			connect(continue_btn, SIGNAL(clicked()), this, SLOT(continue_btn_clicked()));
			connect(reconnect_btn, SIGNAL(clicked()), this, SLOT(accept()));
			connect(cancel_btn, SIGNAL(clicked()), this, SLOT(reject()));

			continue_btn->setFocus();
		}
		CATCH_EXCEPTION("ask_reconnect::ask_reconnect()");
	}
public slots:
	/**
	*	\brief Обработка нажатия кнопки "пропустить". Закрывает диалоговое окно с результатом завершения, кодом 2.
	*/
	void continue_btn_clicked()
	{
		done(2);
	}
private:
	///Кнопка переподключения
	QPushButton* reconnect_btn;
	///Кнопка пропустить
	QPushButton* continue_btn;
	///Кнопка отмены
	QPushButton* cancel_btn;
	///Поле отображения текста
	QLabel* msg_label;
};


/**
 *!\class MyMsg
 * \brief Диалоговое окно с информацией о текущей смене режима
 */
class MyMsg : public QMessageBox
{
	Q_OBJECT
public:
	/**
	*	\brief Конструктор класса MyMsg
	*	\param  _text - текст сообщения
	*/
	MyMsg(QString _text);
private:
	///Время до закрытия
	int i;
	///Секундный таймер отсчета времени до закрытия
	QTimer* updateTimer;
	///Информаци о текущей смене режимма
	QString text;
public slots:
	///Графическое обновление времени до закрытия
	void updateText();
};

/**
 *!\class slotObject
 * \brief Класс для обработки сигналов от сервера, требующих передачи данных по ссылке
 */
class slotObject: public QObject
{
	Q_OBJECT
public:
	/**
	*	\brief Конструктор класса slotObject
	*/
	slotObject(){}
	/**
	 *	\brief Подключение сигналов к серверу
	 *	\param srv - сервер
	 */
	//void connectToServers(QObject* srv);
public slots:
	/**
	 *	\brief Обработка запроса на переподключение устройства
	 *	\param msg - имя устройства
	 *	\param code - результат запроса; возвращается по ссылке
	 */
	void askReconnect(QString msg, int& code);
	/**
	 *	\brief Обработка запроса на подтверждение
	 *	\param msg - сообщение
	 *	\param flag - результат запроса; возвращается по ссылке
	 */
	void queryOption(QString msg, int& flag);
};

/**
 *!\class DataStructure
 *	\brief Класс ответственный за межпотоковое взаимодействие
 *	Порождает три дополнительных потока исполнения(ГПИД, поток ИКФ
 *	и поток исполнения директив в диалоговом режиме), а также предоставляет им свои ресурсы для обмена данными
 *	
 */
class DataStructure: public QObject,public boost::noncopyable
{
	Q_OBJECT
public:
	static DataStructure& Instance()
	{
		static DataStructure inst;
		return inst;
	}
	DataStructure(DataStructure const&) = delete;
	DataStructure& operator= (DataStructure const&) = delete;
	/**
	*	\brief Конструктор класса DataStructure
	*	\param parent - родительский графический объект
	*/
	DataStructure(QObject* parent = 0);
	enum SRV_ERR_MSG_BTNS {RESTART_BTN = 2, RESUME_BTN = 4, DIALOG_BTN = 8, 
							STOP_BTN = 16,	EMERG_BTN = 32, 
		ALL = RESTART_BTN | RESUME_BTN | DIALOG_BTN | STOP_BTN | EMERG_BTN};
	HANDLE npkWaitUser;
	///Событие "размораживания" потока ИКФ для запроса статуса устройств
	HANDLE devicesStatus;
	///Событие "размораживания" потока ИКФ для исполнения
	//HANDLE autoThreadExec;
	///Событие появления ошибки на сервере при исполнении директивы
	HANDLE serverErrorEvent;
	///Событие завершения ввода оператором значения переменной(параметра)
	//HANDLE inputDataEvent;
	///Событие соединения с сервером
	HANDLE connectToServer;
	///Событие обновления списка устройств
	HANDLE updateModules;
	/**
	*	\brief Остановка всех потоков исполнения
	*/
	void stopThreads();
	/**
	*	\brief Запуск всех потоков исполнения
	*/
	void startThreads();
	/**
	*	\brief Функция выдачи результата о подключении к серверу.
	*	\return Результат подключения к серверу
	*/
	bool getServerConnectionResult()
	{
		return scResult;
	}
	/**
	*	\brief Функция возвращает флаг завершения всех попыток подключений
	*	\return Флаг завершения всех попыток подключений
	*/
	bool isConnectedToServer()
	{
		return allConnections;
	}
	/**
	*	\brief функция выставления флага завершения всех попыток подключений 
	*/
	void acceptConnectionToServer(bool _result);
	/**
	*	\brief функция возврата указателя на поток ИКФ
	*	\return Указатель на поток ИКФ
	*/
	AutoExecThread& getAutoExecThread()
	{
		return a_th;
	}
	/**
	 *	\brief Возврат полного имени командного файла
 	 *	\return Полное имя командного файла
	 */
	QString getExeFileName()
	{
		return filePath;
	}
	 /**
	 *	\brief Запись результата выполнения директивы
 	 *	\param _serverResult - результат выполнения директивы
	 */
	void writeRes(QVariant _serverResult);
	 /**
	 *	\brief Возврат результата выполнения директивы
 	 *	\return Результат выполнения директивы
	 */
	QVariant readRes();
	 /**
	 *	\brief Запись параметра подключения к серверу. 
	 *	Используется в ГПИД при подключении к серверу.
	 *	\param serverParam - параметр подключения
	 *	\param srv_num - номер сервера
	 */
	void writeServerConnectAddr(QString serverParam, ServerController::Servers srv_num);
	void writeServerConnectSlotPort(int serverParam, ServerController::Servers srv_num);
	void writeServerConnectSignalPort(int serverParam, ServerController::Servers srv_num);
	 /**
	 *	\brief Запись параметра подключения к монитору. 
	 *	Используется в ГПИД при подключении к монитору.
	 *	\param monitorParam - параметр подключения
	 */
	void writeMonitorConnectAddr(QString monitorParam);
	void writeMonitorConnectSlotPort(int monitorParam);
	void writeMonitorConnectSignalPort(int monitorParam);
	/**
	 *	\brief Чтение параметра подключения к серверу. 
	 *	Используется в ГПИД при подключении к серверу.
	 *	\param srv_num - номер сервера
	 * 	\return Параметр подключения
	 */
	QString readServerConnectAddr(ServerController::Servers srv_num);
	int readServerConnectSlotPort(ServerController::Servers srv_num);
	int readServerConnectSignalPort(ServerController::Servers srv_num);
	/**
	 *	\brief Чтение параметра подключения к монитору. 
	 *	Используется в ГПИД при подключении к монитору.
	 * 	\return Параметр подключения
	 */
	QString readMonitorConnectAddr();
	int readMonitorConnectSlotPort();
	int readMonitorConnectSignalPort();

	/**
	 *	\brief Тестирование модулей устройств МКПА
	 */
	void testModules();
	 /**
	 *	\brief Сохранение общего спсика устойств
	 *	Используется в ГПИД для обеспечения доступа к данным сервера из других потоков
	 *	\param _modules - данные по устройствам
	 */
	void setModules(QVariantList _modules)
	{
		all_modules = _modules;
	}
	 /**
	 *	\brief Сохранение списка устройств для тестирования
	 *	Используется в ГПИД для обеспечения доступа к данным сервера из других потоков
	 *	\param _modules - данные по устройствам
	 */
	void setOptModules(QVariantList _modules)
	{
		test_modules = _modules;
	}
	 /**
	 *	\brief Сохранение списка устройств для назначения зависимых модулей
	 *	Используется в ГПИД для обеспечения доступа к данным сервера из других потоков
	 *	\param _dep_modules - данные по зависимостям устройств
	 */
	void setDepModules(QVariantList _dep_modules)
	{
		dep_modules = _dep_modules;
	}
	void setReconfigModules(QVariantList _reconfig_modules)
	{
		reconfig_modules = _reconfig_modules;
	}
	 /**
	 *	\brief Получение общего списка устройств
	 *	Используется в ГПИД для обеспечения доступа к данным сервера из других потоков
	 *	\return Данные по устройствам
	 */
	QVariantList getModulesAsVariantList() const
	{
		return all_modules;
	}
	 /**
	 *	\brief Проверка на наличие модулей
	 *	\return Флаг наличия модулей
	 */
	bool hasDevices() const
	{
		return !all_modules.isEmpty();
	}
	/**
	 *	\brief Получение списка устройств для тестирования
	 *	Используется в ГПИД для обеспечения доступа к данным сервера из других потоков
	 *	\return Данные по устройствам
	 */
	QVariantList getOptModules()
	{
		return test_modules;
	}
	 /**
	 *	\brief Получение списка устройств для назначения зависимых модулей
	 *	Используется в ГПИД для обеспечения доступа к данным сервера из других потоков
	 *	\return Данные по устройствам
	 */
	QVariantList getDepModules()
	{
		return dep_modules;
	}
	QVariantList getReconfigModules()
	{
		return reconfig_modules;
	}
	///Обновление  списков устройств
	void updateModuleList();
	///Получение статусов устройтв
	void getModulesStatus();
	///Передача серверу списка зависимых модулей
	void sendDepModules();
	void reconfigModules();
	///Установление соединения с сервером
	bool servesContainsDirective(const QString& str) const;
	void addServersDirectives(int srv_num, const QString& str);
	void setConnectToServer();
	 /**
	 *	\brief Выдает серверную метку времени на сервере
	 *	\return Серверную метку времени на сервере
	 */
	QString getServerTime();
	/**
	 *	\brief Выставляет настройки потоков
	 *	\param options - настройки программы
	 */
	void setOptions(const ClientOptions* options);
	/**
	 *	\brief Задает текущий режим исполнения
	 *	\param th_mode - режим исполнения(AM - автом., DM - диал., ED - исполн. из редактора)
	 */
	void setCurrentThreadMode(ExecParams::threadMode th_mode)
	{
		cur_th_mode = th_mode;
	}
	/**
	 *	\brief Выдает текущий режим исполнения
	 *	\return Режим исполнения
	 */
	ExecParams::threadMode getCurrentThreadMode() const
	{
		return cur_th_mode;
	}
	/**
	 *	\brief Выдает значение параметра исполнителя
	 *	\param param - параметр исполнителя
	 *	\return Значение параметра
	 */
	QVariant getEvalParam(Evaluator::PARAMS atev_prop);
	/**
	 *	\brief Устанавливает значение параметра исполнителя
	 *	\param param - параметр исполнителя
	 *	\param val - значение параметра
	 */
	void setEvalParam(Evaluator::PARAMS atev_prop, QVariant val);
	/**
	 *	\brief Возвращает механизм исполнения интерпретируемой программы
	 *	\return Механизм исполнения интерпретируемой программы
	 */
	QScriptEngine* getEngine();
	/**
	 *	\brief Сквозное исполненение файла
	 *	Используется для отладки ИОК
	 *	\param fileName - имя файла
	 *	\param engine - механизм исполнения интерпретируемой программы
	 */
	void directEvalFile(QString fileName, QScriptEngine* engine);
	/**
	*	\brief Ожидание пользователя
	*	\param hHandle - дескриптор события
	*/
	void waitUser(/*HANDLE hHandle*/);
	/**
	*	\brief Выставление флага подтверждения окончания действий пользователя
	*/
	void userReady();
	/**
	 *	\brief Запись в переменную кода исполняемого напрямую
	 *	Используется для исполнения в другом(не графическом) потоке
	 *	\param exeStr - код для исполнения
	 */
	void writeExecStr(QString exeStr);
	/**
	 *	\brief Чтение из переменной кода исполняемого напрямую
	 *	Используется для исполнения в другом(не графическом) потоке
	 *	\return exeStr - код для исполнения
	 */
	QString readExecStr();
	/**
	 *	\brief Установка флага блокировки графического потока
	 *	\param unblockGui - флаг блокировки графического потока
	 */
	void setGuiFlag(bool unblockGui);
	void setPropertyFlag(bool properyReady);
	bool getPropertyFlag();
	QVariant getProperty(QString _name);
	/**
	 *	\brief Выдача состояния флага блокировки графического потока
	 *	\return Флаг блокировки графического потока
	 */
	bool getGuiFlag();
	/**
	 *	\brief Функция настройки параметров и запуска исполнения программы(директивы) из режима "Диалог"
	 *	\param program - программа(директива)
	 */
	void evalProgram(QString program);
	/**
	 *	\brief Функция настройки параметров и запуска исполнения файла ИОК
	 *	\param fileName - имя файла
	 */
	void evalFile(QString fileName);
	void urgentEval(QString exec_str);
	QString getTime(bool shorten = false);
	void set_bkupi_on(bool _bkupi_on)
	{
		bkupi_on = _bkupi_on;
	}
	bool get_bkupi_on()
	{
		return bkupi_on;
	}
	void set_client_started(bool _client_started)
	{
		client_started = _client_started;
	}
	bool get_client_started()
	{
		return client_started;
	}
	void set_ki142_process(bool _flag)
	{
		ki142_process = _flag;
	}
	bool get_ki142_process()
	{
		return ki142_process;
	}
	QVariant monitorExec(QString exec_str, QVariantList params = QVariantList(), bool is_property = true);
	QStringList getUrgentList();
	IBEPClass& getIbep()
	{
		return ibep;
	}
	const ResistClass& getResist()
	{
		return resist;
	}
	QStringList getProcessList();

	void sendIUKP(QString cmd_name, int msg_id, int bvsMode, int uvParam);
	int get_IUKP_msg();
	void set_IUKP_msg(int _msg);
	bool resistCtrlFlag() const;
	void getBAOFlags(bool& flag, bool& warm);
	bool UCtrlFlag() const;
	bool getBAOTempCtrlFlag() const;
	bool getBAOType() const;
	bool getAalogTdCtrlFlag() const;
private:
	int iukp_msg;
        MyLoadImage load_img;
        QTimer ibep_timer;
        QTimer image_start_timer;
        IBEPClass ibep;
	ResistClass resist;
	QStringList urgent_exec_queue;
	QMap<int, QString> srvs_dir_map;
	QVariant mon_exec_res;
	bool mon_exec_ready;
	bool time_ready;
	QString srv_time;
	bool ki142_process;
	bool property_ready;
	QMap<int, QString> srv_ip_map;
	QMap<int, int> srv_slot_port_map;
	QMap<int, int> srv_signal_port_map;
	///Флаг блокировки графического потока программы
	bool unblock_gui;
	///Текст кода исполняемого напрямую
	QString exe_str;
	//Интервал опроса (в мсек) подтверждения окончания ввода данных оператором
	int user_wait_time;
	///Флаг завершения ввода данных оператором
	bool user_ready;
	///Текущий режим исполнения
	ExecParams::threadMode cur_th_mode;
	///Параметры исполнения текущей директивы
	ExecParams e_params;
	///Настройки программы
	const ClientOptions* op;
	/// Флаг завершения всех попыток подключений к серверу
	bool allConnections;
	///Флаг результата подключения к серверу
	bool scResult;
	///Параметр подключения к монитору
	QString monitorConnectAddr;
	int monitorConnectSlotPort;
	int monitorConnectSignalPort;
	///Результат выполнения директивы
	QVariant serverResult;
	///Поток ИКФ
	AutoExecThread a_th;
	///Синхронизация запись и выдачи результата исполнения последней директивы
	QMutex mutex;
	///Полное имя командного файла
	QString filePath;
	///Флаг протоколирования
	bool logging;
	///Список устройств для тестирования
	QVariantList test_modules;
	///Список зависимых устройств
	QVariantList dep_modules;
	///Общий список устройств
	QVariantList all_modules;
	QVariantList reconfig_modules;
	bool bkupi_on;
	bool client_started;
	// Флаг разрешения выполнения процесса
	bool canExec;
#if _MSC_VER > 1800
	std::unique_ptr<MCA_TM_Db_Writer> mc_tm_writer;
#endif
public slots:
	void updateFlagResistCtrl(bool flag);
	void setBAOFlags(bool flag, bool warm);
	void updateFlagUCtrl(bool flag);
	void startBAOTempCtrl(bool flag);
	void setBAOType(bool bao_type);
	void startAnalogTdCtrl(bool flag);
	void showWaitingImage(QString text, int time_for_start = 1);
	void hideWaitingImage();
	void startIbepTimer()
	{
		if(!ibep_timer.isActive())
			ibep_timer.start(500);
	}
	void stopIbepTimer()
	{
		if(ibep_timer.isActive())
			ibep_timer.stop();
	}
	void updateResist(double Rplus, double Rmin, double et_p, double et_m);
	
	void sendIbepData();
	void showDialogSlot(QString context, QVariantList buttonList, int defaultValue, int timeout, int & res/*, QVariantList& cb_states*/)
	{
		emit showDialog(context, buttonList, defaultValue, timeout, &res);
	}

	void showInputDialogSlot(QString context, QVariant& res)
	{
		emit showInputDialog(context, &res);
	}

	void setSrvTime(QString new_time)
	{
		srv_time = new_time;
		time_ready = true;
	}
	void setMonExecRes(QVariant new_res)
	{
		mon_exec_res = new_res;
		mon_exec_ready = true;
	}
	QVariant execCommand(QString str, QVariantList& ret_params);
	 /**
	 *	\brief Обработка сообщений от сервера о состоянии устройств
	 *
	 *	Производится обработка сообщения от сервера и запись текщуего состояния устройств в соответствующую модель #MKPA_state
	 *	\param device - идентификатор тестируемого устройства
	 *	\param Msg - сообщение с результатом тестирования устройства
	 *  \param time - временная метка
	 */
	void changeDeviceStatus(QString device, QString Msg, QString time, bool show_msg = true);
	 /**
	 *	\brief Очистка состояния устройства
	 *
	 *	\param device - идентификатор устройства
	 */
	void clearDeviceStatus(QString device);
		/**
	 *	\brief Перехватывает сигнал о недоступности монитора. 
	 *
	 *	Только в консольном режиме.
	 *	\param msg - сообщение
	 *	\param code - код состояния
	 */
	void trap(QString msg, int& code)
	{
		code = 2;
		LOGSMODEL::Instance().strToTestFile("Монитор не доступен.");
	}
	/**
	*	\brief Обработка запроса на переподключение
	*	\param ret_code - результат выбора пользователя
	*	\param service_name - имя сервиса, соединение к которому закончилось ошибкой
	*/
	void slotAskReconnect(int* ret_code, QString service_name, int flags)
	{
		*ret_code  = ask_reconnect(0, service_name, flags).exec();
		SetEvent(ITCObject::Instance().connectToServer);
	}
	/**
	*	\brief Вывод окна дальнейшего подтверждения действий
	*	\param flag - результат выбора пользователя
	*	\param msg - сообщение
	*/
	void slotQueryOption(int* flag, QString msg)
	{
		try
		{
			if(ITCObject::Instance().getCurrentThreadMode() == ExecParams::DM)
			{
				QMessageBox msgBox;
				msgBox.addButton("Да",QMessageBox::AcceptRole);
				msgBox.addButton("Нет",QMessageBox::RejectRole);
				msgBox.setText(msg);
				msgBox.setFont(instruments::mainFont());
				*flag = msgBox.exec();
			}
			SetEvent(ITCObject::Instance().connectToServer);
		}
		CATCH_EXCEPTION("slotQueryOption()");
	}
	QStringList getPanelNamesFunc()
	{
		QStringList ret_list;
		emit getPanelNames(ret_list);
		return ret_list;
	}
	/**
	*	\brief Установка флага разрешения выполнения
	*	\param flag - флаг разрешения или запрет выполнения
	*/
	void setCanExec(bool flag);
	/**
	*	\brief Возврат флага разрешения выполнения
	*/
	bool getCanExec();

	void hasnewtdata(QVariantList data);
signals:
	void write_ibep_info_db(std::vector<MsgFromTMDB>& msgs);
	void updateU(double u, double u_et);
	void resistMeasureErr();
	void updateDialogCommands();
	void updateDefaultFramePath(QString path);
	void needProcessList(QStringList* p_list);
	void sendIUKP_SIGNAL(QString cmd_name, int msg_id, int bvs_mode, int uv_param);
	void testDevicesFinished();
	void addFrameLog(QString msg);
	void saveEtalons();
	void needExecAloneCommand(QString cmd);
	void emergencyStop();
	void setBPDataToList(QString fname, int line_num,	int ignore, QString condition, bool single_shot, bool enabled);
	void updateSrvParams();
	/**	\brief Запрос на переподключение к COM объекту
	*	\param ret_code - результат выбора пользователя
	*	\param service_name - имя сервиса, соединение к которому закончилось ошибкой
	*/
	void askReconnect(int* ret_code, QString service_name, int flags);
	/**
	*	\brief Запрос на подтверждение действий
	*	\param flag - результат выбора пользователя
	*	\param Msg - сообщение
	*/
	void userAccept(int* flag, QString Msg);
	/**
	*	\brief Сигнал о тестировании устройства
	*	\param msg - сообщение о начале тестирования устройства
	*/
	void testStart(QString msg);
	/**
	*	\brief Сигнал о завершении выполнения команды в диалоговом режиме
	*/
	void execFinishDM();
	/**
	*	\brief Сигнал блокировки/разблокировки отладчика при переходе в диалоговый режим
	*	\param block - флаг блокировки
	*/
	void setDebuggerBlock(bool block);
	/**
	*	\brief Сигнал вывода сообщения об изменении статуса устройством
	*	\param device - имя устройства
	*	\param state - статус устройства
	*/
	void makeToastMsg(QString device, QString state);
	/**
	*	\brief Сигнал закрытия окна инициализации
	*/
	void closeInit();
	/**
	*	\brief Сигнал смены режима работы
	*	\param new_mode - режим работы
	*/
	void changemode(int new_mode);
	/**
	*	\brief Сигнал появления ошибки исполнения на сервере. Появляется по команде выбора альтернативы
	*	\param error - сообщение об ошибке
	*/
	void serverError(const QString& error, int btns);
	/**
	*	\brief Сигнал необходимости ввода данных,задание значения переменной(параметру), оператором (Автоматический режим
	*	\param text - информация о вводимом параметре
	*	\param name - имя параметра
	*	\param reg_limit - ограничения допустимых значений для переменной(параметра),задается в виде мини программы понятной МИИПу
	*/
	void inputValue(const QString& text, const QString& name, const QString& reg_limit);
	/**
	*	\brief Сигнал окончания тестирования устройства
	*	\param msg - сообщение о результатах тестирования
	*/
	void testRes(QString msg);
	/**
	*	\brief Сигнал необходимости выбора значения из списка
	*	\param text - описание
	*	\param vals - список значений
	*/
        void chooseValue(const QString& text, const QStringList& vals,  int wait_time, int default_val, QVariantList cb_states);
	void updateBVandUTC(int bv, QDateTime utc);
	void changeIbep(QString state_str);
	void logsFromMonitor(QVariantList mko_list);	
	void updateBVState(int _state);
	void newPUPS(int pups);
	void newBAOData(QString name, int com_code);
	void warm_data(bool flag, bool warm);
	void changeKP100(double u);
	void showInputDialog(QString context, QVariant* res);
	void showDialog(QString context, QVariantList buttonList, int defaultValue, int timeout, int * res);
	void AbImitatorsListUpdate(QVariantList ab_list);
    void changeResistMeasureFlag(bool flag);
    void tmChanged(QVariantList tm_list);
    void getPanelNames(QStringList& panel_list);
	void setBAOFlagsSignal(bool flag, bool warm);
	void hasnewtdata_signal(QVariantList data);
	void type_BAO_signal(bool bao_type);
};
typedef DataStructure ITCObject;

#endif
