#include "logs\logs_model.h"
#include "client_options.h"
#include <QtCore\qcoreapplication.h>

ClientOptions::ClientOptions(/*QSettings* _settings*/)/*: settings(_settings), path_settings_fname(QCoreApplication::applicationDirPath()+"/path_settings.ini")*/
{
	names_map.insert(PROTOCOLS, "путь к директории с протоколами ИОК");
	names_map.insert(LOGS, "путь к директории с журналом и общим протоколом");
	names_map.insert(DV_STATUS, "main/device_status");
	names_map.insert(PROCESSES, "корневой путь к директории с файлами ИОК");
	names_map.insert(FIRST_SERVER_IP, "ip адрес первого сервера");
	names_map.insert(FIRST_SERVER_SLOT_PORT, "порт для слотов первого сервера");
	names_map.insert(FIRST_SERVER_SIGNAL_PORT, "порт для сигналов первого сервера");

	names_map.insert(SECOND_SERVER_IP, "ip адрес второго сервера");
	names_map.insert(SECOND_SERVER_SLOT_PORT, "порт для слотов второго сервера");
	names_map.insert(SECOND_SERVER_SIGNAL_PORT, "порт для сигналов второго сервера");

	names_map.insert(FRAME_SERVER_IP, "ip адрес кадрового сервера");
	names_map.insert(FRAME_SERVER_SLOT_PORT, "порт для слотов кадрового сервера");
	names_map.insert(FRAME_SERVER_SIGNAL_PORT, "порт для сигналов кадрового сервера");

	names_map.insert(ASN_SERVER_IP, "ip адрес АСН сервера");
	names_map.insert(ASN_SERVER_SLOT_PORT, "порт для слотов АСН сервера");
	names_map.insert(ASN_SERVER_SIGNAL_PORT, "порт для сигналов АСН сервера");

	names_map.insert(KPRDM_SERVER_IP, "ip адрес КПРД-М сервера");
	names_map.insert(KPRDM_SERVER_SLOT_PORT, "порт для слотов КПРД-М сервера");
	names_map.insert(KPRDM_SERVER_SIGNAL_PORT, "порт для сигналов КПРД-М сервера");

	names_map.insert(KPA_MCH2_SERVER_IP, "ip адрес сервера КПА-МЧ2");
	names_map.insert(KPA_MCH2_SERVER_SLOT_PORT, "порт для слотов сервера КПА-МЧ2");
	names_map.insert(KPA_MCH2_SERVER_SIGNAL_PORT, "порт для сигналов сервера КПА-МЧ2");

	names_map.insert(KPA_MCH1_SERVER_IP, "ip адрес сервера КПА-МЧ1");
	names_map.insert(KPA_MCH1_SERVER_SLOT_PORT, "порт для слотов сервера КПА-МЧ1");
	names_map.insert(KPA_MCH1_SERVER_SIGNAL_PORT, "порт для сигналов сервера КПА-МЧ1");

	names_map.insert(TEST1003_SERVER_IP, "ip адрес сервера ТЕСТ1003");
	names_map.insert(TEST1003_SERVER_SLOT_PORT, "порт для слотов сервера ТЕСТ1003");
	names_map.insert(TEST1003_SERVER_SIGNAL_PORT, "порт для сигналов сервера ТЕСТ1003");

	names_map.insert(PK_SEP_SERVER_IP, "ip адрес сервера ПК-СЭП");
	names_map.insert(PK_SEP_SERVER_SLOT_PORT, "порт для слотов сервера ПК-СЭП");
	names_map.insert(PK_SEP_SERVER_SIGNAL_PORT, "порт для сигналов сервера ПК-СЭП");


	names_map.insert(MBK04_SERVER_IP, "ip адрес сервера РМ МБК04");
	names_map.insert(MBK04_SERVER_SLOT_PORT, "порт для слотов сервера РМ МБК04");
	names_map.insert(MBK04_SERVER_SIGNAL_PORT, "порт для сигналов сервера РМ МБК04");

	names_map.insert(MBK02_SERVER_IP, "ip адрес сервера РМ МБК02");
	names_map.insert(MBK02_SERVER_SLOT_PORT, "порт для слотов сервера РМ МБК02");
	names_map.insert(MBK02_SERVER_SIGNAL_PORT, "порт для сигналов сервера РМ МБК02");


	names_map.insert(BKOI1_SERVER_IP, "ip адрес сервера 1 КСО БКОИ");
	names_map.insert(BKOI1_SERVER_SLOT_PORT, "порт для слотов сервера 1 КСО БКОИ");
	names_map.insert(BKOI1_SERVER_SIGNAL_PORT, "порт для сигналов сервера 1 КСО БКОИ");

	names_map.insert(BKOI2_SERVER_IP, "ip адрес сервера 2 КСО БКОИ");
	names_map.insert(BKOI2_SERVER_SLOT_PORT, "порт для слотов cервера 2 КСО БКОИ");
	names_map.insert(BKOI2_SERVER_SIGNAL_PORT, "порт для сигналов сервера 2 КСО БКОИ");

	names_map.insert(MONITOR_IP, "ip адрес монитора");
	names_map.insert(MONITOR_SLOT_PORT, "порт для слотов монитора");
	names_map.insert(MONITOR_SIGNAL_PORT, "порт для сигналов монитора");

	names_map.insert(DIRECTIVES, "путь к директори");
	names_map.insert(MAIN_SERVERS, "список основных серверов");
	names_map.insert(ADDITIONAL_SERVERS, "список вспомогательных серверов");
	names_map.insert(ANOTHER_KIT_SERVS, "собственный набор серверов");
	names_map.insert(SHOW_KITS, "флаг показа окна выбора серверов");
	names_map.insert(IBEP_TYPE, "тип ИБЭП(новый/старый)");
	names_map.insert(UI_IP, "ip адрес измерителя напряжения ИБЭП");
	names_map.insert(UI_PORT, "порт измерителя напряжения ИБЭП");
	names_map.insert(IBEP_IP, "ip адрес ИБЭП");
	names_map.insert(IBEP_PORT, "порт ИБЭП");
	names_map.insert(FRAMES_PATH, "пусть к кадрам по умолчанию(на кадровом сервере)");

	names_map.insert(CUR_IOK_PATH, "текущий путь диалогового окна открытия и сохранения протоколов ИОК(Редактор)");
	names_map.insert(CUR_PROT_PATH, "текущий путь диалогового окна сохранения журнала и протокола");
	names_map.insert(CUR_DIALOG_PATH, "текущий путь диалогового окна открытия и сохранения директив(Диалоговый режим)");

	names_map.insert(ROM_LOAD_PATH, "текущий путь диалогового окна открытия и загрузки прошивки ЦБК");

	names_map.insert(LN_OK_WORD_WRAP, " флаг переноса ОК в окне сообщений");
	names_map.insert(LN_OK_SHOW_NAME, "флаг отображения названия ОК в окне сообщений");
	names_map.insert(LN_OK_SHOW, "флаг расшифровки ОК");
	names_map.insert(LN_LOG_DB, "флаг записи сообщений в БД");
	names_map.insert(LN_RECENT_LIST_MAX, "максимальное количество отображаемых в списке(недавних) результатов выполнения");
	names_map.insert(LN_CONFIRM_MSG, "флаг вывода сообщений о подтверждении выполнения ИОКов/директив");
	names_map.insert(LN_MAIN_FONT_SIZE, "размер шрифта программы");
	names_map.insert(LN_JOURNAL_FONT_SIZE, "размер шрифта журнала");
	names_map.insert(LN_EDITOR_FONT_SIZE, "размер шрифта редактора");
	names_map.insert(LN_SHOW_PJ_ROWS_MAX, "максимальное количество отображаемых в журнале и протоколе сообщений");
	names_map.insert(LN_EDITOR_FONT, "шрифт редактора");
	names_map.insert(LN_MKO_MSG_SHOW, "флаг отображения сообщений МКО в журнале");
	names_map.insert(LN_SEMANTIC_ANALYZER, "флаг проверки синтаксиса операторов");
	
	names_map.insert(SYS_START_IMAGE_DEL, "время задержки(в мсек) обновления стартовой картинки(с землей)");
	names_map.insert(SYS_IOK_DEL, "интервал опроса(в мсек) подтверждения окончания исполнения ИОКа в тестовом(консольном) режиме");
	names_map.insert(SYS_MON_DEL, "интервал опроса(в мсек) подтверждения окончания подключения к серверам и монитору в тестовом(консольном) режиме");
	names_map.insert(SYS_LIMIT_VIRTUAL_ROWS, "максимально допустимое количество \"виртуальных\"(не сброшенных в файл) строк журнала или протокола");
	names_map.insert(SYS_WRITE_LOG_DEL, "интервал (в мсек) таймера сброса \"виртуальных\" строк в файл");
	names_map.insert(SYS_WAIT_USER_DEL, "интервал опроса (в мсек) подтверждения окончания ввода данных оператором (Автоматический режим)");
	names_map.insert(SYS_EVENT_LOOP_DEL, "интервал ожидания событий на сервере");
	names_map.insert(SYS_MAX_VISIBLE_ROWS, "максимальное количество отображаемых строк в журнале");

	names_map.insert(HK_EXE, "\"горячая клавиша\" запуск на исполнение");
	names_map.insert(HK_ADD, "\"горячая клавиша\" добавление в очередь");
	names_map.insert(HK_DEL, "\"горячая клавиша\" удаление выделенного элемента из очереди");
	names_map.insert(HK_SAVE, "\"горячая клавиша\" сохранение очереди директив");
	names_map.insert(HK_LOAD, "\"горячая клавиша\" загрузка очереди");
	names_map.insert(HK_CLEAR, "\"горячая клавиша\" очистка очереди");
	names_map.insert(HK_PLAY_PAUSE, "\"горячая клавиша\" отладка выделенного в очереди процесса");
	names_map.insert(HK_DEBUG, "\"горячая клавиша\" проверка всех процессов очереди");
	names_map.insert(HK_CHECK, "\"горячая клавиша\" запуск/пауза отображения сообщений журнала и протокола(где отображается окно с сообщениями)");
	names_map.insert(HK_CHANGE_LOG_TYPE, "\"горячая клавиша\" переключение между журналом и протоколом(где отображается окно с сообщениями)");
	names_map.insert(HK_LOAD, "\"горячая клавиша\" перемещает фокус на поле поиска директивы)");

	names_map.insert(IBEP_U_KORR, "величина коррекции напряжения");
	names_map.insert(IBEP_U_MIN, "минимально допустимая граница напряжения");
	names_map.insert(IBEP_U_MAX, "максимально допустимая граница напряжения");
	names_map.insert(IBEP_I_DELTA, "погрешность тока");
	names_map.insert(CTRL_I_UTECHKI, "флаг контроля тока утечки");
	names_map.insert(CTRL_U_UTECHKI, "флаг контроля симметричности утечки");
	names_map.insert(RES_CONTROL_BAO, "контроль ресурса каналов БАО");
	names_map.insert(warm_CONTROL_BAO, "флаг состояния БАО (теплый/захоложенный)");
	names_map.insert(TEMP_CONTROL_BAO, "контроль температуры БАО");
	names_map.insert(BAO_TYPE, "флаг типа БАО (ПрИ/400)");
	names_map.insert(ANALOG_TD_CTRL, "флаг контроля аналоговых термодатчиков");
}

void ClientOptions::setPath(int ind, QString val) const
{
	try
	{
		LOGSMODEL::Instance().updateDBOption(ind, val);
	}
	CATCH_EXCEPTION("ClientOptions::setPath()");
}
QString ClientOptions::getPath(int ind) const
{
	try
	{
		return get(ind).toString();
	}
	CATCH_EXCEPTION("ClientOptions::getPath()");
	return "";
}
QVariant ClientOptions::get(int ind) const
{
	try
	{
		return LOGSMODEL::Instance().optionFromDB(ind);
	}
	CATCH_EXCEPTION("ClientOptions::get()");
	return QVariant();
}

void ClientOptions::set(int ind, QVariant val)
{
	try
	{
		LOGSMODEL::Instance().updateDBOption(ind, val);
	}
	CATCH_EXCEPTION("ClientOptions::set()");
}

void ClientOptions::make(int ind, QVariant val)
{
	try
	{
		if(!LOGSMODEL::Instance().containsOptionInDB(ind))
			LOGSMODEL::Instance().insertOptionToDB(ind, val, names_map.contains(ind) ? names_map[ind] : "");
	}
	CATCH_EXCEPTION("ClientOptions::make()");
}

void ClientOptions::updateConfig()
{
	try
	{
		QString app_path = QCoreApplication::applicationDirPath();

		make(PROTOCOLS, app_path + "/Архив/Протоколы ИОК");
		make(LOGS, app_path + "/Архив/Журнал и Протокол");
		make(DV_STATUS, app_path + "/Архив/Состояния устройств");
		make(PROCESSES, app_path + "/processes");
		make(FIRST_SERVER_IP, "192.168.1.101");
		make(FIRST_SERVER_SLOT_PORT, 20001);
		make(FIRST_SERVER_SIGNAL_PORT, 20002);
		make(SECOND_SERVER_IP, "192.168.1.201");
		make(SECOND_SERVER_SLOT_PORT, 20003);
		make(SECOND_SERVER_SIGNAL_PORT, 20004);
		make(FRAME_SERVER_IP, "192.168.1.13");
		make(FRAME_SERVER_SLOT_PORT, 20005);
		make(FRAME_SERVER_SIGNAL_PORT, 20006);
		make(ASN_SERVER_IP, "192.168.0.52");
		make(ASN_SERVER_SLOT_PORT, 20013);
		make(ASN_SERVER_SIGNAL_PORT, 20014);
		make(KPRDM_SERVER_IP, "192.168.0.44");
		make(KPRDM_SERVER_SLOT_PORT, 30042);
		make(KPRDM_SERVER_SIGNAL_PORT, 30043);
		make(KPA_MCH2_SERVER_IP, "192.168.1.13");
		make(KPA_MCH2_SERVER_SLOT_PORT, 20011);
		make(KPA_MCH2_SERVER_SIGNAL_PORT, 20012);
		make(MONITOR_IP, "192.168.1.11");
		make(MONITOR_SLOT_PORT, 20007);
		make(MONITOR_SIGNAL_PORT, 20008);
		make(MBK04_SERVER_IP, "127.0.0.1");
		make(MBK04_SERVER_SLOT_PORT, 20013);
		make(MBK04_SERVER_SIGNAL_PORT, 20014);

		make(MBK02_SERVER_IP, "127.0.0.1");
		make(MBK02_SERVER_SLOT_PORT, 20013);
		make(MBK02_SERVER_SIGNAL_PORT, 20014);


		//make(MBK07_SERVER_IP, "127.0.0.1");
		//make(MBK07_SERVER_SLOT_PORT, 20009);
		//make(MBK07_SERVER_SIGNAL_PORT, 20010);

		make(BKOI1_SERVER_IP, "127.0.0.1");
		make(BKOI1_SERVER_SLOT_PORT, 20015);
		make(BKOI1_SERVER_SIGNAL_PORT, 20016);
		make(BKOI2_SERVER_IP, "127.0.0.1");
		make(BKOI2_SERVER_SLOT_PORT, 20017);
		make(BKOI2_SERVER_SIGNAL_PORT, 20018);
		make(BKOI3_SERVER_IP, "127.0.0.1");
		make(BKOI3_SERVER_SLOT_PORT, 20019);
		make(BKOI3_SERVER_SIGNAL_PORT, 20020);
		make(KPA_MCH1_SERVER_IP, "127.0.0.1");
		make(KPA_MCH1_SERVER_SLOT_PORT, 20021);
		make(KPA_MCH1_SERVER_SIGNAL_PORT, 20022);
		make(TEST1003_SERVER_IP, "127.0.0.1");
		make(TEST1003_SERVER_SLOT_PORT, 20023);
		make(TEST1003_SERVER_SIGNAL_PORT, 20024);
		make(PK_SEP_SERVER_IP, "127.0.0.1");
		make(PK_SEP_SERVER_SLOT_PORT, 20025);
		make(PK_SEP_SERVER_SIGNAL_PORT, 20026);

		make(DIRECTIVES, app_path + "/Directives/directive.xml");
		make(MAIN_SERVERS, "1,2");
		make(ADDITIONAL_SERVERS, "MON,MBK07");
		make(ANOTHER_KIT_SERVS, "0,1,2,3,4");
		make(SHOW_KITS, true);
		make(IBEP_TYPE, 1);
		make(UI_IP, "192.168.0.19");
		make(UI_PORT, 10001);
		make(IBEP_IP, "192.168.0.18");
		make(IBEP_PORT, 10001);
		make(FRAMES_PATH, "c:/Program Files (x86)/Cometa/СПО МКПА МЦА/"\
							"Кадровый сервер/RECEIVE_INFO/frames");

		make(LN_OK_WORD_WRAP, true);
		make(LN_OK_SHOW_NAME, true);
		make(LN_OK_SHOW, false);
		make(LN_LOG_DB, false);
		make(LN_RECENT_LIST_MAX, 100);
		make(LN_CONFIRM_MSG, true);
		make(LN_MAIN_FONT_SIZE, 11);
		make(LN_JOURNAL_FONT_SIZE, 15);
		make(LN_EDITOR_FONT_SIZE, 10);
		make(LN_SHOW_PJ_ROWS_MAX, 100);
		make(LN_EDITOR_FONT, "Arial");
		make(LN_MKO_MSG_SHOW, true);
		make(LN_SEMANTIC_ANALYZER, false);
		
		make(SYS_START_IMAGE_DEL, 50);
		make(SYS_IOK_DEL, 50);
		make(SYS_MON_DEL, 50);
		make(SYS_LIMIT_VIRTUAL_ROWS, 1000);
		make(SYS_WRITE_LOG_DEL, 30000);
		make(SYS_WAIT_USER_DEL, 100);
		make(SYS_EVENT_LOOP_DEL, 10);
		make(SYS_MAX_VISIBLE_ROWS, 1000);

		make(HK_EXE, "Ctrl+E");
		make(HK_DEL, "Ctrl+D");
		make(HK_ADD, "Ctrl+A");
		make(HK_SAVE, "Ctrl+S");
		make(HK_LOAD, "Ctrl+L");
		make(HK_CLEAR, "Ctrl+R");
		make(HK_PLAY_PAUSE, "Ctrl+P");
		make(HK_DEBUG, "Shift+F5");
		make(HK_CHECK, "Ctrl+H");
		make(HK_CHANGE_LOG_TYPE,"Ctrl+Tab");
		make(HK_FIND,"Ctrl+F");

		make(IBEP_U_KORR, 40);
		make(IBEP_U_MIN, 21.15);
		make(IBEP_U_MAX, 32);
		make(IBEP_I_DELTA, 0.02);
		make(CTRL_I_UTECHKI, false);
		make(CTRL_U_UTECHKI, false);

		make(RES_CONTROL_BAO, false);
		make(warm_CONTROL_BAO, false);
		make(TEMP_CONTROL_BAO, false);
		make(BAO_TYPE, false);
		make(ANALOG_TD_CTRL, false);

		QString proc_path = instruments::fullPath(app_path + "/processes");
		make(CUR_IOK_PATH, proc_path);
		make(CUR_DIALOG_PATH, proc_path);
		make(CUR_PROT_PATH, QCoreApplication::applicationDirPath());

	}
	CATCH_EXCEPTION("ClientOptions::updateConfig()");
}
