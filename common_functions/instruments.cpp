#include "instruments.h"
#include <QtCore>
#include <QtGui>
#include "../js_description/js_io.h"
#include "../logs/logs_model.h"
#include "../additional_thread/itc_object.h"
#include "../xmlreader/myxmlreader.h"
#include <boost/asio.hpp>
#include <windows.h>
#include <QScriptEngineDebugger>
#include "../common_widgets/status_group.h"

QString instruments::displayString(const QString& str, bool hexformat)
{	
	try
	{
		if(str.isEmpty())
			return str;

		if(QRegExp("^[0][x][0-9a-fA-F]+$").exactMatch(str) || QRegExp("^\\d+\\.\\d+$").exactMatch(str) 
		  || QRegExp("^\\d+\\.\\d+e-?\\d+$").exactMatch(str)  || QRegExp("^\\[.*\\]$").exactMatch(str) 
		  || QRegExp("^\".*\"$").exactMatch(str) || QRegExp("^\".*\"$").exactMatch(str))
			return str;
		bool isValid = false;
		long long int_val = str.toLongLong(&isValid);
		
		if(isValid)
		{
			unsigned short len = (int_val > 0xFFFF) ? 8 : ((int_val > 0xFF) ? 4 : 0);
			return (hexformat) ? "0x" + QString("%1").arg(int_val, len, 16, QLatin1Char(48)).toUpper() : str;
		}
		else
			return ("\""+str+"\"");
	}
	CATCH_EXCEPTION("instruments::displayString()");
	return "";
}

QString instruments::QVariantToString(const QVariant& val, bool hexformat)
{
	try
	{
		QVariantList list = val.toList();
		if(val.isNull())
			return "0";

		if(val.canConvert<QVariantList>())
			return instruments::variantListToString(list, hexformat);
		else
		{
			if(val.canConvert<QVariantMap>())
			{
				QVariantMap v_map = val.toMap();
			
				QString ret_str = "[";
				for(QVariantMap::iterator itr = v_map.begin(), end = v_map.end(); itr != end; ++itr)
					ret_str += QString("%1 : %2, ").arg(itr.key()).arg(instruments::QVariantToString(itr.value(), hexformat));
				ret_str.chop(2);
				ret_str += "]";

				return ret_str;
			}
			else
				return displayString(val.toString(), hexformat);
		}
	}
	CATCH_EXCEPTION("instruments::QVariantToString()");
	return "";
};

QString instruments::variantListToString(const QVariantList& list, bool hexformat)
{
	try
	{
		QString ret_str;
		ret_str = "[";
		for(QVariantList::const_iterator itr(list.begin()), end(list.end()); itr < end; ++itr)
			ret_str += QString("%1,").arg(QVariantToString(*itr, hexformat));

		if(list.count() > 0)
			ret_str.chop(1);

		return (ret_str + "]");
	}
	CATCH_EXCEPTION("instruments::variantListToString()");
	return "";
};

QVariantList instruments::MapToList(const QVariantMap& m_map)
{
	try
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
	}
	CATCH_EXCEPTION("instruments::MapToList()");
	return QVariantList();
};

QStringList instruments::checkFile(const QString& fileName, int flags)
{
	try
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

		QString extra_options = "";
		if(!(flags & UNDEF))
			extra_options += "undef: true, ";
		if(!(flags & UNUSED))
			extra_options += "unparam: true, ";

		QString option = QString("{%1devel: false, \"continue\": true, forin: true, bitwise: true, regexp: true, confusion: true, node: false,  debug: true, sloppy: true, eqeq: true, sub: true, vars: true, evil: true, white: true, passfail: true, newcap: true, nomen: true, on: true, plusplus: true}").arg(extra_options);
		engine.globalObject().setProperty("my_program",in.readAll());
		QString program = "JSLINT(my_program,"+option+");\n JSLINT.report(true).replace(/(<([^>]+)>)/ig,\"\");";
		QScriptValue val = engine.evaluate(program).toString();
		QStringList errors;
		errors = val.toString().split("Problem at line ");
		errors.removeFirst();
		v_file.close();
		file.close();
		return errors;
	}
	CATCH_EXCEPTION("instruments::checkFile()");
	return QStringList();
}

void instruments::make_JSDescription()
{
	try
	{
		QApplication::processEvents();

		QScriptEngine engine;
		QString app_path = QCoreApplication::applicationDirPath();
		QString path = app_path + "/jsdoc/";
		QScriptValue arr = engine.newArray(4);
		arr.setProperty(0, "-a");
		arr.setProperty(1, QString("-t=%1templates/jsdoc").arg(path));
		arr.setProperty(2, QString("-d=%1/doc/out)").arg(app_path));
		arr.setProperty(3, app_path + "/doc/Операторы");
		
		IO obj;
		QScriptValue objectValue = engine.newQObject(&obj);
		objectValue.setProperty("encoding","UTF-8");

		engine.globalObject().setProperty("arguments", arr);
		engine.globalObject().setProperty("IO",objectValue);
	
		QDir frameDir(path + "app/frame");
		foreach(QString frameFile, frameDir.entryList(QDir::Files))
			engine.evaluate(instruments::readFile(QString("%1/%2").arg(frameDir.path()).arg(frameFile)));
		engine.evaluate(instruments::readFile(path + "app/frame.js"));

		engine.evaluate(instruments::readFile(path + "app/lib/JSDOC.js"));
		QDir jsdocDir(path + "app/lib/JSDOC");
		foreach(QString jsdocFile,jsdocDir.entryList(QDir::Files))
			engine.evaluate(instruments::readFile(QString("%1/%2").arg(jsdocDir.path()).arg(jsdocFile)));
	
		QDir pluginsDir(path + "app/plugins");
		foreach(QString pluginsFile,pluginsDir.entryList(QDir::Files))
			engine.evaluate(instruments::readFile(QString("%1/%2").arg(pluginsDir.path()).arg(pluginsFile)));
		engine.evaluate(instruments::readFile(path + "/templates/jsdoc/publish.js"));

		engine.evaluate(instruments::readFile(path + "app/main.js"));
		engine.evaluate(instruments::readFile(path + "app/run.js"));
	}
	CATCH_EXCEPTION("instruments::make_JSDescription()");
}
QFont instruments::mainFont()
{
	QFont font;
    font.setPointSize(11);
    font.setBold(true);
    font.setFamily(QString::fromUtf8("Arial"));
	return font;
}
QFont instruments::journalFont()
{
	QFont font;
    font.setPointSize(13);
    font.setBold(true);
    font.setFamily(QString::fromUtf8("Consolas"));
	return font;
}
QStandardItem* instruments::findTreeItem(QStandardItem* item, const QString& text, int role)
{
	try
	{
		if(item->data(role).toString() == text)
			return item;

		for(int i = 0, end = item->rowCount(); i < end; ++i)
		{
			QStandardItem* tmp_item = findTreeItem(item->child(i,0), text, role);
			if(tmp_item != NULL)
				return tmp_item;
		}
	}
	CATCH_EXCEPTION("instruments::findTreeItem()");
	return NULL;
}
void instruments::makeProtocolMessage(QString log_str,QVariant res)
{
	QString msg("%1 %2");
	LOGSMODEL::Instance().addProtocol(msg.arg(log_str).arg((res.isNull() ? "Нет доступа к серверу" : (res.toBool() ? "НЕ НОРМА" : "НОРМА"))));
	
}

void instruments::makeConnectsToServer(QObject* signal_obj,QObject* slot_obj)
{
	QObject::connect(signal_obj, SIGNAL(changeStatus(QString, QString, QString)), slot_obj, SLOT(changeDeviceStatus(QString,QString,QString)));
	QObject::connect(signal_obj, SIGNAL(SelfTestComplete(QString)),				  slot_obj, SIGNAL(testRes(QString)), Qt::DirectConnection);
	QObject::connect(signal_obj, SIGNAL(SelfTestStart(QString)),				  slot_obj, SIGNAL(testStart(QString)), Qt::DirectConnection);

	QObject::connect(signal_obj, SIGNAL(toProtocols(QString)),		&LOGSMODEL::Instance(), SLOT(addProtocol(QString)), Qt::DirectConnection);
	QObject::connect(signal_obj, SIGNAL(toLogs(QString)),			&LOGSMODEL::Instance(), SLOT(addLog(QString)), Qt::DirectConnection);
}

void instruments::changeModeMsg(const QString& text)
{
	MyMsg(text).exec();
}
QString instruments::readFile(const QString& fileName)
{
	try
	{
		QFile file(fileName);
		if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
			return "";

		QTextStream in(&file);
		in.setCodec("UTF-8");
		QString fileText = in.readAll();
		file.close();
		return fileText;
	}
	CATCH_EXCEPTION("instruments::readFile()");
	return "";
}

bool instruments::checkCommandParams(const QVariantList& params)
{
	try
	{
		bool checkResult = true;

		foreach(QVariant val,params)
		{
			if(!checkResult)
				break;
			if(val.canConvert<QVariantList>())
			{
				if(val.toList().count() > 0)
					checkResult = checkCommandParams(val.toList());
				else
					return false;
			}
			else
				checkResult = (!val.toString().isEmpty());
		}		
		return checkResult;
	}
	CATCH_EXCEPTION("instruments::checkCommandParams()");
	return false;
}

bool instruments::makeParamInputCriticalMsg(const QVariantList& params)
{
	if(!params.count() || checkCommandParams(params))
		return true;

	QMessageBox msg(QMessageBox::Critical,"Ошибка ввода данных","Присутствуют пустые элементы");
	msg.setFont(instruments::mainFont());
	msg.addButton(new QPushButton("Разрешить"),QMessageBox::AcceptRole);
	msg.addButton(new QPushButton("Запретить"),QMessageBox::RejectRole);
	return !(msg.exec());
}

/*void instruments::setKeyBoardLanguage(QString lng)
{
	if(lng.toUpper()=="RUS")
		ActivateKeyboardLayout(LoadKeyboardLayoutA("00000419", KLF_ACTIVATE),0);
	else
		ActivateKeyboardLayout(LoadKeyboardLayoutA("00000409", KLF_ACTIVATE),0);
}*/

void instruments::setFilterItemIcon(QTreeWidgetItem* item, bool state)
{
	try
	{
		state ? item->setIcon(0, QIcon(":images/include.png")) : item->setIcon(0, QIcon(":images/exclude.png"));	
		item->setData(0, Qt::UserRole, state);
	}
	CATCH_EXCEPTION("instruments::setFilterItemIcon()");
}

bool instruments::showSimpleMsg(QString title,QString text)
{
	QMessageBox msg(QMessageBox::Information, title, text);
	msg.setFont(instruments::mainFont());
	msg.addButton(new QPushButton("Да"), QMessageBox::AcceptRole);
	msg.addButton(new QPushButton("Нет"), QMessageBox::RejectRole);
	return !msg.exec();
}

bool instruments::showAdvanceMsg(bool tested, bool& confirm_msg, QString text, bool checkBox)
{
	try
	{
		if(!confirm_msg)
			return true;

		QCheckBox* check = new QCheckBox("Отключить это уведомление");
		if(!checkBox)
			check->hide();

		QPushButton* acceptButton = new QPushButton("Да");
		QPushButton* rejectButton = new QPushButton("Нет");
		QDialog msgBox;
		QHBoxLayout* h_layout = new QHBoxLayout;
		h_layout->addWidget(acceptButton);
		h_layout->addWidget(rejectButton);
		QVBoxLayout* v_layout = new QVBoxLayout(&msgBox);
		QLabel* label = new QLabel(text);
		label->setAlignment(Qt::AlignHCenter);
		v_layout->addWidget(label);
		v_layout->addLayout(h_layout);
		v_layout->addWidget(check);
		QObject::connect(acceptButton, SIGNAL(clicked()), &msgBox, SLOT(accept()));
		QObject::connect(rejectButton, SIGNAL(clicked()), &msgBox, SLOT(reject()));
		if(!tested)
		{
			QMessageBox::critical(0,"Ошибка","МКПА не протестировано. Выполнение директив запрещено. Протестируйте МКПА.");
			return false;
		}
		msgBox.setFont(instruments::mainFont());
		int dialog_state = msgBox.exec();
		confirm_msg = (check->checkState() == Qt::Unchecked);
		return (dialog_state == QDialog::Accepted);
	}
	CATCH_EXCEPTION("instruments::showAdvanceMsg()");
	return false;
}

QScriptValue instruments::QVariantToScriptValue(QVariant val, QScriptEngine* eng)
{
	try
	{
		QScriptValue result;
		
		if(val.canConvert<QVariantList>())
		{
			QVariantList tmp_list = val.toList();
			result = eng->newArray(tmp_list.count());
			for(int i = 0, end = tmp_list.count(); i < end; ++i)
				result.setProperty(i, QVariantToScriptValue(tmp_list[i], eng));
		}
		else
		{
			if(val.canConvert<QVariantMap>())
			{
				QScriptValue obj = eng->newObject();
				QVariantMap v_map = val.toMap();
				for(QVariantMap::const_iterator itr = v_map.begin(), end = v_map.end(); itr != end; ++itr)
					obj.setProperty( itr.key(), instruments::QVariantToScriptValue(itr.value(), eng));

				result = obj;
			}
			else
			{
				bool isValid = false;
				QString str_val = val.toString();
				result = str_val.toDouble(&isValid);
				if(!isValid)
				{
					result = str_val.toInt();//(str_val.toLongLong(&isValid, 0) > 0) ? str_val.toUInt() : str_val.toInt(); хватит ли?
					if(!isValid)
						result = eng->newVariant(val);
				}
			}
		}
		return result;
	}
	CATCH_EXCEPTION("instruments::QVariantToScriptValue()");
	return QScriptValue();
}


QVariant instruments::QScriptValueToVariant(QScriptValue val, QScriptEngine* eng)
{
	if(val.isString())
		return val.toString();

	if(val.isNumber())
		return val.toNumber();

	if(val.isUndefined() || val.isNull() || !val.isValid())
		return "";

	return val.toVariant();
}

QString instruments::getMyCurrentIP()
{	
	try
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
	CATCH_EXCEPTION("instruments::getMyCurrentIP()");
	return "";
}

QGraphicsDropShadowEffect * instruments::getTextShadowEffect(const QColor& color)
{
	try
	{
		QGraphicsDropShadowEffect *effect = new QGraphicsDropShadowEffect();
		effect->setBlurRadius(20);
		effect->setColor(color);
		effect->setOffset(0, 0);
		return effect;
	}
	CATCH_EXCEPTION("instruments::getMyCurrentIP()");
	return 0;
}

QString instruments::getCurDT()
{
	return QDateTime::currentDateTime().toString("yyyy.MM.dd_HH.mm.ss");
}

QString instruments::fullPath(QString path)
{
	return path.contains(':') ? path : QString("%1/%2").arg(QCoreApplication::applicationDirPath()).arg(path);
}

void instruments::showWaitMsg(QWidget* widg, QString text)
{
	if(widg)
	{
		widg->setWindowFlags(Qt::FramelessWindowHint);
		widg->setAttribute(Qt::WA_TranslucentBackground);
		QLabel* label = new QLabel(widg);
		label->setText(text);
		widg->setFixedSize(300, 300);
		widg->setFont(instruments::mainFont());
		widg->show();
		QApplication::processEvents();
	}
}