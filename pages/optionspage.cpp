#include "optionspage.h"
#include "../AppServer.h"
#include "../MKPA_state.h"
#include "../common_functions/instruments.h"

ROMCBKLoader::ROMCBKLoader(QString out_path, ClientOptions* options, QWidget* parent) : QPushButton(parent), path(out_path), op(options)
{
	setText("Запись файла образа СПО ЦБК");
	connect(this, SIGNAL(clicked()), this, SLOT(load()));
}
void ROMCBKLoader::load()
{
	try
	{
		QString in_path = QFileDialog::getOpenFileName(this, "Файл образ СПО ЦБК", op->getPath(ClientOptions::ROM_LOAD_PATH), "Образы (*.rom)");
		QWidget inf_msg;
		op->setPath(ClientOptions::ROM_LOAD_PATH, in_path);
		inf_msg.setWindowFlags(Qt::FramelessWindowHint);
		inf_msg.setAttribute(Qt::WA_TranslucentBackground);
		QLabel* label = new QLabel(&inf_msg);
		label->setText("Идет загрузка файла на сервер...");
		inf_msg.setFixedSize(300, 300);
		inf_msg.setFont(instruments::mainFont());
		inf_msg.show();
		QApplication::processEvents();
		CopyFile(in_path.utf16(), QString("%1/%2").arg(path).arg(QFileInfo(in_path).fileName()).utf16(), false);
		inf_msg.close();
		DWORD dw = GetLastError();
		if(dw != 0)
		{
			LPVOID lpMsgBuf = NULL;
			FormatMessage(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, NULL, dw, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),(LPTSTR) &lpMsgBuf, 0, NULL);
			QString err_msg = QString("Ошибка копирования файла образа: %1").arg(QString().fromStdWString((LPCTSTR)lpMsgBuf));
			QMessageBox::critical(0,"Операция копирования прервана", err_msg);
			LOGSMODEL::Instance().addProtocol(err_msg);
		}
	}
	CATCH_EXCEPTION("ROMCBKLoader::load()");
}

MyPathEditor::MyPathEditor(QString msg, pathType _type, QWidget* parent) :	QGroupBox(parent), path_type(_type), files_filter("*.*")
{	
	QHBoxLayout* h_layout = new QHBoxLayout(this);
    label = new QLabel(msg);
	setFont(instruments::mainFont());
    line_edit = new QLineEdit();
    browse_btn = new QPushButton("Обзор");
    h_layout->addWidget(label);
    h_layout->addWidget(line_edit);
    h_layout->addWidget(browse_btn);
    connect(browse_btn, SIGNAL(clicked()), this, SLOT(browse()));
	connect(line_edit, SIGNAL(editingFinished()), this, SLOT(validate()));
}
void MyPathEditor::setFilesFilter(QString filter)
{
	if(path_type == FILE_PATH)
		files_filter = filter;
}

bool MyPathEditor::browse()
{
	try
	{
		QString path = (path_type == DIR_PATH) ? QFileDialog::getExistingDirectory(this, label->text(), instruments::fullPath(line_edit->text()))
											   : QFileDialog::getOpenFileName(this, label->text(), instruments::fullPath(line_edit->text()), files_filter);
		bool set_path = !path.isEmpty();

		if (set_path)
			line_edit->setText(path);

		return set_path;
	}
	CATCH_EXCEPTION("MyPathEditor::browse()");
	return false;
}

void MyPathEditor::validate()
{
	try
	{
		if(((path_type == DIR_PATH) && !QDir(line_edit->text()).exists()) || ((path_type == FILE_PATH) && !QFile(line_edit->text()).exists()))
		{
			QMessageBox::warning(this, label->text(),QString("%1 не существует").arg((path_type == DIR_PATH) ? "Директория" : "Файл"));
			if(!browse())
				line_edit->clear();
		}
	}
	CATCH_EXCEPTION("MyPathEditor::validate()");
}

class GrabLineEdit : public QLineEdit
{
public:
	GrabLineEdit(QWidget *parent) :	QLineEdit(parent) {	}
protected :
	void keyPressEvent(QKeyEvent *ev)
	{
		try
		{
			QString grab;
			int modifiers = ev->modifiers();
			if(modifiers & Qt::ControlModifier)
				grab.append("Ctrl+");
			if(modifiers & Qt::ShiftModifier)
				grab.append("Shift+");
			if(modifiers & Qt::AltModifier)
				grab.append("Alt+");
			switch (ev->key())
			{
				case Qt::Key_F1 :
				case Qt::Key_F2 :
				case Qt::Key_F3 :
				case Qt::Key_F4 :
				case Qt::Key_F5 :
				case Qt::Key_F6 :
				case Qt::Key_F7 :
				case Qt::Key_F8 :
				case Qt::Key_F9 :
				{
					grab.append("F");
					grab.append(ev->key()+1);
				}
				break;
				case Qt::Key_F10 :
					grab.append("F10");
				break;
				case Qt::Key_F11 :
					grab.append("F11");
				break;
				case Qt::Key_F12 :
					grab.append("F12");
				break;
				default:
					grab.append(ev->key());
			}
			setText(grab);
		}
		CATCH_EXCEPTION("GrabLineEdit::keyPressEvent()");
	}
};

class MainOptions: public MyOptions
{
public: 
	MainOptions(ClientOptions* options, QWidget* parent=0): MyOptions(options, parent)
	{
		QVBoxLayout* v_layout = new QVBoxLayout(this);

		prot_path_dial = new MyPathEditor("Протоколы ИОК");
		logs_path_dial = new MyPathEditor("Журнал и Протокол");
		db_path_dial = new MyPathEditor("Состояния устройств");
		proc_path_dial = new MyPathEditor("Процессы (Информационное обеспечение контроля)");
		directives_path_dial = new MyPathEditor("Директивы", MyPathEditor::FILE_PATH);
		directives_path_dial->setFilesFilter("*.xml");
		load_rom_btn = new ROMCBKLoader(QString("\\\\%1/rom").arg(op->get(ClientOptions::FIRST_SERVER_IP).toString()), options, this);

		v_layout->addWidget(directives_path_dial);
		v_layout->addWidget(proc_path_dial);
		v_layout->addWidget(new QLabel("Выходная информация"), 0, Qt::AlignHCenter);
		v_layout->addWidget(prot_path_dial);
		v_layout->addWidget(logs_path_dial);
		v_layout->addWidget(db_path_dial);
		v_layout->addWidget(load_rom_btn, 0, Qt::AlignLeft);
		v_layout->addItem(new QSpacerItem(1,20,QSizePolicy::Minimum,QSizePolicy::Expanding));

		load();
	}
	void save()
	{
		try
		{
			op->set(ClientOptions::PROTOCOLS, prot_path_dial->getPath());
			op->set(ClientOptions::LOGS, logs_path_dial->getPath());
			op->set(ClientOptions::DV_STATUS, db_path_dial->getPath());
			op->set(ClientOptions::DIRECTIVES, directives_path_dial->getPath());
			op->set(ClientOptions::PROCESSES, proc_path_dial->getPath());
		}
		CATCH_EXCEPTION("MainOptions::save()");
	}
	void load()
	{
		try
		{
			prot_path_dial->setPath(op->get(ClientOptions::PROTOCOLS).toString());
			logs_path_dial->setPath(op->get(ClientOptions::LOGS).toString());
			db_path_dial->setPath(op->get(ClientOptions::DV_STATUS).toString());
			directives_path_dial->setPath(op->get(ClientOptions::DIRECTIVES).toString());
			proc_path_dial->setPath(op->get(ClientOptions::PROCESSES).toString());
		}
		CATCH_EXCEPTION("MainOptions::load()");
	}
private:
	MyPathEditor* directives_path_dial;
	MyPathEditor* prot_path_dial;
	MyPathEditor* logs_path_dial;
	MyPathEditor* db_path_dial;
	MyPathEditor* proc_path_dial;
	ROMCBKLoader* load_rom_btn;
};

class DataBaseOptions: public MyOptions
{
public: 
	DataBaseOptions(ClientOptions* options, QWidget* parent=0): MyOptions(options, parent)
	{
		QVBoxLayout* v_layout = new QVBoxLayout(this);

		/*app_path_dial = new MyPathEditor("Путь к приложению БД");
		db_path_dial = new MyPathEditor("Путь к БД");*/
	
		//////////////////////////////порт + имя коллекции//////////////////////////////
		QHBoxLayout* h_layout = new QHBoxLayout;

		port_spinbox = new QSpinBox;
		port_spinbox->setMinimum(1);
		port_spinbox->setMaximum(65535);

		col_name_edit = new QLineEdit();//имя коллекции
		col_name_edit->setValidator(new QRegExpValidator(QRegExp("(\\w+)")));

		h_layout->addWidget(new QLabel("порт:"));
		h_layout->addWidget(port_spinbox);
		h_layout->addWidget(new QLabel("имя таблицы:"));
		h_layout->addWidget(col_name_edit, 0, Qt::AlignLeft);
		h_layout->addItem(new QSpacerItem(20, 1, QSizePolicy::Expanding,QSizePolicy::Minimum));
		h_layout->setMargin(0);
		////////////////////////////////////////////////////////////////////////////////

		v_layout->addLayout(h_layout);
		/*v_layout->addWidget(app_path_dial);
		v_layout->addWidget(db_path_dial);*/
		v_layout->addItem(new QSpacerItem(1,20,QSizePolicy::Minimum,QSizePolicy::Expanding));

		load();
	}
	void save()
	{
		try
		{
			/*op->set(ClientOptions::DB_APP_PATH, app_path_dial->getPath());
			op->set(ClientOptions::DB_PATH, db_path_dial->getPath());*/
			op->set(ClientOptions::DB_PORT, port_spinbox->value());
			op->set(ClientOptions::DB_COL_NAME, col_name_edit->text());
		}
		CATCH_EXCEPTION("DataBaseOptions::save()");
	}
	void load()
	{
		try
		{
			col_name_edit->setText(op->get(ClientOptions::DB_COL_NAME).toString());
			port_spinbox->setValue(op->get(ClientOptions::DB_PORT).toInt());
			/*db_path_dial->setPath(op->get(ClientOptions::DB_PATH).toString());
			app_path_dial->setPath(op->get(ClientOptions::DB_APP_PATH).toString());*/
		}
		CATCH_EXCEPTION("DataBaseOptions::load()");
	}
private:
	QLineEdit* col_name_edit;
	QSpinBox* port_spinbox;
	/*MyPathEditor* app_path_dial;
	MyPathEditor* db_path_dial;*/
};

class NetOptions: public MyOptions
{
public: 
	NetOptions(ClientOptions* options, QWidget* parent = 0): MyOptions(options, parent)
	{
		QVBoxLayout* v_layout = new QVBoxLayout(this);

		QHBoxLayout* h_layout = new QHBoxLayout;

		h_layout->addWidget(new QLabel("Адрес сервера №1"));
		first_srv_le = createIPLineEdit();
		h_layout->addWidget(first_srv_le);
		h_layout->addItem(new QSpacerItem(20, 1, QSizePolicy::Expanding, QSizePolicy::Minimum));

		QHBoxLayout* h_layout2 = new QHBoxLayout;

		h_layout2->addWidget(new QLabel("Адрес сервера №2"));
		second_srv_le = createIPLineEdit();
		h_layout2->addWidget(second_srv_le);
		h_layout2->addItem(new QSpacerItem(20, 1, QSizePolicy::Expanding, QSizePolicy::Minimum));

		v_layout->addLayout(h_layout);
		v_layout->addLayout(h_layout2);
		v_layout->addItem(new QSpacerItem(1, 20, QSizePolicy::Minimum, QSizePolicy::Expanding));
		load();
	}
	void save()
	{
		try
		{
			op->set(ClientOptions::FIRST_SERVER_IP, first_srv_le->text());
			op->set(ClientOptions::SECOND_SERVER_IP, second_srv_le->text());
		}
		CATCH_EXCEPTION("NetOptions::save()");
	}
	void load()
	{
		try
		{
			first_srv_le->setText(op->get(ClientOptions::FIRST_SERVER_IP).toString());
			second_srv_le->setText(op->get(ClientOptions::SECOND_SERVER_IP).toString());
		}
		CATCH_EXCEPTION("NetOptions::load()");
	}
private:
	QLineEdit* first_srv_le;
	QLineEdit* second_srv_le;
	QLineEdit* createIPLineEdit(QString ip = "127.0.0.1")
	{
		try
		{
			QLineEdit* line_edit = new QLineEdit();
			QString octet = "(?:[0-1]?[0-9]?[0-9]|2[0-4][0-9]|25[0-5])";
			line_edit->setValidator(new QRegExpValidator(QRegExp(QString("^%1\\.%1\\.%1\\.%1$").arg(octet)), this));
			line_edit->setText(ip);
			return line_edit;
		}
		CATCH_EXCEPTION("NetOptions::createIPLineEdit()");
		return 0;
	}
};

class LogAndNoticeOptions: public MyOptions
{
public: 
	LogAndNoticeOptions(ClientOptions* options, QWidget* parent=0): MyOptions(options, parent)
	{
		QVBoxLayout* v_layout = new QVBoxLayout(this);

		word_wrap_chb = new QCheckBox("Перенос ОК");
		show_ok_name_chb = new QCheckBox("Отображать название ОК");
		confirm_msg_chb = new QCheckBox("Вывод сообщений подтверждения готовности к выполнению ИОКов/директив");

		QHBoxLayout* h_layout = new QHBoxLayout;
		h_layout->addWidget(word_wrap_chb, 0, Qt::AlignLeft);
		h_layout->addWidget(show_ok_name_chb, 0, Qt::AlignLeft);

		QHBoxLayout* h_layout2 = new QHBoxLayout;
		recent_list_sp = new QSpinBox();
		recent_list_sp->setMaximum(1000);
		h_layout2->addWidget(new QLabel("Длина списка результатов выполнения режима \"Автомат\""));
		h_layout2->addWidget(recent_list_sp);
		h_layout2->addItem(new QSpacerItem(20, 1, QSizePolicy::Expanding, QSizePolicy::Minimum));

		v_layout->addWidget(new QLabel("Настройки окна сообщений"), 0, Qt::AlignLeft);
		v_layout->addLayout(h_layout);
		v_layout->addLayout(h_layout2);
		v_layout->addWidget(confirm_msg_chb, 0, Qt::AlignLeft);
		v_layout->addItem(new QSpacerItem(1, 20, QSizePolicy::Minimum,QSizePolicy::Expanding));

		load();
	}	
	void save()
	{
		try
		{
			op->set(ClientOptions::LN_OK_WORD_WRAP, word_wrap_chb->isChecked());
			op->set(ClientOptions::LN_OK_SHOW_NAME, show_ok_name_chb->isChecked());
			op->set(ClientOptions::LN_CONFIRM_MSG, confirm_msg_chb->isChecked());
			op->set(ClientOptions::LN_RECENT_LIST_MAX, recent_list_sp->value());
		}
		CATCH_EXCEPTION("LogAndNoticeOptions::save()");
	}
	void load()
	{
		try
		{
			word_wrap_chb->setChecked(op->get(ClientOptions::LN_OK_WORD_WRAP).toBool());
			show_ok_name_chb->setChecked(op->get(ClientOptions::LN_OK_SHOW_NAME).toBool());
			confirm_msg_chb->setChecked(op->get(ClientOptions::LN_CONFIRM_MSG).toBool());
			recent_list_sp->setValue(op->get(ClientOptions::LN_RECENT_LIST_MAX).toInt());
		}
		CATCH_EXCEPTION("LogAndNoticeOptions::load()");
	}
private:
	QSpinBox* recent_list_sp;
	QCheckBox* word_wrap_chb;
	QCheckBox* show_ok_name_chb;
	QCheckBox* confirm_msg_chb;
};

class HotkeysOptions: public MyOptions
{
public: 
	HotkeysOptions(ClientOptions* options, QWidget* parent=0): MyOptions(options, parent)
	{
		grid_layout = new QGridLayout(this);
		exe_btn_hk = new GrabLineEdit(this);
		addHK(exe_btn_hk, 0, "Выполнить/Остановить");
		add_btn_hk = new GrabLineEdit(this);
		addHK(add_btn_hk, 1, "Добавить");
		del_btn_hk = new GrabLineEdit(this);
		addHK(del_btn_hk, 2, "Удалить");
		save_btn_hk = new GrabLineEdit(this);
		addHK(save_btn_hk, 3,"Сохранить");
		load_btn_hk = new GrabLineEdit(this);
		addHK(load_btn_hk, 4, "Загрузить");
		clear_btn_hk = new GrabLineEdit(this);
		addHK(clear_btn_hk, 5, "Очистить очередь");
		debug_btn_hk = new GrabLineEdit(this);
		addHK(debug_btn_hk, 6, "Отладить");
		check_btn_hk = new GrabLineEdit(this);
		addHK(check_btn_hk, 7, "Проверка");
		play_pause_btn_hk = new GrabLineEdit(this);
		addHK(play_pause_btn_hk, 8, "Запуск/Пауза");
		change_log_type_btn_hk = new GrabLineEdit(this);
		addHK(change_log_type_btn_hk, 9, "Смена типа сообщений");

		load();
	}	
	void save()
	{
		try
		{
			op->set(ClientOptions::HK_EXE, exe_btn_hk->text());
			op->set(ClientOptions::HK_ADD, add_btn_hk->text());
			op->set(ClientOptions::HK_DEL, del_btn_hk->text());
			op->set(ClientOptions::HK_SAVE, save_btn_hk->text());
			op->set(ClientOptions::HK_LOAD, load_btn_hk->text());
			op->set(ClientOptions::HK_CLEAR, clear_btn_hk->text());
			op->set(ClientOptions::HK_DEBUG, debug_btn_hk->text());
			op->set(ClientOptions::HK_CHECK, check_btn_hk->text());
			op->set(ClientOptions::HK_PLAY_PAUSE, play_pause_btn_hk->text());
			op->set(ClientOptions::HK_CHANGE_LOG_TYPE, change_log_type_btn_hk->text());
		}
		CATCH_EXCEPTION("HotkeysOptions::save()");
	}
	void load()
	{
		try
		{
			exe_btn_hk->setText(op->get(ClientOptions::HK_EXE).toString());
			add_btn_hk->setText(op->get(ClientOptions::HK_ADD).toString());
			del_btn_hk->setText(op->get(ClientOptions::HK_DEL).toString());
			save_btn_hk->setText(op->get(ClientOptions::HK_SAVE).toString());
			load_btn_hk->setText(op->get(ClientOptions::HK_LOAD).toString());
			clear_btn_hk->setText(op->get(ClientOptions::HK_CLEAR).toString());
			debug_btn_hk->setText(op->get(ClientOptions::HK_DEBUG).toString());
			check_btn_hk->setText(op->get(ClientOptions::HK_CHECK).toString());
			play_pause_btn_hk->setText(op->get(ClientOptions::HK_PLAY_PAUSE).toString());
			change_log_type_btn_hk->setText(op->get(ClientOptions::HK_CHANGE_LOG_TYPE).toString());
		}
		CATCH_EXCEPTION("HotkeysOptions::load()");
	}
private:
	QGridLayout* grid_layout;
	void addHK(GrabLineEdit* btn_hk, int row, QString text = "")
	{
		try
		{
			grid_layout->addWidget(new QLabel(text), row, 0);
			grid_layout->addWidget(btn_hk, row, 1);
			grid_layout->addItem(new QSpacerItem(20,1,QSizePolicy::Expanding, QSizePolicy::Minimum), row, 2);
			grid_layout->addItem(new QSpacerItem(20,1,QSizePolicy::Expanding, QSizePolicy::Minimum), row, 3);
		}
		CATCH_EXCEPTION("HotkeysOptions::addHK()");
	}
	GrabLineEdit* exe_btn_hk;
	GrabLineEdit* add_btn_hk;
	GrabLineEdit* del_btn_hk;
	GrabLineEdit* save_btn_hk;
	GrabLineEdit* load_btn_hk;
	GrabLineEdit* clear_btn_hk;
	GrabLineEdit* debug_btn_hk;
	GrabLineEdit* check_btn_hk;
	GrabLineEdit* play_pause_btn_hk;
	GrabLineEdit* change_log_type_btn_hk;
};

OptionsPage::OptionsPage(ClientOptions* options, QWidget *parent) : base_page(parent), op(options)
{
	connect(parent, SIGNAL(updateOptions()), this, SLOT(updateAllOptions()));
	connect(this, SIGNAL(hotkeysChanged()), parent, SIGNAL(hotkeysChanged()));
	QVBoxLayout* pageLayout = new QVBoxLayout(this);

	tab_w = new QTabWidget();
	tab_w->addTab(new MainOptions(options),"Основные");
	tab_w->addTab(new DataBaseOptions(options),"БД");
	tab_w->addTab(new NetOptions(options), "Сетевые");
	tab_w->addTab(new LogAndNoticeOptions(options), "Журнал и уведомления");
	tab_w->addTab(new HotkeysOptions(options), "Клавишы быстрого вызова");

	QPushButton* save_btn = new QPushButton("Сохранить настройки");

	pageLayout->addWidget(tab_w);
	pageLayout->addWidget(save_btn, 0, Qt::AlignRight);
	pageLayout->addItem(new QSpacerItem(1, 80, QSizePolicy::Minimum,QSizePolicy::Expanding));


	connect(save_btn, SIGNAL(clicked()), this, SLOT(saveAllOptions()));
}

void OptionsPage::saveAllOptions()
{
	try
	{
		for(int i = 0, end = tab_w->count(); i < end; ++i)
			static_cast<MyOptions*>(tab_w->widget(i))->save();

		emit hotkeysChanged();
	}
	CATCH_EXCEPTION("OptionsPage::saveAllOptions()");
}

void OptionsPage::updateAllOptions()
{
	try
	{
		for(int i = 0, end = tab_w->count(); i < end; ++i)
			static_cast<MyOptions*>(tab_w->widget(i))->load();
	}
	CATCH_EXCEPTION("OptionsPage::updateAllOptions()");
}

