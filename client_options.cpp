#include "client_options.h"
#include <QtCore\qcoreapplication.h>

ClientOptions::ClientOptions(QSettings* _settings): settings(_settings), path_settings_fname(QCoreApplication::applicationDirPath()+"/path_settings.ini")
{
	names_map.insert(DB_PORT, "database/port");
	names_map.insert(DB_COL_NAME, "database/col_name");
	names_map.insert(DB_APP_PATH, "database/mongo_path");
	names_map.insert(DB_PATH, "database/path");
	names_map.insert(DB_NAME, "database/name");

	names_map.insert(PROTOCOLS, "main/protocols");
	names_map.insert(LOGS, "main/logs");
	names_map.insert(DV_STATUS, "main/device_status");
	names_map.insert(PROCESSES, "main/processes");
	names_map.insert(FIRST_SERVER_IP, "main/first_srv_ip");
	names_map.insert(SECOND_SERVER_IP, "main/second_srv_ip");
	names_map.insert(DIRECTIVES, "main/directives");

	names_map.insert(CUR_IOK_PATH, "path/iok");
	names_map.insert(CUR_PROT_PATH, "path/prot");
	names_map.insert(CUR_DIALOG_PATH, "path/dialog");

	names_map.insert(GR_OK_WORD_WRAP, "graphics/ok_word_wrap");
	names_map.insert(GR_RECENT_LIST_MAX, "graphics/rec_list_max");
	names_map.insert(GR_CONFIRM_MSG, "graphics/confirm_msg");

	names_map.insert(SYS_START_IMAGE_DEL, "system/start_image_delay");
	names_map.insert(SYS_IOK_DEL, "system/run_iok_delay");
	names_map.insert(SYS_MON_DEL, "system/connect_mon_delay");
	names_map.insert(SYS_LIMIT_VIRTUAL_ROWS, "system/limit_virual_rows");
	names_map.insert(SYS_WRITE_LOG_DEL, "system/write_log_delay");
	names_map.insert(SYS_WAIT_USER_DEL, "system/wait_user_delay");
	names_map.insert(SYS_EVENT_LOOP_DEL, "system/event_loop_delay");
	names_map.insert(SYS_SCROLL_DEL, "system/scroll_delay");

	names_map.insert(HK_EXE, "hotkeys/execute");
	names_map.insert(HK_ADD, "hotkeys/add");
	names_map.insert(HK_DEL, "hotkeys/delete");
	names_map.insert(HK_SAVE, "hotkeys/save");
	names_map.insert(HK_LOAD, "hotkeys/load");
	names_map.insert(HK_CLEAR, "hotkeys/clear");
	names_map.insert(HK_PLAY_PAUSE, "hotkeys/play_pause");
	names_map.insert(HK_DEBUG, "hotkeys/debug");
	names_map.insert(HK_CHECK, "hotkeys/check");
}

void ClientOptions::setPath(int ind, QString val) const
{
	QSettings path_settings(path_settings_fname, QSettings::IniFormat);
	path_settings.setIniCodec("UTF-8");
	path_settings.setValue(names_map[ind],val);
	path_settings.sync();
}
QString ClientOptions::getPath(int ind) const
{
	QSettings path_settings(path_settings_fname, QSettings::IniFormat);
	path_settings.setIniCodec("UTF-8");
	return path_settings.value(names_map[ind]).toString();
}
QVariant ClientOptions::get(int ind) const
{
	return settings->value(names_map[ind]);
}

void ClientOptions::set(int ind, QVariant val)
{
	settings->setValue(names_map[ind],val);
}
void ClientOptions::sync()
{
	settings->sync();
}

void ClientOptions::makeDefaultConfig()
{
	QString app_path = QCoreApplication::applicationDirPath();
	set(DB_PORT, 27018);
	set(DB_COL_NAME, "logs");
	set(DB_APP_PATH, app_path+"/MongoDB");
	set(DB_PATH, app_path+"/MongoDB/data/db");
	set(DB_NAME, "mkpa");

	set(PROTOCOLS, app_path+"/Архив/Протоколы ИОК");
	set(LOGS, app_path+"/Архив/Журнал и Протокол");
	set(DV_STATUS, app_path+"/Архив/Состояния устройств");
	set(PROCESSES, app_path+"/processes");
	set(FIRST_SERVER_IP, "192.168.0.101");
	set(SECOND_SERVER_IP, "192.168.0.201");
	set(DIRECTIVES, app_path+"/Directives/directive.xml");

	set(GR_OK_WORD_WRAP, true);
	set(GR_RECENT_LIST_MAX, 100);
	set(GR_CONFIRM_MSG, true);

	set(SYS_START_IMAGE_DEL, 50);
	set(SYS_IOK_DEL, 50);
	set(SYS_MON_DEL, 50);
	set(SYS_LIMIT_VIRTUAL_ROWS, 1000);
	set(SYS_WRITE_LOG_DEL, 30000);
	set(SYS_WAIT_USER_DEL, 100);
	set(SYS_EVENT_LOOP_DEL, 10);
	set(SYS_SCROLL_DEL, 500);

	set(HK_EXE, "Ctrl+E");
	set(HK_DEL, "Ctrl+D");
	set(HK_ADD, "Ctrl+A");
	set(HK_SAVE, "Ctrl+S");
	set(HK_LOAD, "Ctrl+L");
	set(HK_CLEAR, "Ctrl+R");
	set(HK_PLAY_PAUSE, "Ctrl+P");
	set(HK_DEBUG, "Shift+F5");
	set(HK_CHECK, "Ctrl+H");
	sync();
}
