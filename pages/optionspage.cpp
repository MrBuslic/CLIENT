#include "optionspage.h"
#include "../AppServer.h"
#include "../MKPA_state.h"
#include "ArchivePage_ui.h"
#include "../common_functions/instruments.h"
#include <qfontcombobox.h>

static QString getIPRegExp()
{
	QString octet = "(?:[0-1]?[0-9]?[0-9]|2[0-4][0-9]|25[0-5])";
	return QString("^%1\\.%1\\.%1\\.%1$").arg(octet);
}

MySrvChooseDialog::MySrvChooseDialog(ClientOptions* options, QWidget* parent) : QDialog(parent), op(options)
{
		setWindowFlags(Qt::Dialog | Qt::CustomizeWindowHint | Qt::WindowCloseButtonHint);

		QLabel* lab = new QLabel("Выберите конфигурацию:");
		QVBoxLayout* v_lay = new QVBoxLayout(this);
		v_lay->addWidget(lab);
		QHBoxLayout* h_lay = new QHBoxLayout;
		makeSrvCheckButtons();
		accept_btn = new QPushButton("Подтвердить");
		reject_btn = new QPushButton("Отмена");
		
		h_lay->addWidget(srvCheckButtonsBox);
		v_lay->addLayout(h_lay);
		show_dial_cb = new QCheckBox(this);
		show_dial_cb->setText("больше не выводить сообщение");
		QHBoxLayout* h_lay2 = new QHBoxLayout;
		v_lay->addWidget(show_dial_cb, 0, Qt::AlignLeft);
		h_lay2->addWidget(accept_btn, 0, Qt::AlignLeft);
		h_lay2->addWidget(reject_btn, 0, Qt::AlignRight);
		v_lay->addLayout(h_lay2);

		connect(accept_btn, SIGNAL(clicked()), this, SLOT(accept()));
		connect(reject_btn, SIGNAL(clicked()), this, SLOT(reject()));
}


void MySrvChooseDialog::saveChoosenServers()
{
	op->set(ClientOptions::SHOW_KITS, !show_dial_cb->isChecked());

	QString add_srv_str = "", main_srv_str = "", another_str = "";

	foreach(QCheckBox* cb, chb_list)
	{
		if(cb->isChecked())
		{
			((cb->property("is_main").toBool()) ? main_srv_str : add_srv_str) += cb->property("name").toString() + ",";
			another_str += QString::number(cb->property("ind").toInt() + 1) + ",";
		}
	}

	main_srv_str.chop(1);
	add_srv_str.chop(1);
	if(another_str.isEmpty())
		another_str = "0";
	else
		another_str.chop(1);
	
	op->set(ClientOptions::MAIN_SERVERS, main_srv_str);
	op->set(ClientOptions::ADDITIONAL_SERVERS, add_srv_str);
	op->set(ClientOptions::ANOTHER_KIT_SERVS, another_str);
}

void MySrvChooseDialog::showServers()
{
	show_dial_cb->setChecked(false);

	foreach(QCheckBox* cb, chb_list)
			cb->setChecked(false);

	QStringList btns_list = op->get(ClientOptions::ANOTHER_KIT_SERVS).toString().split(",");
	if((btns_list.count() == 1 ) && !QRegExp("\\d+").exactMatch(btns_list.at(0)))
	{
		foreach(QCheckBox* cb, chb_list)
			cb->setChecked(true);
	}
	else
	{
		foreach(QString str, btns_list)
		{
			int num = str.toInt() - 1;
			if((num >= 0) && (num < chb_list.count()))
				chb_list.at(num)->setChecked(true);
		}
	}
}

QCheckBox* MySrvChooseDialog::addSrvCB(QString name, QString data, bool is_main)
{
	QCheckBox* cb = new QCheckBox(this);
	cb->setText(name);
	cb->setProperty("ind", chb_list.count());
	cb->setProperty("name", data);
	cb->setProperty("is_main", is_main);
	chb_list.push_back(cb);
	return cb;
}

void MySrvChooseDialog::makeSrvCheckButtons()
{
	srvCheckButtonsBox = new QGroupBox(this);
	srvCheckButtonsBox->setTitle("Сервера:");
	srvCheckButtonsBox->setFlat(true);
	addSrvCB("Сервер №1", "1");
	addSrvCB("Сервер №2", "2");
	addSrvCB("Кадровый сервер", "3");
	addSrvCB("Сервер КПА АСН-Е-М", "14");
	addSrvCB("Сервер КПРД-М", "15");
	addSrvCB("Монитор", "MON", false);
	addSrvCB("РМ МБК07", "MBK07", false);
	addSrvCB("РМ МБК04", "6");
	addSrvCB("БКОИ 1", "7");
	addSrvCB("БКОИ 2", "8");
	addSrvCB("БКОИ 3", "9");
	addSrvCB("КПА-МЧ1", "10");
	addSrvCB("КПА-МЧ2", "5");
	addSrvCB("ТЕСТ1003", "11");
	addSrvCB("ПК-СЭП", "12");
	addSrvCB("РМ МБК02", "13");

	QVBoxLayout *vbox = new QVBoxLayout;
	foreach(QCheckBox* cb, chb_list)
		vbox->addWidget(cb);
	
	vbox->addStretch(1);
	srvCheckButtonsBox->setLayout(vbox);
	connect(chb_list[0], SLOT(clicked(bool)), chb_list[4], SLOT(setChecked(bool)));//При выборе первого сервера сразу выбирается монитор

}
void MySrvChooseDialog::changeGroup(int num)
{
	srvCheckButtonsBox->setEnabled(true);
}

ROMCBKLoader::ROMCBKLoader(QString out_path, ClientOptions* options, QWidget* parent) : QPushButton(parent), path(out_path), op(options)
{
	setText("Запись файла образа СПО ЦБК");
	connect(this, SIGNAL(clicked()), this, SLOT(load()));
}

void ROMCBKLoader::load()
{
	try
	{
		//Trace T("ROMCBKLoader::load");
		QString in_path = QDir::toNativeSeparators(QFileDialog::getOpenFileName(this, "Файл образ СПО ЦБК", op->getPath(ClientOptions::ROM_LOAD_PATH), "Образы (*.rom)"));
		QWidget widg;
		op->setPath(ClientOptions::ROM_LOAD_PATH, in_path);
		instruments::showWaitMsg(&widg, "Идет загрузка файла на сервер...");
		QCoreApplication::processEvents();
		QString f_path = QString("%1\\%2").arg(path).arg(QFileInfo(in_path).fileName());
		//CopyFile(in_path.utf16(), f_path.utf16(), false);
		system(QString("copy %1 %2 /y").arg(in_path).arg(f_path).toStdString().c_str());
		widg.close();
		DWORD dw = GetLastError();
		if(dw != 0)
		{
			LPVOID lpMsgBuf = NULL;
			FormatMessage(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, NULL, dw, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),(LPTSTR) &lpMsgBuf, 0, NULL);
			QString err_msg = QString("Ошибка копирования файла образа: %1").arg(QString().fromStdWString((LPCTSTR)lpMsgBuf));
			QMessageBox::critical(0, "Операция копирования прервана", err_msg);
			LOGSMODEL::Instance().addProtocol(err_msg);
		}
	}
	CATCH_EXCEPTION("ROMCBKLoader::load()");
}

MyPathEditor::MyPathEditor(QString msg, pathType _type, QWidget* parent) 
	:	QGroupBox(parent), path_type(_type), files_filter("*.*")
{	
	//Trace T(QString("MyPathEditor::MyPathEditor msg %1 _type %2").arg(msg).arg(_type).toStdString());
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
	//Trace T(QString("MyPathEditor::setFilesFilter filter %1").arg(filter).toStdString());
	if(path_type == FILE_PATH)
		files_filter = filter;
}

bool MyPathEditor::browse()
{
	try
	{

		//Trace T("MyPathEditor::browse");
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
		//Trace T("MyPathEditor::validate");
		if(((path_type == DIR_PATH) && !QDir(line_edit->text()).exists()) || ((path_type == FILE_PATH) && !QFile(line_edit->text()).exists()))
		{
			QMessageBox::warning(this, label->text(),QString("%1 не существует").arg((path_type == DIR_PATH) ? "Директория" : "Файл"));
			if(!browse())
				line_edit->clear();
		}
	}
	CATCH_EXCEPTION("MyPathEditor::validate()");
}

FramesPathEditor::FramesPathEditor(QWidget* parent) : prev_path("")
{
	QHBoxLayout* h_layout = new QHBoxLayout(this);
    label = new QLabel("Путь к кадрам по умолчанию(на кадровой сервере)");
	setFont(instruments::mainFont());
    line_edit = new QLineEdit();
    h_layout->addWidget(label);
    h_layout->addWidget(line_edit);
	connect(line_edit, SIGNAL(editingFinished()), this, SLOT(validate()));
}

void FramesPathEditor::validate()
{
	QString path = line_edit->text();

	if(prev_path == path)
		return;

	if(path.contains(QRegExp("^\\w{1,2}\\:.*")))
		path.remove(QRegExp("^\\w{1,2}\\:"));

	path = QCoreApplication::applicationDirPath() + ((path.at(0) != '/') ? "/"  : "") + path;

	QDir dir(path);

	bool res = true;
	bool need_remove = !dir.exists(path);
	if(need_remove)
	{
		res = dir.mkpath(path);
		if(res)
			dir.rmpath(path);
		else
			QMessageBox::warning(this, label->text(), QString("%1 неправильный формат пути").arg(line_edit->text()));
	}

	if(res)
		prev_path = line_edit->text();
}

/**
 *!\class GrabLineEdit
 *	\brief Отображает комбинацию нажатых клавиш
 *	Обарбатывает нажатия клавиш и выводит комбинацию клавиш в поле редактирования клавиши быстрого доступа.
 */
class GrabLineEdit : public QLineEdit
{
public:
	/*
	*	\brief	Конструктор класса GrabLineEdit
	*	\param parent - родительский графический элемент
	*/
	GrabLineEdit(QWidget *parent) :	QLineEdit(parent) {	}
protected :
	/**
	*	\brief Обработка нажатия клавиш
	*	Формирует текстовую строку камбинации нажатых клавиш
	*	\param ev - событие
	*/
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
/**
 *!\class MainOptions
 *	\brief Основная страница настроек клиента.
 *	Настройки входных данных: путь к файлу со списком директив(название, параметры, ограничения ввода и т.д.), путь к корневой директории с пользовательскими процессами
 *	Настройки выходной информации: путь до протоколов ИОК, путь к директории с общим журналом и протоколом, путь к директории с файлами состояний устройств
 *	Обарбатывает нажатия клавиш и выводит комбинацию клавиш в поле редактирования клавиши быстрого доступа.
 */
class MainOptions: public MyOptions
{
public: 
	/*
	*	\brief Конструктор класса MainOptions
	*	\param options - настройки программы
	*	\param parent - родительский графический элемент
	*/
	MainOptions(ClientOptions* options, QWidget* parent = 0): MyOptions(options, parent)
	{
		QVBoxLayout* v_layout = new QVBoxLayout(this);

		prot_path_dial = new MyPathEditor("Протоколы ИОК");
		logs_path_dial = new MyPathEditor("Журнал и Протокол");
		dv_path_dial = new MyPathEditor("Состояния устройств");
		proc_path_dial = new MyPathEditor("Процессы (Информационное обеспечение контроля)");
		directives_path_dial = new MyPathEditor("Директивы", MyPathEditor::FILE_PATH);
		directives_path_dial->setFilesFilter("*.xml");
		load_rom_btn = new ROMCBKLoader(QString("\\\\%1\\rom").arg(op->get(ClientOptions::FIRST_SERVER_IP).toString()), options, this);
		change_kit_btn = new QPushButton("Выбор текущего комплекта");
		save_dev_et_btn = new QPushButton("Сохранить эталоны");
		save_dev_et_btn->setToolTip("Сохранить эталоны устройств и их зависимостей");

		frame_path_dial = new FramesPathEditor;

		QGroupBox* ibep_gr = new QGroupBox;
		ibep_gr->setTitle("Настройки ИБЭП");
		QHBoxLayout* ibep_lay = new QHBoxLayout(ibep_gr);

		ibep_lay->addWidget(new QLabel("Коррекция напр."));
		ibep_lay->addWidget(&u_korr_sb);

		ibep_lay->addWidget(new QLabel("Погреш. тока"));
		ibep_lay->addWidget(&i_delta_sb);

		ibep_lay->addWidget(new QLabel("Мин. граница напр."));
		ibep_lay->addWidget(&u_min_sb);

		ibep_lay->addWidget(new QLabel("Макс. граница напр."));
		ibep_lay->addWidget(&u_max_sb);

		QGroupBox* ctrl_resist_gr = new QGroupBox;
		ctrl_resist_gr->setTitle("Настройки сопр. утечки");
		QHBoxLayout* ctrl_resist_lay = new QHBoxLayout(ctrl_resist_gr);
		ctrl_resist_lay->addWidget(new QLabel("Контроль сопр. утечки"));
		ctrl_resist_lay->addWidget(&i_utechki_cb);

		QGroupBox* ctrl_u_gr = new QGroupBox;
		ctrl_u_gr->setTitle("Настройки контроля симметричности");
		QHBoxLayout* ctrl_u_lay = new QHBoxLayout(ctrl_u_gr);
		ctrl_u_lay->addWidget(new QLabel("Контроль симметричности утечки"));
		ctrl_u_lay->addWidget(&u_utechki_cb);


		QGroupBox* res_control_BAO_gr = new QGroupBox;
		res_control_BAO_gr->setTitle("Настройка контр. ресурса каналов БАО");
		
		cold_BAO.setText("Захоложенный");
		warm_BAO.setText("Теплый");
		QHBoxLayout* res_control_BAO_lay = new QHBoxLayout(res_control_BAO_gr);
		res_control_BAO_lay->addWidget(new QLabel("Контроль ресурса каналов БАО"));
		res_control_BAO_lay->addWidget(&res_control_BAO_cb);
		res_control_BAO_lay->addWidget(&cold_BAO);
		res_control_BAO_lay->addWidget(&warm_BAO);
		cold_BAO.setEnabled(false);
		warm_BAO.setEnabled(false);
//		connect(&res_control_BAO_cb, SIGNAL(clicked()), SLOT(control_BAO()));
		connect(&res_control_BAO_cb, &QCheckBox::stateChanged, this, &MainOptions::control_BAO);

		QGroupBox* ctrl_temp_bao_gr = new QGroupBox;
		ctrl_temp_bao_gr->setTitle("Настройка контр. темп. БАО");
		QHBoxLayout* ctrl_temp_bao_lay = new QHBoxLayout(ctrl_temp_bao_gr);
		ctrl_temp_bao_lay->addWidget(new QLabel("Контроль температуры БАО"));
		ctrl_temp_bao_lay->addWidget(&temp_control_BAO_cb);

//		connect(&temp_control_BAO_cb, &QCheckBox::stateChanged, this, &MainOptions::control_temp_BAO);

		QGroupBox* type_BAO_gr = new QGroupBox;
		type_BAO_gr->setTitle("Настройка типа БАО");
		bao_pri.setText("БАО ПрИ");
		bao_400.setText("БАО 4OO");
		QHBoxLayout * type_BAO_lay = new QHBoxLayout(type_BAO_gr);
		type_BAO_lay->addWidget(&bao_pri);
		type_BAO_lay->addWidget(&bao_400);


		QGroupBox* analog_temp_ctrl_gr = new QGroupBox;
		analog_temp_ctrl_gr->setTitle("Настройки контр. аналог. тд");
		QHBoxLayout* analog_temp_ctrl_lay = new QHBoxLayout(analog_temp_ctrl_gr);
		analog_temp_ctrl_lay->addWidget(new QLabel("Контроль аналоговых термодатчиков"));
		analog_temp_ctrl_lay->addWidget(&analog_temp_ctrl_cb);

		QHBoxLayout* iur_lay = new QHBoxLayout;
		iur_lay->addWidget(ibep_gr);
		iur_lay->addWidget(ctrl_resist_gr);
		iur_lay->addWidget(ctrl_u_gr);
		//iur_lay->addWidget(res_control_BAO_gr);
		iur_lay->addSpacerItem(new QSpacerItem(40, 20, 
				QSizePolicy::Expanding, QSizePolicy::Minimum));

		QHBoxLayout* bao_lay = new QHBoxLayout;
		bao_lay->addWidget(res_control_BAO_gr);
		bao_lay->addWidget(ctrl_temp_bao_gr);
		bao_lay->addWidget(type_BAO_gr);
		bao_lay->addWidget(analog_temp_ctrl_gr);
		bao_lay->addSpacerItem(new QSpacerItem(40, 20,
			QSizePolicy::Expanding, QSizePolicy::Minimum));

		v_layout->addWidget(directives_path_dial);
		v_layout->addWidget(proc_path_dial);
		v_layout->addWidget(new QLabel("Выходная информация"), 0, Qt::AlignHCenter);
		v_layout->addWidget(prot_path_dial);
		v_layout->addWidget(logs_path_dial);
		v_layout->addWidget(dv_path_dial);
		v_layout->addWidget(frame_path_dial);
		v_layout->addLayout(iur_lay);
		v_layout->addLayout(bao_lay);
		v_layout->addWidget(load_rom_btn, 0, Qt::AlignLeft);
		v_layout->addWidget(change_kit_btn, 0, Qt::AlignLeft);
		v_layout->addWidget(save_dev_et_btn, 0, Qt::AlignLeft);
		
		

		v_layout->addItem(new QSpacerItem(1, 20, QSizePolicy::Minimum, QSizePolicy::Expanding));
		

		connect(change_kit_btn, SIGNAL(clicked()), parent, SLOT(showServersCB()));
		connect(save_dev_et_btn, SIGNAL(clicked()), &ITCObject::Instance(), SIGNAL(saveEtalons()));
		load();
	}

	void control_BAO(int state)
	{
		if ((state == Qt::Checked))
		{
			cold_BAO.setEnabled(true);
			warm_BAO.setEnabled(true);
		}
		else
		{
			cold_BAO.setEnabled(false);
			warm_BAO.setEnabled(false);
		}
	}

/*	void control_temp_BAO(int state)
	{
		if ((state == Qt::Checked))
		{
			bao_pri.setEnabled(true);
			bao_400.setEnabled(true);
		}
		else
		{
			bao_pri.setEnabled(false);
			bao_400.setEnabled(false);
		}
	}*/

	 /**
	 *	\brief Сохранение настроек в файл
	 */
	void save()
	{
		try
		{
			op->set(ClientOptions::PROTOCOLS, prot_path_dial->getPath());
			op->set(ClientOptions::LOGS, logs_path_dial->getPath());
			op->set(ClientOptions::DV_STATUS, dv_path_dial->getPath());
			op->set(ClientOptions::DIRECTIVES, directives_path_dial->getPath());

			if (last_directives_path != directives_path_dial->getPath())
			{
				XMLReader::Instance().openFile(directives_path_dial->getPath(), QString());
				QMetaObject::invokeMethod(&ITCObject::Instance(), "updateDialogCommands");
				ITCObject::Instance().getAutoExecThread().getEvaluator()->updateCommands();
			}
			op->set(ClientOptions::PROCESSES, proc_path_dial->getPath());
			op->set(ClientOptions::FRAMES_PATH, frame_path_dial->getPath());
			op->set(ClientOptions::IBEP_U_KORR, u_korr_sb.value());
			op->set(ClientOptions::IBEP_I_DELTA, i_delta_sb.value());
			op->set(ClientOptions::IBEP_U_MIN, u_min_sb.value());
			op->set(ClientOptions::IBEP_U_MAX, u_max_sb.value());

			if (op->get(ClientOptions::CTRL_I_UTECHKI).toBool() != i_utechki_cb.isChecked())
			{
				op->set(ClientOptions::CTRL_I_UTECHKI, i_utechki_cb.isChecked());
				ITCObject::Instance().updateFlagResistCtrl(i_utechki_cb.isChecked()
					&& Evaluator::twoBSReady());
			}
			if (op->get(ClientOptions::CTRL_U_UTECHKI).toBool() != u_utechki_cb.isChecked())
			{
				op->set(ClientOptions::CTRL_U_UTECHKI, u_utechki_cb.isChecked());
				ITCObject::Instance().updateFlagUCtrl(u_utechki_cb.isChecked()
					&& Evaluator::twoBSReady());
			}

			if (op->get(ClientOptions::RES_CONTROL_BAO).toBool() != res_control_BAO_cb.isChecked())
			{
				op->set(ClientOptions::RES_CONTROL_BAO, res_control_BAO_cb.isChecked());
				ITCObject::Instance().setBAOFlags(res_control_BAO_cb.isChecked(), warm_BAO.isChecked());
			}	
			if (op->get(ClientOptions::warm_CONTROL_BAO).toBool() != warm_BAO.isChecked())
			{
				op->set(ClientOptions::warm_CONTROL_BAO, warm_BAO.isChecked());
				ITCObject::Instance().setBAOFlags(res_control_BAO_cb.isChecked(), warm_BAO.isChecked());
			}
			if (op->get(ClientOptions::BAO_TYPE).toBool() != bao_pri.isChecked())
			{
				op->set(ClientOptions::BAO_TYPE, bao_pri.isChecked());
				ITCObject::Instance().setBAOType(bao_pri.isChecked());
			}
			else if ((op->get(ClientOptions::TEMP_CONTROL_BAO).toBool() != temp_control_BAO_cb.isChecked()) && temp_control_BAO_cb.isChecked())
			{
				ITCObject::Instance().setBAOType(bao_pri.isChecked());
			}

			if (op->get(ClientOptions::TEMP_CONTROL_BAO).toBool() != temp_control_BAO_cb.isChecked())
			{
				op->set(ClientOptions::TEMP_CONTROL_BAO, temp_control_BAO_cb.isChecked());
				if (temp_control_BAO_cb.isChecked())
				{
					if (Evaluator::twoBSReady())
						ITCObject::Instance().startBAOTempCtrl(true);
				}
				else
				{
					ITCObject::Instance().startBAOTempCtrl(false);
				}
				//ITCObject::Instance().startBAOTempCtrl(temp_control_BAO_cb.isChecked() && Evaluator::twoBSReady());
			}

			if (op->get(ClientOptions::ANALOG_TD_CTRL).toBool() != analog_temp_ctrl_cb.isChecked())
			{
				op->set(ClientOptions::ANALOG_TD_CTRL, analog_temp_ctrl_cb.isChecked());
				ITCObject::Instance().startAnalogTdCtrl(analog_temp_ctrl_cb.isChecked());
			}

			QMetaObject::invokeMethod(&ITCObject::Instance(), "updateDefaultFramePath", 
						Qt::DirectConnection, Q_ARG(QString, frame_path_dial->getPath()));
		}
		CATCH_EXCEPTION("MainOptions::save()");
	}
	 /**
	 *	\brief Загрузка настроек из файла
	 */
	void load()
	{
		try
		{
			prot_path_dial->setPath(op->get(ClientOptions::PROTOCOLS).toString());
			logs_path_dial->setPath(op->get(ClientOptions::LOGS).toString());
			dv_path_dial->setPath(op->get(ClientOptions::DV_STATUS).toString());
			directives_path_dial->setPath(op->get(ClientOptions::DIRECTIVES).toString());
			last_directives_path = directives_path_dial->getPath();

			proc_path_dial->setPath(op->get(ClientOptions::PROCESSES).toString());
			frame_path_dial->setPath(op->get(ClientOptions::FRAMES_PATH).toString());
			u_korr_sb.setValue(op->get(ClientOptions::IBEP_U_KORR).toDouble());
			i_delta_sb.setValue(op->get(ClientOptions::IBEP_I_DELTA).toDouble());
			u_min_sb.setValue(op->get(ClientOptions::IBEP_U_MIN).toDouble());
			u_max_sb.setValue(op->get(ClientOptions::IBEP_U_MAX).toDouble());
			i_utechki_cb.setChecked(op->get(ClientOptions::CTRL_I_UTECHKI).toBool());
			u_utechki_cb.setChecked(op->get(ClientOptions::CTRL_U_UTECHKI).toBool());
			res_control_BAO_cb.setChecked(op->get(ClientOptions::RES_CONTROL_BAO).toBool());
			cold_BAO.setChecked(!op->get(ClientOptions::warm_CONTROL_BAO).toBool());
			warm_BAO.setChecked(op->get(ClientOptions::warm_CONTROL_BAO).toBool());
			ITCObject::Instance().setBAOFlags(res_control_BAO_cb.isChecked(), warm_BAO.isChecked());
			temp_control_BAO_cb.setChecked(op->get(ClientOptions::TEMP_CONTROL_BAO).toBool());
			bao_400.setChecked(!op->get(ClientOptions::BAO_TYPE).toBool());
			bao_pri.setChecked(op->get(ClientOptions::BAO_TYPE).toBool());
			ITCObject::Instance().setBAOType(bao_pri.isChecked());
			analog_temp_ctrl_cb.setChecked(op->get(ClientOptions::ANALOG_TD_CTRL).toBool());
		}
		CATCH_EXCEPTION("MainOptions::load()");
	}
private:
	///Редактор пути к файлу с директивами
	MyPathEditor* directives_path_dial;
	///Редактор пути к директории с пользовательскими процессами
	MyPathEditor* proc_path_dial;
	///Редактор пути к директории с протоколами ИОК
	MyPathEditor* prot_path_dial;
	///Редактор пути к директории с журналом и протоколом
	MyPathEditor* logs_path_dial;
	///Редактор пути к директории c файлами состояний устройств
	MyPathEditor* dv_path_dial;
	///Кнопка записи образа СПО ЦБК
	ROMCBKLoader* load_rom_btn;
	QPushButton* change_kit_btn;
	QPushButton* save_dev_et_btn;
	FramesPathEditor* frame_path_dial;
	QDoubleSpinBox u_korr_sb;
	QDoubleSpinBox u_min_sb;
	QDoubleSpinBox u_max_sb;
	QDoubleSpinBox i_delta_sb;
	QCheckBox i_utechki_cb;
	QCheckBox u_utechki_cb;
	QString last_directives_path;
	QCheckBox res_control_BAO_cb;
	QRadioButton cold_BAO;
	QRadioButton warm_BAO;
	QCheckBox temp_control_BAO_cb;
	QRadioButton bao_pri;
	QRadioButton bao_400;
	QCheckBox analog_temp_ctrl_cb;
//private slots:
//	void control_BAO(int state);
};

///**
// *!\class DataBaseOptions
// *	\brief Страница настроек БД.
// *	Настройки: имя таблицы, порт БД 
// */
//class DataBaseOptions: public MyOptions
//{
//public: 
//	/*
//	*	\brief Конструктор класса DataBaseOptions
//	*	\param options - настройки программы
//	*	\param parent - родительский графический элемент
//	*/
//	DataBaseOptions(ClientOptions* options, QWidget* parent = 0): MyOptions(options, parent)
//	{
//		QVBoxLayout* v_layout = new QVBoxLayout(this);
//	
//		//////////////////////////////порт + имя коллекции//////////////////////////////
//		QHBoxLayout* h_layout = new QHBoxLayout;
//
//		port_spinbox = new QSpinBox(this);
//		port_spinbox->setMinimum(1);
//		port_spinbox->setMaximum(65535);
//
//		col_name_edit = new QLineEdit(this);//имя коллекции
//		col_name_edit->setValidator(new QRegExpValidator(QRegExp("(\\w+)")));
//
//		h_layout->addWidget(new QLabel("порт:", this));
//		h_layout->addWidget(port_spinbox);
//		h_layout->addWidget(new QLabel("имя таблицы:", this));
//		h_layout->addWidget(col_name_edit, 0, Qt::AlignLeft);
//		h_layout->addItem(new QSpacerItem(20, 1, QSizePolicy::Expanding,QSizePolicy::Minimum));
//		h_layout->setMargin(0);
//		////////////////////////////////////////////////////////////////////////////////
//
//		v_layout->addLayout(h_layout);
//		v_layout->addItem(new QSpacerItem(1,20,QSizePolicy::Minimum,QSizePolicy::Expanding));
//
//		load();
//	}
//	/**
//	 *	\brief Сохранение настроек в файл
//	 */
//	void save()
//	{
//		try
//		{
//			//Trace T("DataBaseOptions::save");
//			op->set(ClientOptions::DB_PORT, port_spinbox->value());
//			op->set(ClientOptions::DB_COL_NAME, col_name_edit->text());
//		}
//		CATCH_EXCEPTION("DataBaseOptions::save()");
//	}
//	/**
//	 *	\brief Загрузка настроек из файла
//	 */
//	void load()
//	{
//		try
//		{
//			//Trace T("DataBaseOptions::load");
//			col_name_edit->setText(op->get(ClientOptions::DB_COL_NAME).toString());
//			port_spinbox->setValue(op->get(ClientOptions::DB_PORT).toInt());
//		}
//		CATCH_EXCEPTION("DataBaseOptions::load()");
//	}
//private:
//	///Редактор имени таблицы
//	QLineEdit* col_name_edit;
//	///Редактор номера порта БД
//	QSpinBox* port_spinbox;
//};

/**
 *!\class NetOptions
 *	\brief Страница сетевых настроек.
 *	Настройки: адрес первого сервера, адрес второго сервера
 */
class NetOptions: public MyOptions
{
public: 
	/*
	*	\brief Конструктор класса DataBaseOptions
	*	\param options - настройки программы
	*	\param parent - родительский графический элемент
	*/
	NetOptions(ClientOptions* options, QWidget* parent = 0): MyOptions(options, parent)
	{
		QVBoxLayout* v_layout = new QVBoxLayout(this);

		QGridLayout* g_lay = new QGridLayout();
		g_lay->addWidget(new QLabel("Адрес сервера №1"), 0, 0);
		first_srv_le = createIPLineEdit();
		g_lay->addWidget(first_srv_le, 0, 1);
		g_lay->addItem(new QSpacerItem(20, 1, QSizePolicy::Expanding, QSizePolicy::Minimum), 0, 2);

		g_lay->addWidget(new QLabel("Адрес сервера №2"), 1, 0);
		second_srv_le = createIPLineEdit();
		g_lay->addWidget(second_srv_le, 1, 1);
		g_lay->addItem(new QSpacerItem(20, 1, QSizePolicy::Expanding, QSizePolicy::Minimum), 1, 2);

		g_lay->addWidget(new QLabel("Адрес сервера №3"), 2, 0);
		third_srv_le = createIPLineEdit();
		g_lay->addWidget(third_srv_le, 2, 1);
		g_lay->addItem(new QSpacerItem(20, 1, QSizePolicy::Expanding, QSizePolicy::Minimum), 2, 2);

		g_lay->addWidget(new QLabel("Адрес монитора  "), 3, 0);
		monitor_le = createIPLineEdit();
		g_lay->addWidget(monitor_le, 3, 1);
		g_lay->addItem(new QSpacerItem(20, 1, QSizePolicy::Expanding, QSizePolicy::Minimum), 3, 2);

		g_lay->addWidget(new QLabel("Адрес сервера КПА-МЧ №1"), 4, 0);
		kpa_mch1_srv_le = createIPLineEdit();
		g_lay->addWidget(kpa_mch1_srv_le, 4, 1);
		g_lay->addItem(new QSpacerItem(20, 1, QSizePolicy::Expanding, QSizePolicy::Minimum), 4, 2);

		g_lay->addWidget(new QLabel("Адрес сервера КПА-МЧ №2"), 5, 0);
		kpa_mch2_srv_le = createIPLineEdit();
		g_lay->addWidget(kpa_mch2_srv_le, 5, 1);
		g_lay->addItem(new QSpacerItem(20, 1, QSizePolicy::Expanding, QSizePolicy::Minimum), 5, 2);

		g_lay->addWidget(new QLabel("Адрес сервера ТЕСТ1003"), 6, 0);
		test1003_srv_le = createIPLineEdit();
		g_lay->addWidget(test1003_srv_le, 6, 1);
		g_lay->addItem(new QSpacerItem(20, 1, QSizePolicy::Expanding, QSizePolicy::Minimum), 6, 2);

		g_lay->addWidget(new QLabel("Адрес сервера КСОИ БКОИ №1"), 7, 0);
		bkoi1_srv_le = createIPLineEdit();
		g_lay->addWidget(bkoi1_srv_le, 7, 1);
		g_lay->addItem(new QSpacerItem(20, 1, QSizePolicy::Expanding, QSizePolicy::Minimum), 7, 2);

		g_lay->addWidget(new QLabel("Адрес сервера КСОИ БКОИ №2"), 8, 0);
		bkoi2_srv_le = createIPLineEdit();
		g_lay->addWidget(bkoi2_srv_le, 8, 1);
		g_lay->addItem(new QSpacerItem(20, 1, QSizePolicy::Expanding, QSizePolicy::Minimum), 8, 2);

		g_lay->addWidget(new QLabel("Адрес сервера КСОИ БКОИ №3"), 9, 0);
		bkoi3_srv_le = createIPLineEdit();
		g_lay->addWidget(bkoi3_srv_le, 9, 1);
		g_lay->addItem(new QSpacerItem(20, 1, QSizePolicy::Expanding, QSizePolicy::Minimum), 9, 2);

		g_lay->addWidget(new QLabel("Тип ИБЭП"), 10, 0);
		ibep_type_cb = new QComboBox();
		ibep_type_cb->insertItem(IBEPClass::OLD, "Старый");
		ibep_type_cb->insertItem(IBEPClass::NEW, "Новый");
		g_lay->addWidget(ibep_type_cb, 10, 1);
		g_lay->addItem(new QSpacerItem(20, 1, QSizePolicy::Expanding, QSizePolicy::Minimum), 10, 2);

		g_lay->addWidget(new QLabel("Адреc контроллера ИБЭП"), 11, 0);
		ibep_ip_le = createIPLineEdit();
		g_lay->addWidget(ibep_ip_le, 11, 1);
		g_lay->addItem(new QSpacerItem(20, 1, QSizePolicy::Expanding, QSizePolicy::Minimum), 11, 2);

		g_lay->addWidget(new QLabel("Порт контроллера ИБЭП"), 12, 0);
		ibep_port_sp = new QSpinBox();
		ibep_port_sp->setMaximum(0xFFFF);
		g_lay->addWidget(ibep_port_sp, 12, 1);
		g_lay->addItem(new QSpacerItem(20, 1, QSizePolicy::Expanding, QSizePolicy::Minimum), 12, 2);

		g_lay->addWidget(new QLabel("Адреc измерителя напр./тока"), 13, 0);
		ui_ip_le = createIPLineEdit();
		g_lay->addWidget(ui_ip_le, 13, 1);
		g_lay->addItem(new QSpacerItem(20, 1, QSizePolicy::Expanding, QSizePolicy::Minimum), 13, 2);

		g_lay->addWidget(new QLabel("Порт измерителя напр./тока"), 14, 0);
		ui_port_sp = new QSpinBox();
		ui_port_sp->setMaximum(0xFFFF);
		g_lay->addWidget(ui_port_sp, 14, 1);
		g_lay->addItem(new QSpacerItem(20, 1, QSizePolicy::Expanding, QSizePolicy::Minimum), 14, 2);

		g_lay->addWidget(new QLabel("Адрес сервера КПА АСН-Е-М"), 15, 0);
		asn_srv_le = createIPLineEdit();
		g_lay->addWidget(asn_srv_le, 15, 1);
		g_lay->addItem(new QSpacerItem(20, 1, QSizePolicy::Expanding, QSizePolicy::Minimum), 15, 2);

		g_lay->addWidget(new QLabel("Адрес сервера КПРД-М"), 16, 0);
		kprdm_srv_le = createIPLineEdit();
		g_lay->addWidget(kprdm_srv_le, 16, 1);
		g_lay->addItem(new QSpacerItem(20, 1, QSizePolicy::Expanding, QSizePolicy::Minimum), 16, 2);

		v_layout->addLayout(g_lay);
		v_layout->addItem(new QSpacerItem(1, 20, QSizePolicy::Minimum, QSizePolicy::Expanding));
		load();
	}
	/**
	 *	\brief Сохранение настроек в файл
	 */
	void save()
	{
		try
		{
			//Trace T("NetOptions::save");
			op->set(ClientOptions::FIRST_SERVER_IP, first_srv_le->text());
			op->set(ClientOptions::SECOND_SERVER_IP, second_srv_le->text());
			op->set(ClientOptions::FRAME_SERVER_IP, third_srv_le->text());
			op->set(ClientOptions::ASN_SERVER_IP, asn_srv_le->text());
			op->set(ClientOptions::KPRDM_SERVER_IP, kprdm_srv_le->text());
			op->set(ClientOptions::KPA_MCH1_SERVER_IP, kpa_mch1_srv_le->text());
			op->set(ClientOptions::KPA_MCH2_SERVER_IP, kpa_mch2_srv_le->text());
			op->set(ClientOptions::TEST1003_SERVER_IP, test1003_srv_le->text());
			op->set(ClientOptions::MONITOR_IP, monitor_le->text());

			op->set(ClientOptions::BKOI1_SERVER_IP, bkoi1_srv_le->text());
			op->set(ClientOptions::BKOI2_SERVER_IP, bkoi2_srv_le->text());
			op->set(ClientOptions::BKOI3_SERVER_IP, bkoi3_srv_le->text());

			op->set(ClientOptions::IBEP_TYPE, ibep_type_cb->currentIndex());
			op->set(ClientOptions::IBEP_IP, ibep_ip_le->text());
			op->set(ClientOptions::IBEP_PORT, ibep_port_sp->value());
			op->set(ClientOptions::UI_IP, ui_ip_le->text());
			op->set(ClientOptions::UI_PORT, ui_port_sp->value());

		}
		CATCH_EXCEPTION("NetOptions::save()");
	}
	/**
	 *	\brief Загрузка настроек из файла
	 */
	void load()
	{
		try
		{
			//Trace T("NetOptions::load");
			first_srv_le->setText(op->get(ClientOptions::FIRST_SERVER_IP).toString());
			second_srv_le->setText(op->get(ClientOptions::SECOND_SERVER_IP).toString());
			third_srv_le->setText(op->get(ClientOptions::FRAME_SERVER_IP).toString());
			asn_srv_le->setText(op->get(ClientOptions::ASN_SERVER_IP).toString());
			kprdm_srv_le->setText(op->get(ClientOptions::KPRDM_SERVER_IP).toString());
			kpa_mch1_srv_le->setText(op->get(ClientOptions::KPA_MCH1_SERVER_IP).toString());
			kpa_mch2_srv_le->setText(op->get(ClientOptions::KPA_MCH2_SERVER_IP).toString());
			test1003_srv_le->setText(op->get(ClientOptions::TEST1003_SERVER_IP).toString());

			bkoi1_srv_le->setText(op->get(ClientOptions::BKOI1_SERVER_IP).toString());
			bkoi2_srv_le->setText(op->get(ClientOptions::BKOI2_SERVER_IP).toString());
			bkoi3_srv_le->setText(op->get(ClientOptions::BKOI3_SERVER_IP).toString());

			monitor_le->setText(op->get(ClientOptions::MONITOR_IP).toString());

			ibep_type_cb->setCurrentIndex(op->get(ClientOptions::IBEP_TYPE).toInt());
			ibep_ip_le->setText(op->get(ClientOptions::IBEP_IP).toString());
			ibep_port_sp->setValue(op->get(ClientOptions::IBEP_PORT).toUInt());
			ui_ip_le->setText(op->get(ClientOptions::UI_IP).toString());
			ui_port_sp->setValue(op->get(ClientOptions::UI_PORT).toUInt());
		}
		CATCH_EXCEPTION("NetOptions::load()");
	}
private:
	QLineEdit* monitor_le;
	///Редактор ip - адреса первого сервера
	QLineEdit* first_srv_le;
	///Редактор ip - адреса второго сервера
	QLineEdit* second_srv_le;
	QLineEdit* third_srv_le;
	QLineEdit* asn_srv_le;
	QLineEdit* kprdm_srv_le;
	QLineEdit* kpa_mch1_srv_le;
	QLineEdit* kpa_mch2_srv_le;
	QLineEdit* test1003_srv_le;
	QLineEdit* bkoi1_srv_le;
	QLineEdit* bkoi2_srv_le;
	QLineEdit* bkoi3_srv_le;
	QComboBox* ibep_type_cb;
	QLineEdit* ui_ip_le;
	QLineEdit* ibep_ip_le;
	QSpinBox* ui_port_sp;
	QSpinBox* ibep_port_sp;
	/**
	 *	\brief Создает графический элемент редактирования и валидации ip - адреса
	 *	\return Графический элемент редактирования и валидации ip - адреса
	 */
	QLineEdit* createIPLineEdit(QString ip = "127.0.0.1")
	{
		try
		{
			//Trace T("NetOptions::createIPLineEdit");
			QLineEdit* line_edit = new QLineEdit();
			line_edit->setValidator(new QRegExpValidator(QRegExp(getIPRegExp()), this));
			line_edit->setText(ip);
			return line_edit;
		}
		CATCH_EXCEPTION("NetOptions::createIPLineEdit()");
		return 0;
	}
};

/**
 *!\class LogAndNoticeOptions
 *	\brief Страница настроек журнала и уведомлений.
 *	Настройки: 
 *	- флаг переноса ОКов
 *	- флаг отображения имени ОКов
 *	- максимальное количество результатов выполнения процессов(автоматический режим)
 *	- флаг вывода сообщений подтверждения начала выполнения(авт. и диал. режимы)
 */
class LogAndNoticeOptions: public MyOptions
{
public: 
	/*
	*	\brief Конструктор класса LogAndNoticeOptions
	*	\param options - настройки программы
	*	\param parent - родительский графический элемент
	*/
	LogAndNoticeOptions(ClientOptions* options, QWidget* parent = 0): MyOptions(options, parent)
	{
		QVBoxLayout* v_layout = new QVBoxLayout(this);

		word_wrap_chb = new QCheckBox("Перенос ОК");
		show_ok_name_chb = new QCheckBox("Отображать название ОК");
		decode_ok_chb = new QCheckBox("Расшифровка ОК");
		log_to_db_chb = new QCheckBox("Запись журанала в БД");
		confirm_msg_chb = new QCheckBox("Вывод сообщений подтверждения готовности к выполнению ИОКов/директив");
		open_log_btn.setText("Открыть файл журнала/протокола");
		mko_msg_chb = new QCheckBox("Отображение сообщений МКО");
		semantic_chb = new QCheckBox("Семантический анализ");

		connect(&open_log_btn, SIGNAL(clicked()), parent, SLOT(openLogFile()));

		QHBoxLayout* h_layout = new QHBoxLayout;
		h_layout->addWidget(show_ok_name_chb, 0, Qt::AlignLeft);
		h_layout->addWidget(mko_msg_chb, 0, Qt::AlignLeft);
		

		QHBoxLayout* h_layout2 = new QHBoxLayout;
		recent_list_sp = new QSpinBox();
		recent_list_sp->setMaximum(1000);
		h_layout2->addWidget(new QLabel("Длина списка результатов выполнения режима \"Автомат\""));
		h_layout2->addWidget(recent_list_sp);
		h_layout2->addItem(new QSpacerItem(20, 1, QSizePolicy::Expanding, QSizePolicy::Minimum));

		QHBoxLayout* h_layout3 = new QHBoxLayout;
		h_layout3->addWidget(confirm_msg_chb, 0, Qt::AlignLeft);
		h_layout3->addWidget(&open_log_btn, 0, Qt::AlignLeft);

		main_font_size_sb = new QSpinBox();
		main_font_size_sb->setMaximum(50);

		journal_font_size_sb  = new QSpinBox();
		journal_font_size_sb->setMaximum(50);

		editor_font_size_sb  = new QSpinBox();
		editor_font_size_sb->setMaximum(50);

		QHBoxLayout* h_layout4 = new QHBoxLayout;
		h_layout4->addWidget(new QLabel("Размер шрифта программы"));
		h_layout4->addWidget(main_font_size_sb, 0, Qt::AlignLeft);
		h_layout4->addItem(new QSpacerItem(20, 1, QSizePolicy::Expanding, QSizePolicy::Minimum));
		h_layout4->addWidget(new QLabel("Размер шрифта журнала"));
		h_layout4->addWidget(journal_font_size_sb, 0, Qt::AlignLeft);
		h_layout4->addItem(new QSpacerItem(20, 1, QSizePolicy::Expanding, QSizePolicy::Minimum));

		font_combo = new QFontComboBox();

		QHBoxLayout* h_layout5 = new QHBoxLayout;
		h_layout5->addWidget(new QLabel("Размер шрифта редактора"));
		h_layout5->addWidget(editor_font_size_sb, 0, Qt::AlignLeft);
		h_layout5->addItem(new QSpacerItem(20, 1, QSizePolicy::Expanding, QSizePolicy::Minimum));

		QHBoxLayout* h_layout6 = new QHBoxLayout;
		h_layout6->addWidget(new QLabel("Шрифт редактора"));
		h_layout6->addWidget(font_combo, 0, Qt::AlignLeft);
		h_layout6->addItem(new QSpacerItem(20, 1, QSizePolicy::Expanding, QSizePolicy::Minimum));

		QHBoxLayout* h_layout7 = new QHBoxLayout;
		h_layout7->addWidget(word_wrap_chb, 0, Qt::AlignLeft);
		h_layout7->addWidget(log_to_db_chb, 0, Qt::AlignLeft);
		
		QHBoxLayout* h_layout8 = new QHBoxLayout;
		h_layout8->addWidget(decode_ok_chb, 0, Qt::AlignLeft);
		h_layout8->addWidget(semantic_chb, 0, Qt::AlignLeft);
		

		v_layout->addWidget(new QLabel("Настройки окна сообщений"), 0, Qt::AlignLeft);
		v_layout->addLayout(h_layout);
		v_layout->addLayout(h_layout7);
		v_layout->addLayout(h_layout8);
		v_layout->addLayout(h_layout2);
		v_layout->addLayout(h_layout3);
		v_layout->addLayout(h_layout4);
		v_layout->addLayout(h_layout5);
		v_layout->addLayout(h_layout6);
		
		v_layout->addItem(new QSpacerItem(1, 20, QSizePolicy::Minimum,QSizePolicy::Expanding));

		load();

		connect(decode_ok_chb, SIGNAL(clicked(bool)), show_ok_name_chb, SLOT(setEnabled(bool)));
		connect(decode_ok_chb, SIGNAL(clicked(bool)), word_wrap_chb,	SLOT(setEnabled(bool)));
		
	}	
	/**
	 *	\brief Сохранение настроек в файл
	 */
	void save()
	{
		try
		{
			//Trace T("LogAndNoticeOptions::save");
			op->set(ClientOptions::LN_OK_WORD_WRAP, word_wrap_chb->isChecked());
			op->set(ClientOptions::LN_OK_SHOW_NAME, show_ok_name_chb->isChecked());
			op->set(ClientOptions::LN_OK_SHOW, decode_ok_chb->isChecked());
			op->set(ClientOptions::LN_LOG_DB, log_to_db_chb->isChecked());
			op->set(ClientOptions::LN_CONFIRM_MSG, confirm_msg_chb->isChecked());
			op->set(ClientOptions::LN_RECENT_LIST_MAX, recent_list_sp->value());
			op->set(ClientOptions::LN_MAIN_FONT_SIZE, main_font_size_sb->value());
			op->set(ClientOptions::LN_JOURNAL_FONT_SIZE, journal_font_size_sb->value());
			op->set(ClientOptions::LN_EDITOR_FONT_SIZE, editor_font_size_sb->value());
			op->set(ClientOptions::LN_EDITOR_FONT, font_combo->currentText());
			op->set(ClientOptions::LN_MKO_MSG_SHOW, mko_msg_chb->isChecked());
			op->set(ClientOptions::LN_SEMANTIC_ANALYZER, semantic_chb->isChecked());
	
			LOGSMODEL::Instance().updateLogOptions();
		}
		CATCH_EXCEPTION("LogAndNoticeOptions::save()");
	}
	/**
	 *	\brief Загрузка настроек из файла
	 */
	void load()
	{
		try
		{
			//Trace T("LogAndNoticeOptions::load");
			word_wrap_chb->setChecked(op->get(ClientOptions::LN_OK_WORD_WRAP).toBool());
			show_ok_name_chb->setChecked(op->get(ClientOptions::LN_OK_SHOW_NAME).toBool());
			decode_ok_chb->setChecked(op->get(ClientOptions::LN_OK_SHOW).toBool());
			log_to_db_chb->setChecked(op->get(ClientOptions::LN_LOG_DB).toBool());
			confirm_msg_chb->setChecked(op->get(ClientOptions::LN_CONFIRM_MSG).toBool());
			recent_list_sp->setValue(op->get(ClientOptions::LN_RECENT_LIST_MAX).toInt());
			main_font_size_sb->setValue(op->get(ClientOptions::LN_MAIN_FONT_SIZE).toInt());
			journal_font_size_sb->setValue(op->get(ClientOptions::LN_JOURNAL_FONT_SIZE).toInt());
			editor_font_size_sb->setValue(op->get(ClientOptions::LN_EDITOR_FONT_SIZE).toInt());
			font_combo->setCurrentIndex(font_combo->findText(op->get(ClientOptions::LN_EDITOR_FONT).toString()));
			mko_msg_chb->setChecked(op->get(ClientOptions::LN_MKO_MSG_SHOW).toBool());
			semantic_chb->setChecked(op->get(ClientOptions::LN_SEMANTIC_ANALYZER).toBool());

			show_ok_name_chb->setEnabled(decode_ok_chb->isChecked());
			word_wrap_chb->setEnabled(decode_ok_chb->isChecked());
		}
		CATCH_EXCEPTION("LogAndNoticeOptions::load()");
	}
private:
	QPushButton open_log_btn;
	///Редактор максимального количества результатов выполнения процессов
	QSpinBox* recent_list_sp;
	///Флаг переноса ОКов
	QCheckBox* word_wrap_chb;
	QCheckBox* decode_ok_chb;
	QCheckBox* log_to_db_chb;
	QCheckBox* mko_msg_chb;
	QCheckBox* semantic_chb;
	///Флаг отображения имени ОКов
	QCheckBox* show_ok_name_chb;
	//Флаг вывода сообщений подтверждения начала выполнения
	QCheckBox* confirm_msg_chb;
	QSpinBox* main_font_size_sb;
	QSpinBox* journal_font_size_sb;
	QSpinBox* editor_font_size_sb;
	QFontComboBox* font_combo;
};

/**
 *!\class HotkeysOptions
 *	\brief Страница настройки клавиш быстрого вызова
 *	Настройки: выполнить/остановить, добавить, удалить, сохранить, загрузить, очистить очередь, отладить, проверка, запуск/пауза, смена типа сообщений, поиск директивы
 */
class HotkeysOptions: public MyOptions
{
public: 
	/*
	*	\brief Конструктор класса HotkeysOptions
	*	\param options - настройки программы
	*	\param parent - родительский графический элемент
	*/
	HotkeysOptions(ClientOptions* options, QWidget* parent = 0): MyOptions(options, parent)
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
		find_btn_hk = new GrabLineEdit(this);
		addHK(find_btn_hk, 10, "Поиск директивы");

		load();
	}	
	/**
	 *	\brief Сохранение настроек в файл
	 */
	void save()
	{
		try
		{
			//Trace T("HotkeysOptions::save");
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
			op->set(ClientOptions::HK_FIND, find_btn_hk->text());
		}
		CATCH_EXCEPTION("HotkeysOptions::save()");
	}
	/**
	 *	\brief Загрузка настроек из файла
	 */
	void load()
	{
		try
		{
			//Trace T("HotkeysOptions::load");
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
			find_btn_hk->setText(op->get(ClientOptions::HK_FIND).toString());
		}
		CATCH_EXCEPTION("HotkeysOptions::load()");
	}
private:
	///Схема расположение графический элементов на страницце
	QGridLayout* grid_layout;
	/**
	 *	\brief Добавление клавиши на страницу
	 *	\param btn_hk - кнопка
	 *	\param row - номер строки схемы
	 *	\param text - текст отображаемый на кнопке
	 */
	void addHK(GrabLineEdit* btn_hk, int row, QString text = "")
	{
		try
		{
			//Trace T("HotkeysOptions::addHK");
			grid_layout->addWidget(new QLabel(text), row, 0);
			grid_layout->addWidget(btn_hk, row, 1);
			grid_layout->addItem(new QSpacerItem(20,1,QSizePolicy::Expanding, QSizePolicy::Minimum), row, 2);
			grid_layout->addItem(new QSpacerItem(20,1,QSizePolicy::Expanding, QSizePolicy::Minimum), row, 3);
		}
		CATCH_EXCEPTION("HotkeysOptions::addHK()");
	}
	///Редактор клавиш быстрого вызова для кнопки "Выполнить/Остановить"
	GrabLineEdit* exe_btn_hk;
	///Редактор клавиш быстрого вызова для кнопки "Добавить
	GrabLineEdit* add_btn_hk;
	///Редактор клавиш быстрого вызова для кнопки "Удалить"
	GrabLineEdit* del_btn_hk;
	///Редактор клавиш быстрого вызова для кнопки "Сохранить"
	GrabLineEdit* save_btn_hk;
	///Редактор клавиш быстрого вызова для кнопки "Загрузить"
	GrabLineEdit* load_btn_hk;
	///Редактор клавиш быстрого вызова для кнопки "Очистить очередь"
	GrabLineEdit* clear_btn_hk;
	///Редактор клавиш быстрого вызова для кнопки "Отладить"
	GrabLineEdit* debug_btn_hk;
	///Редактор клавиш быстрого вызова для кнопки "Проверка"
	GrabLineEdit* check_btn_hk;
	///Редактор клавиш быстрого вызова для кнопки "Запуск/Пауза"
	GrabLineEdit* play_pause_btn_hk;
	///Редактор клавиш быстрого вызова для кнопки "Смена типа сообщений"
	GrabLineEdit* change_log_type_btn_hk;
	///Редактор клавиш быстрого вызова для кнопки "Поиск директивы"
	GrabLineEdit* find_btn_hk;
};

OptionsPage::OptionsPage(ClientOptions* options, QWidget *parent) : base_page(parent), op(options), f_path("")
{
	
	QVBoxLayout* pageLayout = new QVBoxLayout(this);

	tab_w = new QTabWidget();
	tab_w->addTab(new MainOptions(options, this),"Основные");
	//tab_w->addTab(new DataBaseOptions(options, this),"БД");
	tab_w->addTab(new NetOptions(options, this), "Сетевые");
	tab_w->addTab(new LogAndNoticeOptions(options, this), "Журнал и уведомления");
	tab_w->addTab(new HotkeysOptions(options, this), "Клавиши быстрого вызова");

	QPushButton* save_btn = new QPushButton("Сохранить настройки");

	pageLayout->addWidget(tab_w);
	pageLayout->addWidget(save_btn, 0, Qt::AlignRight);

	connect(save_btn, SIGNAL(clicked()), this, SLOT(saveAllOptions()));
	connect(save_btn, SIGNAL(clicked()), parent, SIGNAL(editorFontChanged()));
	connect(save_btn, SIGNAL(clicked()), parent, SIGNAL(hotkeysChanged()));

	QMetaObject::invokeMethod(&ITCObject::Instance(), "updateDefaultFramePath", 
		Qt::DirectConnection, Q_ARG(QString, options->get(ClientOptions::FRAMES_PATH).toString()));
}

void OptionsPage::saveAllOptions()
{
	try
	{
		//Trace T("OptionsPage::saveAllOptions");
		for(int i = 0, end = tab_w->count(); i < end; ++i)
			static_cast<MyOptions*>(tab_w->widget(i))->save();
	}
	CATCH_EXCEPTION("OptionsPage::saveAllOptions()");
}

void OptionsPage::updateAllOptions()
{
	try
	{
		//Trace T("OptionsPage::updateAllOptions");
		for(int i = 0, end = tab_w->count(); i < end; ++i)
			static_cast<MyOptions*>(tab_w->widget(i))->load();
	}
	CATCH_EXCEPTION("OptionsPage::updateAllOptions()");
}

void OptionsPage::openLogFile()
{
	QString fname = QFileDialog::getOpenFileName(this, "Файл журнал/протокол", f_path.isEmpty() ? QCoreApplication::applicationDirPath() : f_path, "Текстовый файл (*.log *.txt)");
	f_path = QFileInfo(fname).canonicalPath();
	FileDataWidget* fdw = new FileDataWidget(fname, this);
	fdw->setAttribute(Qt::WA_DeleteOnClose, true);
	fdw->show();

}
void OptionsPage::showServersCB()
{
		MySrvChooseDialog mscd(op);
		mscd.showServers();
		if(QDialog::Accepted == mscd.exec())
		{
			mscd.saveChoosenServers();
			if(QMessageBox::Ok == QMessageBox::information(0, "Применение настроек", "Для смены комплекта требуется перегрузка программы", QMessageBox::Ok, QMessageBox::Cancel))
			{
				QString f_name = QCoreApplication::applicationDirPath()+"/reboot_client.bat";
				if(!QFile::exists(f_name))
				{
					QFile file(f_name);
					if(file.open(QIODevice::WriteOnly|QIODevice::Text))
					{
						QString str("taskkill /F /IM \"client.exe\"\n");
						str += "taskkill /F /IM \"mongod.exe\"\n";
						str += QString("C:\\Windows\\System32\\runas.exe /savecred /user:%COMPUTERNAME%\\mkpa \"%1\"").arg(QCoreApplication::applicationFilePath());
						file.write(str.toLocal8Bit().data());
					}
					file.close();
				}
				std::system(f_name.toLocal8Bit().data());
			}
		}
}

