#include "instruments.h"
#include <QtCore>
#include <QtGui>
#include "../js_description/js_io.h"
#include "../logs/logs_model.h"
#include "../additional_thread/execThread.h"
#include "../xmlreader/myxmlreader.h"
#include <boost/asio.hpp>
#include <windows.h>
#include <QScriptEngineDebugger>


ClientOptions::ClientOptions(QSettings* _settings): settings(_settings)
{
	names_map.insert(DB_PORT, "database/db_port");
	names_map.insert(DB_COL_NAME, "database/col_name");
	names_map.insert(DB_APP_PATH, "database/mongo_path");
	names_map.insert(DB_PATH, "database/db_path");

	names_map.insert(PROTOCOL_PATH, "main/protocols_path");
	names_map.insert(LOG_PATH, "main/logs_path");
	names_map.insert(DV_STATUS_PATH, "main/device_status_path");
}

QVariant ClientOptions::get(int ind) const
{
	return settings->value(names_map[ind]);
}

void ClientOptions::set(int ind, QVariant val)
{
	settings->setValue(names_map[ind],val);
	settings->sync();
}

void ClientOptions::makeDefaultConfig()
{
	set(DB_PORT, 27018);
	set(DB_COL_NAME, "logs");
	set(DB_APP_PATH,"MongoDB");
	set(DB_PATH,"MongoDB/data/db");
	
	set(PROTOCOL_PATH, "Архив/Протоколы ИОК");
	set(LOG_PATH, "Архив/Журнал и Протокол");
	set(DV_STATUS_PATH, "Архив/Состояния устройств");
	//set(FIRST_SERVER, "172.16.0.130");
}


QString instruments::displayString(const QString& str)
{
    int base = QRegExp("^[0][x][0-9a-fA-F]+$").exactMatch(str) ? 16 : 10;
	bool isValid = false;
    str.toInt(&isValid,base);
    if(isValid||QRegExp("^\\d+\\.\\d+$").exactMatch(str))
       return str;
    else
       return QRegExp("^\\[.*\\]$").exactMatch(str) ? str : ("\""+str+"\"");
}

QString instruments::variantListToString(const QVariantList& list)
{
	QString ret_str;
	ret_str="[";
	for(int i=0;i<list.count();i++)
	{
		if(list.at(i).toList().count()>0)
			ret_str+=variantListToString(list.at(i).toList());
		else
			if(list.at(i).toMap().count()>0)
			{
				ret_str+="["+list.at(i).toMap().keys().at(0)+",";
				if(list.at(i).toList().count()>0)
					ret_str+=variantListToString(list.at(i).toList());
				else
					ret_str+=list.at(i).toMap().values().at(0).toString();
			}
			else
			{
				//QString tmp_str;
				ret_str += displayString(list[i].toString());
				/*QVariant tmp_val = list.at(i);
				if(tmp_val.type()==QVariant::Int)
					ret_str+="0x"+QString::number(tmp_val.toInt(),16);
				else
				{
					if((tmp_val.type()==QVariant::String)&&(tmp_val.toString().at(0)!='['))
						tmp_str = "\"";
					ret_str+=(tmp_str+tmp_val.toString()+tmp_str);
				}*/
			}
		ret_str+=",";
	}
	if(list.count()>0)
		ret_str.chop(1);
	ret_str+="]";
	return ret_str;
};

QVariantList instruments::MapToList(const QVariantMap& m_map)
{
	QVariantList v_list;
	v_list.clear();
	for(QVariantMap::const_iterator itr = m_map.begin(); itr != m_map.end(); itr++)
	{
		QVariantList m_list;
		m_list.append(itr.key());

		m_list.append(itr.value());

		v_list.push_back(m_list);
	}
	return v_list;
};

QStringList instruments::checkFile(const QString& fileName)
{
	QScriptEngine engine;
	/*QScriptEngineDebugger deb;
	deb.attachTo(&engine);
	deb.action(QScriptEngineDebugger::InterruptAction)->trigger();*/
	QFile file(fileName);
	if (!file.open(QIODevice::ReadOnly))
	{
		return (QStringList()<< "Ошибка: невозможно открыть файл.");
	}
	QTextStream in(&file);
	in.setCodec("utf-8");

	QFile v_file(QCoreApplication::applicationDirPath()+"/JSLint/jslint.js");
    if(!v_file.open(QIODevice::ReadOnly))
	{
		QMessageBox::critical(0,"Ошибка","Проверка синтаксиса невозможна. Отсутствует файл проверки");
		return (QStringList() << "Проверка синтаксиса невозможна. Отсутствует файл проверки");
	}
    QTextStream v_in(&v_file);

    v_in.setCodec("utf-8");
	engine.evaluate(v_in.readAll(), v_file.fileName());
	QString option = "{devel: false, \"continue\": true, bitwise: true, regexp: true, confusion: true, undef: true, node: false, unparam: true, debug: true, sloppy: true, eqeq: true, sub: true, vars: true, evil: true, white: true, passfail: true, newcap: true, nomen: true, on: true, plusplus: true}";
	engine.globalObject().setProperty("my_program",in.readAll());
	QString program ="JSLINT(my_program,"+option+");\n JSLINT.report(true).replace(/(<([^>]+)>)/ig,\"\");";
	QScriptValue val = engine.evaluate(program).toString();
	QStringList errors;
	errors = val.toString().split("Problem at line ");
	errors.removeFirst();
	v_file.close();
	file.close();

	return errors;
}

void instruments::make_JSDescription()
{
	QApplication::processEvents();

	QScriptEngine engine;
	QString path = QCoreApplication::applicationDirPath()+"/jsdoc/";
	QScriptValue arr = engine.newArray(4);
	arr.setProperty(0,"-a");
	arr.setProperty(1,"-t="+path+"templates/jsdoc");
	arr.setProperty(2,"-d="+QCoreApplication::applicationDirPath()+"/doc/out");
	arr.setProperty(3,QCoreApplication::applicationDirPath()+"/doc/Операторы");

	QObject* io = new IO();
	QScriptValue objectValue = engine.newQObject(io);
	objectValue.setProperty("encoding","UTF-8");

	engine.globalObject().setProperty("arguments", arr);
	engine.globalObject().setProperty("IO",objectValue);
	
	QDir frameDir(path+"app/frame");
	foreach(QString frameFile,frameDir.entryList(QDir::Files))
		engine.evaluate(instruments::readFile(frameDir.path()+"/"+frameFile));
	engine.evaluate(instruments::readFile(path+"app/frame.js"));

	engine.evaluate(instruments::readFile(path+"app/lib/JSDOC.js"));
	QDir jsdocDir(path+"app/lib/JSDOC");
	foreach(QString jsdocFile,jsdocDir.entryList(QDir::Files))
		engine.evaluate(instruments::readFile(jsdocDir.path()+"/"+jsdocFile));
	
	QDir pluginsDir(path+"app/plugins");
	foreach(QString pluginsFile,pluginsDir.entryList(QDir::Files))
		engine.evaluate(instruments::readFile(pluginsDir.path()+"/"+pluginsFile));
	engine.evaluate(instruments::readFile(path+"/templates/jsdoc/publish.js"));

	engine.evaluate(instruments::readFile(path+"app/main.js"));
	engine.evaluate(instruments::readFile(path+"app/run.js"));
}
QFont instruments::firstFont()
{
	QFont font;
    font.setPointSize(11);
    font.setBold(true);
    font.setFamily(QString::fromUtf8("Arial"));
	return font;
}
QStandardItem* instruments::findTreeItem(QStandardItem* item,const QString& processName)
{
	if(item->text()==processName)
		return item;
	for(int i=0;i<item->rowCount();i++)
	{
		QStandardItem* tmp_item = findTreeItem(item->child(i,0),processName);
		if(tmp_item!=NULL)
			return tmp_item;
	}
	return NULL;
}
void instruments::makeProtocolMessage(QString log_str,QVariant res)
{
	QString msg("%1 %2");
	LOGSMODEL::Instance().addProtocol(msg.arg(log_str).arg((res.isNull() ? "Нет доступа к серверу" : (res.toBool() ? "НЕ НОРМА" : "НОРМА"))));
	
}
QString instruments::autoPN()
{
	return "Автомат";
}
QString instruments::dialPN()
{
	return "Диалог";
}
QString instruments::editPN()
{
	return "Редактор";
}
QString instruments::archPN()
{
	return "Архив";
}
QString instruments::collectionName()
{
	return "logs";
}

QString instruments::getProcessDirPath()
{
	return QCoreApplication::applicationDirPath()+"/processes";
}
void instruments::makeConnectsToServer(QObject* signal_obj,QObject* slot_obj)
{
	QObject::connect(signal_obj, SIGNAL(changeStatus(QString,QString,QString)),		slot_obj, SLOT(changeDeviceStatus(QString,QString,QString)));
	QObject::connect(signal_obj, SIGNAL(SelfTestPassed(QString, QString, QString)), slot_obj, SIGNAL(testRes(QString, QString, QString)));
	QObject::connect(signal_obj, SIGNAL(SelfTestFailed(QString, QString, QString)), slot_obj, SIGNAL(testRes(QString, QString, QString)));
}

void instruments::changeModeMsg(const QString& text)
{
	MyMsg(text).exec();
}
QString instruments::readFile(const QString& fileName)
{
	QFile file(fileName);
	if (!file.open(QIODevice::ReadOnly))
		return "";
	QTextStream in(&file);
	in.setCodec("UTF-8");
	QString fileText = in.readAll();
	file.close();
	return fileText;
}
QVariant instruments::exe_com(const QString& name, const QString& head, const QVariantList& values, const QString& show_values, bool logging) 
{	
	ITCObject::Instance().writeStructure(name,head,values,show_values,logging);
	ITCObject::Instance().getMainExecThread()->exe();

	return ITCObject::Instance().readRes();
}

bool instruments::checkCommandParams(const QVariantList& params)
{
	bool checkResult = true;

	foreach(QVariant val,params)
	{
		if(!checkResult)
			break;
		if(val.canConvert<QVariantList>())
		{
			if(val.toList().count()>0)
				checkResult = checkCommandParams(val.toList());
			else
				return false;
		}
		else
			checkResult = (val.toString()!="");
	}		
	return checkResult;
}
bool instruments::makeParamInputCriticalMsg(const QVariantList& params)
{
	if(params.count()==0)
		return true;
	if(checkCommandParams(params))
		return true;
	QMessageBox msg(QMessageBox::Critical,"Ошибка ввода данных","Присутствуют пустые элементы");
	msg.setFont(instruments::firstFont());
	msg.addButton(new QPushButton("Разрешить"),QMessageBox::AcceptRole);
	msg.addButton(new QPushButton("Запретить"),QMessageBox::RejectRole);
	return !(msg.exec());
}

void instruments::setKeyBoardLanguage(QString lng)
{
	if(lng.toUpper()=="RUS")
		ActivateKeyboardLayout(LoadKeyboardLayoutA("00000419", KLF_ACTIVATE),0);
	else
		ActivateKeyboardLayout(LoadKeyboardLayoutA("00000409", KLF_ACTIVATE),0);
}

void instruments::setFilterItemIcon(QTreeWidgetItem* item, bool state)
{
	state ? item->setIcon(0,QIcon(":images/include.jpeg")) : item->setIcon(0,QIcon(":images/exclude.png"));	
	item->setData(0,Qt::UserRole,state);
}
bool instruments::showSimpleMsg(QString title,QString text)
{
	QMessageBox msg(QMessageBox::Information,title,text);
	msg.setFont(instruments::firstFont());
	msg.addButton(new QPushButton("Да"),QMessageBox::AcceptRole);
	msg.addButton(new QPushButton("Нет"),QMessageBox::RejectRole);
	return !msg.exec();
}
bool instruments::showAdvanceMsg(bool tested, bool& noNotification,QString text)
{
	if(noNotification)
		return true;
	QCheckBox* check = new QCheckBox("Отключить это уведомление");
	QPushButton* acceptButton = new QPushButton("Да");
	QPushButton* rejectButton = new QPushButton("Нет");
	QDialog* msgBox = new QDialog;
	QHBoxLayout* h_layout = new QHBoxLayout;
	h_layout->addWidget(acceptButton);
	h_layout->addWidget(rejectButton);
	QVBoxLayout* v_layout = new QVBoxLayout(msgBox);
	QLabel* label = new QLabel(text);
	label->setAlignment(Qt::AlignHCenter);
	v_layout->addWidget(label);
	v_layout->addLayout(h_layout);
	v_layout->addWidget(check);
	QObject::connect(acceptButton,SIGNAL(clicked()),msgBox,SLOT(accept()));
	QObject::connect(rejectButton,SIGNAL(clicked()),msgBox,SLOT(reject()));
	if(!tested)
	{
		QMessageBox::critical(0,"Ошибка","МКПА не протестировано. Выполнение директив запрещено. Протестируйте МКПА.",QMessageBox::Ok);
		return false;
	}
	msgBox->setFont(instruments::firstFont());
	int dialog_state = msgBox->exec();
	noNotification = (check->checkState() == Qt::Checked);
	return dialog_state==QDialog::Accepted;
}

QScriptValue instruments::QVariantToScriptValue(QVariant val,QScriptEngine* eng)
{
	QScriptValue result;
	QVariantList tmp_list = val.toList();
	if(tmp_list.count()>0)
	{
		result = eng->newArray(tmp_list.count());
		for(int i=0;i<tmp_list.count();i++)
			result.setProperty(i,QVariantToScriptValue(tmp_list[i],eng));
	}
	else
	{
		bool isValid = false;
		QString str_val = val.toString();
		result = str_val.toDouble(&isValid);
		if(!isValid)
		{
			QRegExp rx("^[0][x].*");
			int base; 
			rx.exactMatch(str_val) ? base =	16 : base = 10;
			result = str_val.toInt(&isValid, base);
			if(!isValid)
				result = eng->newVariant(val);
		}
	}
	return result;
}

QString instruments::getMyCurrentIP()
{	
	boost::system::error_code ec;
	std::string name = boost::asio::ip::host_name(ec);
	if(ec)
		throw std::exception("ip:host_name завершилось с ошибкой");
	boost::asio::io_service io;
	boost::asio::ip::tcp::resolver r(io);
	boost::asio::ip::tcp::endpoint ep=*r.resolve(boost::asio::ip::tcp::resolver::query(boost::asio::ip::tcp::v4(),name, "http"), ec);
	if(ec)
		throw std::exception("resolve завершилось с ошибкой");
	return QString(ep.address().to_string().c_str());
}
QGraphicsDropShadowEffect * instruments::getTextShadowEffect()
{
	QGraphicsDropShadowEffect *effect = new QGraphicsDropShadowEffect();
	effect->setBlurRadius(10);
	effect->setColor(Qt::white);
	effect->setOffset(0,0);
	return effect;
}

QString instruments::QScriptValueToString(QScriptValue val)
{
	if(val.isArray())
		return instruments::variantListToString(val.toVariant().toList());
	else
	{
		QString ret_val = val.toString();
		if(val.isNumber())
		{
			bool isValid;
			int int_val = ret_val.toInt(&isValid);
			if(isValid)
				return "0x"+QString::number(int_val,16).toUpper();
		}
		if(val.isString())
			return "\""+ret_val+"\"";
		return ret_val;
	}
}
QString instruments::getPath(const QString& key)
{
	QSettings path_settings(getPathSettingsFilePath(),QSettings::IniFormat);
	path_settings.setIniCodec("UTF-8");
	return path_settings.value(key).toString();
}
void instruments::setPath(const QString& key, const QString& path)
{
	QSettings path_settings(getPathSettingsFilePath(),QSettings::IniFormat);
	path_settings.setIniCodec("UTF-8");
	path_settings.setValue(key,path);
	path_settings.sync();
}
QString instruments::getPathSettingsFilePath()
{
	return QCoreApplication::applicationDirPath()+"/path_settings.ini";
}
/*QString instruments::getClientSettingsFilePath()
{
	return QCoreApplication::applicationDirPath()+"/client_settings.ini";
}
void instruments::makeDefaultClientSettings()
{
	QSettings client_settings(getClientSettingsFilePath(),QSettings::IniFormat);
	client_settings.setIniCodec("UTF-8");
	client_settings.setValue("database/db_port",27017);
	client_settings.setValue("database/mongo_path","БД/MongoDB");
	client_settings.setValue("database/db_path","БД/MongoDB/data/db");
	client_settings.sync();
}*/
QString instruments::getCurDT()
{
	return QDateTime::currentDateTime().toString("yyyy.MM.dd_HH.mm.ss");
}
QString instruments::fullPath(QString path)
{
	return path.contains(':') ? path : QString("%1/%2").arg(QCoreApplication::applicationDirPath()).arg(path);
}
/*QString instruments::unicodeStrFromConsole()
{
	std::string str;
	std::cin >> str;
	QTextCodec* codec = QTextCodec::codecForName("CP1251");
	return codec->toUnicode(str.c_str());
}*/
/*void instruments::strToConsole(QString str)
{
	QTextCodec* codec = QTextCodec::codecForName("CP1251");
	printf(codec->fromUnicode("\n"+str));
}*/