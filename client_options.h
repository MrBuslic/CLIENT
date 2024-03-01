#ifndef CLIENT_OPTIONS_H
#define CLIENT_OPTIONS_H
#include <QtCore>
/**
 *!\class ClientOptions
 *	\brief Настройки клиента
 *	
 */
class ClientOptions
{
public:
	/**
	*	\brief Конструктор класса ClientOptions
	*	\param _settings - объект управления настройками
	*/
	ClientOptions();
	/**
	*	Список имен основных настроечных параметров
	*	PROTOCOLS - путь к директории с протоколами ИОК
	*	LOGS - путь к директории с журналом и общим протоколом
	*	PROCESSES - путь к директории с файлами ИОК
	*	FIRST_SERVER_IP - ip адрес первого сервера
	*	SECOND_SERVER_IP - ip адрес второго сервера
	*	THIRD_SERVER_IP - ip адрес третьего сервера
	*	MONITOR_IP - ip адрес монитора
	*	DIRECTIVES - путь к файлу со списком директив
	*/
	enum main_op_names {PROTOCOLS = 0, LOGS, DV_STATUS, PROCESSES,
		FIRST_SERVER_IP, FIRST_SERVER_SLOT_PORT, FIRST_SERVER_SIGNAL_PORT,
		SECOND_SERVER_IP, SECOND_SERVER_SLOT_PORT, SECOND_SERVER_SIGNAL_PORT,
		FRAME_SERVER_IP, FRAME_SERVER_SLOT_PORT, FRAME_SERVER_SIGNAL_PORT,
		KPA_MCH2_SERVER_IP, KPA_MCH2_SERVER_SLOT_PORT, KPA_MCH2_SERVER_SIGNAL_PORT,
		MBK04_SERVER_IP, MBK04_SERVER_SLOT_PORT, MBK04_SERVER_SIGNAL_PORT,
		MBK02_SERVER_IP, MBK02_SERVER_SLOT_PORT, MBK02_SERVER_SIGNAL_PORT,
		BKOI1_SERVER_IP, BKOI1_SERVER_SLOT_PORT, BKOI1_SERVER_SIGNAL_PORT,
		BKOI2_SERVER_IP, BKOI2_SERVER_SLOT_PORT, BKOI2_SERVER_SIGNAL_PORT,
		BKOI3_SERVER_IP, BKOI3_SERVER_SLOT_PORT, BKOI3_SERVER_SIGNAL_PORT,
		KPA_MCH1_SERVER_IP, KPA_MCH1_SERVER_SLOT_PORT, KPA_MCH1_SERVER_SIGNAL_PORT,
		TEST1003_SERVER_IP, TEST1003_SERVER_SLOT_PORT, TEST1003_SERVER_SIGNAL_PORT,
		PK_SEP_SERVER_IP, PK_SEP_SERVER_SLOT_PORT, PK_SEP_SERVER_SIGNAL_PORT,
		MONITOR_IP, MONITOR_SLOT_PORT, MONITOR_SIGNAL_PORT,
						DIRECTIVES, 
						MAIN_SERVERS, ADDITIONAL_SERVERS, CURRENT_KIT, ANOTHER_KIT_SERVS, 
						SHOW_KITS, IBEP_TYPE, UI_IP, UI_PORT, IBEP_IP, 
						IBEP_PORT, FRAMES_PATH, ASN_SERVER_IP, ASN_SERVER_SLOT_PORT, ASN_SERVER_SIGNAL_PORT, KPRDM_SERVER_IP, KPRDM_SERVER_SLOT_PORT, KPRDM_SERVER_SIGNAL_PORT};
	/**
	*	Список имен параметров текущих выбранных путей диалоговых окон
	*	CUR_IOK_PATH - текущий путь диалогового окна открытия и сохранения протоколов ИОК(Редактор)
	*	CUR_PROT_PATH - текущий путь диалогового окна сохранения журнала и протокола
	*	CUR_DIALOG_PATH - текущий путь диалогового окна открытия и сохранения директив(Диалоговый режим)
	*	ROM_LOAD_PATH - текущий путь диалогового окна открытия и загрузки прошивки ЦБК
	*/
	enum path_op_names {CUR_IOK_PATH = 100, CUR_PROT_PATH, CUR_DIALOG_PATH, ROM_LOAD_PATH};
	/**
	*	Список имен параметров настройки графических элементов
	*	LN_OK_WORD_WRAP - флаг переноса ОК в окне сообщений
	*	LN_OK_SHOW_NAME - флаг отображения названия ОК в окне сообщений
	*	LN_OK_SHOW - флаг расшифровки ОК
	*	LN_LOG_DB - флаг записи сообщений в БД
	*	LN_RECENT_LIST_MAX - максимальное количество отображаемых в списке(недавних) результатов выполнения
	*	LN_CONFIRM_MSG - флаг вывода сообщений о подтверждении выполнения ИОКов/директив
	*	LN_MAIN_FONT_SIZE - размер шрифта программы
	*	LN_JOURNAL_FONT_SIZE - размер шрифта журналируемых данных
	*	LN_EDITOR_FONT_SIZE - размер шрифта редактора
	*	LN_SHOW_PJ_ROWS_MAX - максимальное количество отображаемых в журнале и протоколе сообщений
	*	LN_EDITOR_FONT - шрифт редактора
	*	LN_MKO_MSG_SHOW - флаг отображения сообщений МКО в журнале
	*/
	enum graphics_op_names {LN_OK_WORD_WRAP = 200, LN_OK_SHOW_NAME, LN_RECENT_LIST_MAX, LN_CONFIRM_MSG,\
							LN_MAIN_FONT_SIZE, LN_JOURNAL_FONT_SIZE, LN_EDITOR_FONT_SIZE, LN_SHOW_PJ_ROWS_MAX, LN_EDITOR_FONT, \
							LN_OK_SHOW, LN_LOG_DB, LN_MKO_MSG_SHOW, LN_SEMANTIC_ANALYZER};
	/**
	*	Список имен системных параметров (не отображаются в графической оболочки клиента)
	*	SYS_START_IMAGE_DEL - время задержки(в мсек) обновления стартовой картинки(с землей)
	*	SYS_IOK_DEL - интервал опроса(в мсек) подтверждения окончания исполнения ИОКа в тестовом(консольном) режиме
	*	SYS_MON_DEL - интервал опроса(в мсек) подтверждения окончания подключения к серверам и монитору в тестовом(консольном) режиме
	*	SYS_LIMIT_VIRTUAL_ROWS - максимально допустимое количество "виртуальных"(не сброшенных в файл) строк журнала или протокола
	*	SYS_WRITE_LOG_DEL - интервал (в мсек) таймера сброса "виртуальных строк в файл
	*	SYS_WAIT_USER_DEL - интервал опроса (в мсек) подтверждения окончания ввода данных оператором (Автоматический режим)
	*	SYS_EVENT_LOOP_DELL - интервал ожидания событий на сервере
	*	SYS_MAX_VISIBLE_ROWS - максимальное количество отображаемых строк в журнале
	*/
	enum system_op_names {SYS_START_IMAGE_DEL = 400, SYS_IOK_DEL, SYS_MON_DEL, SYS_LIMIT_VIRTUAL_ROWS, \
						 SYS_WRITE_LOG_DEL, SYS_WAIT_USER_DEL, SYS_EVENT_LOOP_DEL, \
						 SYS_MAX_VISIBLE_ROWS};
	/**
	*	Список имен "горячих" клавиш
	*	АР - автоматический режим; ДР - диалоговый режим;
	*	HK_EXE - запуск на исполнение(в АР и ДР)
	*	HK_ADD - добавление в очередь(в АР и ДР)
	*	HK_DEL - удаление выделенного элемента из очереди(АР и ДР)
	*	HK_SAVE - сохранение очереди директив(ДР)
	*	HK_LOAD - загрузка очереди(ДР)
	*	HK_CLEAR - очистка очереди(АР и ДР)
	*	HK_DEBUG - отладка выделенного в очереди процесса(АР)
	*	HK_CHECK - проверка всех процессов очереди(АР)
	*	HK_PLAY_PAUSE - запуск/пауза отображения сообщений журнала и протокола(где отображается окно с сообщениями)
	*	HK_CHANGE_LOG_TYPE - переключение между журналом и протоколом(где отображается окно с сообщениями)
	*	HK_FIND - перемещает фокус на поле поиска директивы
	*/
	enum hotkeys {HK_EXE = 500, HK_ADD, HK_DEL, HK_SAVE, HK_LOAD, HK_CLEAR, HK_DEBUG, HK_CHECK, \
				  HK_PLAY_PAUSE, HK_CHANGE_LOG_TYPE, HK_FIND};
	/**
	*	Параметры коррекции ИБЭП
	*	IBEP_U_KORR - величина коррекции напряжения
	*	IBEP_U_MIN - минимально допустимая граница напряжения
	*	IBEP_U_MAX - максимально допустимая граница напряжения
	*	IBEP_I_DELTA - погрешность тока
	*/
	enum ibep_korr { IBEP_U_KORR = 600, IBEP_U_MIN, IBEP_U_MAX, IBEP_I_DELTA, CTRL_I_UTECHKI, CTRL_U_UTECHKI};

	/**
	*	Параметры настройки контр. ресурса каналов и температуры БАО, а также аналоговых термодатчиков
	*	RES_CONTROL_BAO - контроль ресурса каналов БАО
	*	warm_CONTROL_BAO - в теплом виде
	*	TEMP_CONTROL_BAO - контроль температуры БАО
	*	BAO_TYPE - тип БАО (ПрИ или 400)
	*/
	enum set_control_BAO {RES_CONTROL_BAO = 700, warm_CONTROL_BAO, TEMP_CONTROL_BAO, BAO_TYPE, ANALOG_TD_CTRL};
	/**
	*	\brief Выдача значения параметра
	*	\param ind - индекс параметра из именного списка 
	*	\return Значение параметра
	*/
	QVariant get(int ind) const;
	/**
	*	\brief Изменение значения параметра
	*	\param ind - индекс параметра из именного списка 
	*	\param val - новое значение параметра
	*/
	void set(int ind, QVariant val);
	/**
	*	\brief Записывает путь до директории под заданным именем
	*	\param ind - индекс параметра из именного списка текущих выбранных путей диалоговых окон
	*	\param path - путь до директории
	*/
	void setPath(int ind, QString path) const;
	/**
	*	\brief Возвращает путь до директории по имени
	*	\param ind - индекс параметра из именного списка текущих выбранных путей диалоговых окон
	*	\return Путь до требуемой директории
	*/
	QString getPath(int ind) const;
	/**
	*	\brief Обновление списка настроек
	*/
	void updateConfig();
private:
	/**
	*	\brief Создание параметра 
	*
	*	Если параметр уже существует в файле настроек то, изменяет его значение только 
	*	при наличие флага принудительного сброса к настройкам по уполчанию, 
	*	иначе ничиго не делает.
	*
	*	\param ind - индекс параметра из именного списка 
	*	\param val - новое значение параметра
	*/
	void make(int ind, QVariant val);
	///Таблица соотношения индексов параметра из именного списка с реальным именем
	QMap<int, QString> names_map;
};

#endif