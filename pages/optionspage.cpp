#include "optionspage.h"
#include "../AppServer.h"
#include "../MKPA_state.h"
#include "../common_functions/instruments.h"

OptionsPage::OptionsPage(ClientOptions* options, QWidget *parent) : base_page(parent), op(options)
{
	QVBoxLayout* pageLayout = new QVBoxLayout(this);

	tab_w = new QTabWidget();
	
	mainOptions = new QGroupBox();
	DBOptions = new QGroupBox();

	makeMainOptions();
	makeDBOptions();
	pageLayout->addWidget(tab_w);
}

void OptionsPage::makeNetOptions()
{

}

void OptionsPage::makeMainOptions()
{
	QVBoxLayout* v_layout = new QVBoxLayout(mainOptions);

	QLabel* label = new QLabel("Выходная информация");
	MyPathEditor* prot_path_dial = new MyPathEditor("Протоколы ИОК", op->get(ClientOptions::PROTOCOL_PATH).toString());
	MyPathEditor* logs_path_dial = new MyPathEditor("Журнал и Протокол", op->get(ClientOptions::LOG_PATH).toString());
	MyPathEditor* db_path_dial = new MyPathEditor("Состояния устройств", op->get(ClientOptions::DV_STATUS_PATH).toString());

	v_layout->addWidget(prot_path_dial,0);
	v_layout->addWidget(logs_path_dial);
	v_layout->addWidget(db_path_dial);
	v_layout->addItem(new QSpacerItem(1,20,QSizePolicy::Minimum,QSizePolicy::Expanding));
	tab_w->addTab(mainOptions,"Общие");
}

void OptionsPage::makeDBOptions()
{
	QVBoxLayout* v_layout = new QVBoxLayout(DBOptions);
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

	tab_w->addTab(DBOptions,"БД");
}