#ifndef SRVCONTROLLER_H
#define SRVCONTROLLER_H
#include <QtCore>
#include <QTime>
#include <QtGui>
#include "../AppServer.h"
#include "../common_functions/instruments.h"
#include "../client_options.h"

class MySrvChooseDialog : public QDialog
{
	Q_OBJECT
public:
	MySrvChooseDialog(ClientOptions* options, QWidget* parent = 0) : QDialog(parent), op(options)
	{
		
		setWindowFlags(Qt::SubWindow);
		
		QLabel* lab = new QLabel("Выберите конфигурацию:");
		QVBoxLayout* v_lay = new QVBoxLayout(this);
		v_lay->addWidget(lab);
		QHBoxLayout* h_lay = new QHBoxLayout;
		makeSrvGroupsBox();
		makeSrvCheckButtons();
		accept_btn = new QPushButton("Подтвердить");
		
		h_lay->addWidget(srvGroupsBox);
		h_lay->addWidget(srvCheckButtonsBox);
		v_lay->addLayout(h_lay);
		show_dial_cb = new QCheckBox(this);
		show_dial_cb->setText("больше не выводить сообщение");
		QHBoxLayout* h_lay2 = new QHBoxLayout;
		h_lay2->addWidget(show_dial_cb, 0, Qt::AlignLeft);
		h_lay2->addWidget(accept_btn, 0, Qt::AlignRight);
		v_lay->addLayout(h_lay2);
		connect(radio1, SIGNAL(clicked()), this, SLOT(changeGroup()));
		connect(radio2, SIGNAL(clicked()), this, SLOT(changeGroup()));
		connect(radio3, SIGNAL(clicked()), this, SLOT(changeGroup()));
		connect(accept_btn, SIGNAL(clicked()), this, SLOT(accept()));

		radio1->setChecked(true);
		radio1->click();
	}
	void saveChoosenServers()
	{
		op->set(ClientOptions::SHOW_KITS, !show_dial_cb->isChecked());

		QString tmp = "";


		if(checkBox1->isChecked())
			tmp += ",1";

		if(checkBox2->isChecked())
			tmp += ",2";

		if(checkBox3->isChecked())
			tmp += ",3";
		
		if(tmp.left(1) == ",")
			tmp.remove(0, 1);

		op->set(ClientOptions::MAIN_SERVERS, tmp);
		
		tmp = "";

		if(checkBox4->isChecked())
			tmp += ",MON";

		if(checkBox5->isChecked())
			tmp += ",MBK07";

		if(tmp.left(1) == ",")
			tmp.remove(0, 1);

		op->set(ClientOptions::ADDITIONAL_SERVERS, tmp);
	}
	void startKit(QString kit)
	{
		QList<QRadioButton *> rbList = findChildren<QRadioButton *>();
		if(!rbList.isEmpty())
		{
			auto itr = std::find_if(rbList.begin(), rbList.end(), [kit](QRadioButton * rb){return (rb->text() == kit);});
			if(itr !=rbList.end())
			{
				if(kit == "Другой")
				{
					QStringList btns_list = op->get(ClientOptions::ANOTHER_KIT_SERVS).toString().split(",");
					foreach(QString str, btns_list)
					{
						int num = str.toInt();
						if((num > 0) && (num < chb_list.count()))
							chb_list.at(num)->setChecked(true);
					}
				}
				(*itr)->click();
			}
		}
	}
private:
	ClientOptions* op;
	QRadioButton* radio1;
	QRadioButton* radio2;
	QRadioButton* radio3;
	QList<QCheckBox*> chb_list;
	QCheckBox* checkBox1;
	QCheckBox* checkBox2;
	QCheckBox* checkBox3;
	QCheckBox* checkBox4;
	QCheckBox* checkBox5;
	QGroupBox* srvGroupsBox;
	QGroupBox* srvCheckButtonsBox;
	QCheckBox* show_dial_cb;
	QPushButton* accept_btn;
	void makeSrvGroupsBox()
	{
		srvGroupsBox = new QGroupBox(this);
		srvGroupsBox->setTitle("Комплекты МКПА:");
		radio1 = new QRadioButton(this);
		radio1->setText("БКУПИ");
		radio2 = new QRadioButton(this);
		radio2->setText("МЦА");
		radio3 = new QRadioButton(this);
		radio3->setText("Другой");
		
		QVBoxLayout *vbox = new QVBoxLayout;
		vbox->addWidget(radio1);
		vbox->addWidget(radio2);
		vbox->addWidget(radio3);
		vbox->addStretch(1);
		srvGroupsBox->setLayout(vbox);
	}
	void makeSrvCheckButtons()
	{
		srvCheckButtonsBox = new QGroupBox(this);
		srvCheckButtonsBox->setTitle("Сервера:");
		srvCheckButtonsBox->setFlat(true);
		checkBox1 = new QCheckBox(this);
		checkBox1->setText("Сервер №1");
		checkBox2 = new QCheckBox(this);
		checkBox2->setText("Сервер №2");
		checkBox3 = new QCheckBox(this);
		checkBox3->setText("Сервер №3");
		checkBox4 = new QCheckBox(this);
		checkBox4->setText("Монитор");
		checkBox5 = new QCheckBox(this);
		checkBox5->setText("РМ МБК07");

		QVBoxLayout *vbox = new QVBoxLayout;
		vbox->addWidget(checkBox1);
		vbox->addWidget(checkBox2);
		vbox->addWidget(checkBox3);
		vbox->addWidget(checkBox4);
		vbox->addWidget(checkBox5);
		vbox->addStretch(1);
		srvCheckButtonsBox->setLayout(vbox);
		connect(checkBox1, SLOT(clicked(bool)), checkBox5, SLOT(setChecked(bool)));
		connect(checkBox1, SLOT(clicked(bool)), checkBox5, SLOT(setEnabled(bool)));
	}
public slots:
	void changeGroup()
	{
		if(radio1->isChecked())
		{
			checkBox1->setChecked(true);
			checkBox2->setChecked(true);
			checkBox3->setChecked(false);
			checkBox4->setChecked(true);
			checkBox5->setChecked(true);
			srvCheckButtonsBox->setEnabled(false);
		}
		if(radio2->isChecked())
		{
			checkBox1->setChecked(true);
			checkBox2->setChecked(true);
			checkBox3->setChecked(true);
			checkBox4->setChecked(true);
			checkBox5->setChecked(true);
			srvCheckButtonsBox->setEnabled(false);
		}
		if(radio3->isChecked())
			srvCheckButtonsBox->setEnabled(true);
	}
};

class slotObject;
class SrvData
{
public:
	SrvData(){}
	SrvData(QString _addr, QAxObject* _obj):
		addr(_addr), obj(_obj)
	{
}
	bool containsDirective(QString dir, bool is_property)
	{
		found = !obj->isNull() && doc.contains(is_property ? QString("object->property(\"%1\")").arg(dir) : dir);
		return found;
	}
	bool isFound()
	{
		return found;
	}
	QString generateDocs()
	{
		doc = obj ? obj->generateDocumentation() : "";
		return doc;
	}
	std::shared_ptr<QAxObject> getObj()
	{
		return obj;
	}
	QString getAddr()
	{
		return addr;
	}
	void setObj(std::shared_ptr<QAxObject> _obj)
	{
		obj.reset();
		obj = _obj;
	}
private:
	std::shared_ptr<QAxObject> obj;
	bool found;
	QString doc;
	QString addr;
};


class ServerController : public QObject
{
	Q_OBJECT
public:
	ServerController(const ClientOptions* options, QObject* parent = 0);
	~ServerController();
	/**
	 *	\brief Выдает указатель на север на котором присутствует функция(свойство)
	 *	Если найдена на двух северах(или не найдена вообще) то вернет NULL т.к. это запрещено.
	 *	\param header - заголовок функции/свойства
	 *	\param name - имя функции/свойства
	 *	\param is_property - флаг запроса свойства
	 *	\return Результат успешности нахождения функции/своства на серверах
	 */
	QAxObject* getServerContainsDirective(QString header, QString name, bool is_property = false);
	enum RET_CODE {CON_FAIL = 0,  CON_SUCCESS, CONTINUE = 2};
	///Список серверов : SRV1 - первый сервер; SRV2 - второй сервер
	enum Servers {SRV1 = 0, SRV2, SRV3};
	///Список дополнительных серверов : MON - монитор; MBK07 - РМ МБК07
	enum AdditionalServers {MON = 10, MBK07};
	/**
	 *	\brief Выдает метку времени сервера
	 *	\return Метку времени сервера
	 */
	QString getTimeMark(bool& continue_work);
	/**
	 *	\brief Подключение к серверу
	 *	\param srv_num - номер сервера
	 *	\param with_check - флаг необходимости проверки подключения
	 */
	bool connect_srv(Servers srv_num, bool with_check = true);
	/**
	 *	\brief Подключение к монитору
	 */
	int connect_mon();
	/**
	 *	\brief Присоединение обработчиков сигналов сервера
	 */
	void signals_srv(QAxObject* srvObj);
	/**
	 *	\brief Сброс объекта сервера(до момента подключения к нему)
	 *	\param srv_num - номер сервера
	 *	\return Указатель на новый объект сервера
	 */
	QAxObject* reset_srv(Servers srv_num);
	/**
	 *	\brief Подключение к северам
	 *	\return Успешность подключения
	 */
	bool connect_to_servers();
	/**
	 *	\brief Тестирование устройств
	 */
	void test_modules();
	/**
	 *	\brief Передача выбранных зависимостей устройств на сервер
	 */
	void set_dep_modules();
	void reconfig_modules();
	/**
	 *	\brief Запрос состояний устройств
	 */
	void query_modules_status();
	/**
	 *	\brief Обновление списка доступных устройств
	 */
	void update_modules_list();	
	/**
	 *	\brief Отключение от северов
	 */
	void disconnect_servers();
	void connectIbep();
private:
	void testSrvModules(Servers srv_num);
	QVariantList getSrvModules(Servers srv_num);
	void queryModulesStatusFromSrv(Servers srv_num);
	void reconfigModulesToSrv(Servers srv_num);
	void setDepModulesToSrv(Servers srv_num);
	void connectSrvToAnother(Servers srv_num, QAxObject* srv);
	void addMainServers();
	void addAdditionalServers();
	QMap<QString, int> add_srv_map;
	QList<int> add_srvs;
	QAxObject* getNewSrvObj(int srv_num);
	QMap<Servers, SrvData*> srv_data_map;
	bool monitor_connection_lost;
	void addSrv(int srv);
	bool IsSrvAlive(Servers srv_num, QAxObject* srv, QString con_str, bool& is_new);
	/**
	 *	\brief Создание общего списка устройств двух серверов
	 *	\param first_list - список устройств первого сервера
	 *	\param second_list - список устройств второго сервера
	 */
	void mergeModulesList(QVariantList& first_list, QVariantList second_list);
	///Флаг необходимости разблокирования графического потока
	bool unblock_gui;
	///Обработчик сигналов от сервера, требующих передачи данных по ссылке
	std::shared_ptr<slotObject> slot_obj;
	///Выборанное пользователем дальнейшее действие при отсутствии подключения к серверу
	int ask_code;
	///Настройки программы
	const ClientOptions* op;
	///Время на сервере
	QString srv_time;
	///Указатель на монитор
	std::shared_ptr<commonLib::MonAppl> mon;
	/**
	 *	\brief Вызов функции(оператора) сервера
	 *	\param name - имя функции(оператора)
	 *	\param args - список аргументов
	 *	\param res - результат выполнения
	 *	\param srv_num - номер сервера
	 */
	void RemoteCallsrv(QString name, QVariantList args, int& res, Servers srv_num);
signals:
	void NPKError(int code, QString msg);
public slots:
	void keepClientAlive(int& _code);
	/**
	 *	\brief Вызов функции(оператора) первого сервера
	 *	\param name - имя функции(оператора)
	 *	\param args - список аргументов
	 *	\param res - результат выполнения
	 */
	void RemoteCallsrv1(QString name, QVariantList args, int& res);
	/**
	 *	\brief Вызов функции(оператора) второго сервера
	 *	\param name - имя функции(оператора)
	 *	\param args - список аргументов
	 *	\param res - результат выполнения
	 */
	void RemoteCallsrv2(QString name, QVariantList args, int& res);
};

#endif