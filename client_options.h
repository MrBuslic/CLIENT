#ifndef CLIENT_OPTIONS_H
#define CLIENT_OPTIONS_H
#include <QSettings>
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
	ClientOptions(QSettings* _settings);
	~ClientOptions()
	{
		delete settings;
	}
	/**
	*	Список имен настроечных параметров базы данных
	*	DB_PORT - номер порта БД
	*	DB_COL_NAME - имя главной коллекции(таблицы) БД
	*	PJ_COL_NAME - имя коллекции(таблицы) журналов и протоколов
	*	DB_APP_PATH - путь к приложению БД
	*	DB_PATH - путь к БД
	*	DB_NAME - имя БД
	*/
	enum db_op_names {DB_PORT = 300, DB_COL_NAME, PJ_COL_NAME, DB_APP_PATH, DB_PATH, DB_NAME};
	/**
	*	Список имен основных настроечных параметров
	*	PROTOCOLS - путь к директории с протоколами ИОК
	*	LOGS - путь к директории с журналом и общим протоколом
	*	PROCESSES - путь к директории с файлами ИОК
	*	FIRST_SERVER_IP - ip адрес первого сервера
	*	SECOND_SERVER_IP - ip адрес второго сервера
	*	MONITOR_IP - ip адрес монитора
	*	DIRECTIVES - путь к файлу со списком директив
	*/
	enum main_op_names {PROTOCOLS = 0, LOGS, DV_STATUS, PROCESSES, FIRST_SERVER_IP, 
						SECOND_SERVER_IP, THIRD_SERVER_IP, MONITOR_IP, DIRECTIVES, 
						MAIN_SERVERS, ADDITIONAL_SERVERS, CURRENT_KIT, ANOTHER_KIT_SERVS, SHOW_KITS, KPA_MCH_SERVER_IP};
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
	*	LN_RECENT_LIST_MAX - максимальное количество отображаемых в списке(недавних) результатов выполнения
	*	LN_CONFIRM_MSG - флаг вывода сообщений о подтверждении выполнения ИОКов/директив
	*/
	enum graphics_op_names {LN_OK_WORD_WRAP = 200, LN_OK_SHOW_NAME, LN_RECENT_LIST_MAX, LN_CONFIRM_MSG,\
							LN_MAIN_FONT_SIZE, LN_JOURNAL_FONT_SIZE, LN_EDITOR_FONT_SIZE};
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
	*/
	enum hotkeys {HK_EXE = 500, HK_ADD, HK_DEL, HK_SAVE, HK_LOAD, HK_CLEAR, HK_DEBUG, HK_CHECK, \
				  HK_PLAY_PAUSE, HK_CHANGE_LOG_TYPE};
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
	*	\param defaultValues - флаг cоздания настроек по умолчанию
	*/
	void updateConfig(bool defaultValues = false);
	/*
	*  \brief Синхронизация изменений с файлом(или веткой реестра) изменений в настройках
	*/
	void sync();
	///Имя файла хранящего текущие пути для диалоговых окон
	const QString path_settings_fname;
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
	///Флаг сброса к настройкам по уполчанию
	bool default_values;
	///Таблица соотношения индексов параметра из именного списка с реальным именем
	QMap<int, QString> names_map;
	///Объект управления настройками
	QSettings* settings;
};

#endif