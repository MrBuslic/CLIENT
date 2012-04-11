#include "optionspage.h"
#include "../AppServer.h"
#include "../MKPA_state.h"
#include "../common_functions/instruments.h"

class MainOptions: public QGroupBox
{
public: 
	MainOptions(ClientOptions* op, QWidget* parent=0): QGroupBox(parent)
	{
		QVBoxLayout* v_layout = new QVBoxLayout(this);

		MyPathEditor* prot_path_dial = new MyPathEditor("Протоколы ИОК", op->get(ClientOptions::PROTOCOLS).toString());
		MyPathEditor* logs_path_dial = new MyPathEditor("Журнал и Протокол", op->get(ClientOptions::LOGS).toString());
		MyPathEditor* db_path_dial = new MyPathEditor("Состояния устройств", op->get(ClientOptions::DV_STATUS).toString());

		v_layout->addWidget(new QLabel("Выходная информация"), 0, Qt::AlignHCenter);
		v_layout->addWidget(prot_path_dial);
		v_layout->addWidget(logs_path_dial);
		v_layout->addWidget(db_path_dial);
		v_layout->addItem(new QSpacerItem(1,20,QSizePolicy::Minimum,QSizePolicy::Expanding));
	}
};

class DataBaseOptions: public QGroupBox
{
public: 
	DataBaseOptions(ClientOptions* op, QWidget* parent=0): QGroupBox(parent)
	{
		QVBoxLayout* v_layout = new QVBoxLayout(this);

		MyPathEditor* app_path_dial = new MyPathEditor("Путь к приложению БД", op->get(ClientOptions::DB_APP_PATH).toString());
		MyPathEditor* db_path_dial = new MyPathEditor("Путь к БД", op->get(ClientOptions::DB_PATH).toString());
	
		//////////////////////////////порт + имя коллекции//////////////////////////////
		QHBoxLayout* h_layout = new QHBoxLayout;

		QSpinBox* port_spinbox = new QSpinBox;
		port_spinbox->setMinimum(20000);
		port_spinbox->setMaximum(65535);
		port_spinbox->setValue(op->get(ClientOptions::DB_PORT).toInt());

		QLineEdit* col_name_edit = new QLineEdit(op->get(ClientOptions::DB_COL_NAME).toString());//имя коллекции

		h_layout->addWidget(new QLabel("порт:"));
		h_layout->addWidget(port_spinbox);
		h_layout->addWidget(new QLabel("имя таблицы:"));
		h_layout->addWidget(col_name_edit);
		h_layout->addItem(new QSpacerItem(20,1,QSizePolicy::Maximum,QSizePolicy::Minimum));
		h_layout->setMargin(0);
		////////////////////////////////////////////////////////////////////////////////

		v_layout->addLayout(h_layout);
		v_layout->addWidget(app_path_dial);
		v_layout->addWidget(db_path_dial);
		v_layout->addItem(new QSpacerItem(1,20,QSizePolicy::Minimum,QSizePolicy::Expanding));
	}
};

class NetOptions: public QGroupBox
{
public: 
	NetOptions(ClientOptions* op, QWidget* parent=0): QGroupBox(parent)
	{
		QVBoxLayout* v_layout = new QVBoxLayout(this);

		QHBoxLayout* h_layout = new QHBoxLayout;

		h_layout->addWidget(new QLabel("Адрес сервера №1"));
		h_layout->addWidget(createIPLineEdit(op->get(ClientOptions::FIRST_SERVER_IP).toString()));
		h_layout->addItem(new QSpacerItem(20,1,QSizePolicy::Expanding,QSizePolicy::Minimum));

		QHBoxLayout* h_layout2 = new QHBoxLayout;

		h_layout2->addWidget(new QLabel("Адрес сервера №2"));
		h_layout2->addWidget(createIPLineEdit(op->get(ClientOptions::SECOND_SERVER_IP).toString()));
		h_layout2->addItem(new QSpacerItem(20,1,QSizePolicy::Expanding,QSizePolicy::Minimum));

		v_layout->addLayout(h_layout);
		v_layout->addLayout(h_layout2);
		v_layout->addItem(new QSpacerItem(1,20,QSizePolicy::Minimum,QSizePolicy::Expanding));
	}
private:
	QLineEdit* NetOptions::createIPLineEdit(QString ip)
	{
		QLineEdit* line_edit = new QLineEdit();
		//line_edit->setInputMask("000.000.000.000;_");
		QRegExp rx = QRegExp("^[0-2]?[0-9]?[0-9]\\.{3}[0-2]?[0-9]?[0-9]$");
		line_edit->setValidator(new QRegExpValidator(QRegExp(rx)));
		line_edit->setText(ip);
		return line_edit;
	}
};


class GraphicsOptions: public QGroupBox
{
public: 
	GraphicsOptions(ClientOptions* op, QWidget* parent=0): QGroupBox(parent)
	{
		QVBoxLayout* v_layout = new QVBoxLayout(this);
		
		QCheckBox* ch_box = new QCheckBox("Перенос ОК");
		ch_box->setCheckState(op->get(ClientOptions::GR_OK_WORD_WRAP).toBool() ? Qt::Checked : Qt::Unchecked);

		v_layout->addWidget(new QLabel("Настройки окна сообщений"),0,Qt::AlignHCenter);
		v_layout->addWidget(ch_box,0,Qt::AlignLeft);
		v_layout->addItem(new QSpacerItem(1,20,QSizePolicy::Minimum,QSizePolicy::Expanding));
	}
};



OptionsPage::OptionsPage(ClientOptions* options, QWidget *parent) : base_page(parent), op(options)
{
	QVBoxLayout* pageLayout = new QVBoxLayout(this);

	tab_w = new QTabWidget();
	tab_w->addTab(new MainOptions(options),"Основные");
	tab_w->addTab(new DataBaseOptions(options),"БД");
	tab_w->addTab(new NetOptions(options), "Сетевые");
	tab_w->addTab(new GraphicsOptions(options), "Графика");

	pageLayout->addWidget(tab_w);
}
