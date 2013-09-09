#include "client_options.h"
#include <QtCore\qcoreapplication.h>
#include "logs\logs_model.h"

ClientOptions::ClientOptions(QSettings* _settings): settings(_settings), path_settings_fname(QCoreApplication::applicationDirPath()+"/path_settings.ini")
{
	names_map.insert(DB_PORT, "database/port");
	names_map.insert(DB_COL_NAME, "database/col_name");
	names_map.insert(PJ_COL_NAME, "database/pj_col_name");
	names_map.insert(DB_APP_PATH, "database/mongo_path");
	names_map.insert(DB_PATH, "database/path");
	names_map.insert(DB_NAME, "database/name");

	names_map.insert(PROTOCOLS, "main/protocols");
	names_map.insert(LOGS, "main/logs");
	names_map.insert(DV_STATUS, "main/device_status");
	names_map.insert(PROCESSES, "main/processes");
	names_map.insert(FIRST_SERVER_IP, "main/first_srv_ip");
	names_map.insert(SECOND_SERVER_IP, "main/second_srv_ip");
	names_map.insert(THIRD_SERVER_IP, "main/third_srv_ip");
	names_map.insert(KPA_MCH_SERVER_IP, "main/kpa_m_ch_srv_ip");
	names_map.insert(MONITOR_IP, "main/monitor_ip");
	names_map.insert(DIRECTIVES, "main/directives");
	names_map.insert(MAIN_SERVERS, "main/main_servers");
	names_map.insert(ADDITIONAL_SERVERS, "main/add_servers");
	names_map.insert(CURRENT_KIT, "main/cur_kit");
	names_map.insert(ANOTHER_KIT_SERVS, "main/another_kit_srvs");
	names_map.insert(SHOW_KITS, "main/show_kits");
	

	names_map.insert(CUR_IOK_PATH, "path/iok");
	names_map.insert(CUR_PROT_PATH, "path/prot");
	names_map.insert(CUR_DIALOG_PATH, "path/dialog");
	names_map.insert(ROM_LOAD_PATH, "path/load_rom");

	names_map.insert(LN_OK_WORD_WRAP, "graphics/ok_word_wrap");
	names_map.insert(LN_OK_SHOW_NAME, "graphics/ok_show_name");
	names_map.insert(LN_RECENT_LIST_MAX, "graphics/rec_list_max");
	names_map.insert(LN_CONFIRM_MSG, "graphics/confirm_msg");
	names_map.insert(LN_MAIN_FONT_SIZE, "graphics/main_font_size");
	names_map.insert(LN_JOURNAL_FONT_SIZE, "graphics/journal_font_size");
	names_map.insert(LN_EDITOR_FONT_SIZE, "graphics/editor_font_size");
	
	names_map.insert(SYS_START_IMAGE_DEL, "system/start_image_delay");
	names_map.insert(SYS_IOK_DEL, "system/run_iok_delay");
	names_map.insert(SYS_MON_DEL, "system/connect_mon_delay");
	names_map.insert(SYS_LIMIT_VIRTUAL_ROWS, "system/limit_virual_rows");
	names_map.insert(SYS_WRITE_LOG_DEL, "system/write_log_delay");
	names_map.insert(SYS_WAIT_USER_DEL, "system/wait_user_delay");
	names_map.insert(SYS_EVENT_LOOP_DEL, "system/event_loop_delay");
	names_map.insert(SYS_MAX_VISIBLE_ROWS, "system/max_visible_rows");

	names_map.insert(HK_EXE, "hotkeys/execute");
	names_map.insert(HK_ADD, "hotkeys/add");
	names_map.insert(HK_DEL, "hotkeys/delete");
	names_map.insert(HK_SAVE, "hotkeys/save");
	names_map.insert(HK_LOAD, "hotkeys/load");
	names_map.insert(HK_CLEAR, "hotkeys/clear");
	names_map.insert(HK_PLAY_PAUSE, "hotkeys/play_pause");
	names_map.insert(HK_DEBUG, "hotkeys/debug");
	names_map.insert(HK_CHECK, "hotkeys/check");
	names_map.insert(HK_CHANGE_LOG_TYPE, "hotkeys/change_log_type");
}

void ClientOptions::setPath(int ind, QString val) const
{
	try
	{
		QSettings path_settings(path_settings_fname, QSettings::IniFormat);
		path_settings.setIniCodec("UTF-8");

		path_settings.setValue(names_map.value(ind),val);
		path_settings.sync();
	}
	CATCH_EXCEPTION("ClientOptions::setPath()");
}
QString ClientOptions::getPath(int ind) const
{
	try
	{
		QSettings path_settings(path_settings_fname, QSettings::IniFormat);
		path_settings.setIniCodec("UTF-8");
		return path_settings.value(names_map.value(ind)).toString();
	}
	CATCH_EXCEPTION("ClientOptions::getPath()");
	return "";
}
QVariant ClientOptions::get(int ind) const
{
	try
	{
		return names_map.contains(ind) ? settings->value(names_map.value(ind), QVariant()) : QVariant();
	}
	CATCH_EXCEPTION("ClientOptions::get()");
	return QVariant();
}

void ClientOptions::set(int ind, QVariant val)
{
	try
	{
		settings->setValue(names_map.value(ind),val);
	}
	CATCH_EXCEPTION("ClientOptions::set()");
}

void ClientOptions::sync()
{
	try
	{
		settings->sync();
	}
	CATCH_EXCEPTION("ClientOptions::sync()");
}

void ClientOptions::make(int ind, QVariant val)
{
	try
	{
		QString key = names_map.value(ind);
		if(!settings->contains(key) || default_values)
			settings->setValue(key, val);
	}
	CATCH_EXCEPTION("ClientOptions::make()");
}

void ClientOptions::updateConfig(bool defaultValues)
{
	try
	{
		default_values = defaultValues;
		QString app_path = QCoreApplication::applicationDirPath();
		make(DB_PORT, 27018);
		make(DB_COL_NAME, "logs");
		make(PJ_COL_NAME, "pj_logs");
		make(DB_APP_PATH, QString("%1/%2").arg(getenv("PROGRAMFILES")).arg("MongoDB"));
		make(DB_PATH,  QString("%1/%2").arg(getenv("PROGRAMFILES")).arg("MongoDB/data/db"));
		make(DB_NAME, "mkpa");

		make(PROTOCOLS, app_path + "/Архив/Протоколы ИОК");
		make(LOGS, app_path + "/Архив/Журнал и Протокол");
		make(DV_STATUS, app_path + "/Архив/Состояния устройств");
		make(PROCESSES, app_path + "/processes");
		make(FIRST_SERVER_IP, "192.168.1.101");
		make(SECOND_SERVER_IP, "192.168.1.201");
		make(THIRD_SERVER_IP, "192.168.1.13");
		make(KPA_MCH_SERVER_IP, "192.168.0.100");
		make(MONITOR_IP, "192.168.1.11");
		make(DIRECTIVES, app_path + "/Directives/directive.xml");
		make(MAIN_SERVERS, "1,2");
		make(ADDITIONAL_SERVERS, "MON,MBK07");
		make(CURRENT_KIT, "МЦА");
		make(ANOTHER_KIT_SERVS, "0,1,2,3,4");
		make(SHOW_KITS, true);

		make(LN_OK_WORD_WRAP, true);
		make(LN_OK_SHOW_NAME, true);
		make(LN_RECENT_LIST_MAX, 100);
		make(LN_CONFIRM_MSG, true);
		make(LN_MAIN_FONT_SIZE, 11);
		make(LN_JOURNAL_FONT_SIZE, 15);
		make(LN_EDITOR_FONT_SIZE, 10);
		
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

		sync();
	}
	CATCH_EXCEPTION("ClientOptions::updateConfig()");
}
