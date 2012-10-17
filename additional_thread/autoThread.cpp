
#include "autoThread.h"
#include "execThread.h"
#include "../common_functions/instruments.h"
#include "../xmlreader/myxmlreader.h"
#include <QScriptContextInfo>
#include <QScriptEngineAgent>

void AutoExecThread::run()
{
	try
	{
		int_wait = false;
		need_restart = false;
		flag = true;
		debug = false;
		user_ready = false;
		returnFromDialog = false;
		exception_msg = true;
		server_error = false;
		user_wait_time = op->get(ClientOptions::SYS_WAIT_USER_DEL).toInt();
		QScriptEngine start_engine;
		engine = &start_engine;
		mode_before_dialog = ExecParams::AM;
		
		//Заполнение таблицы локальных операторов
		fs_map.insert("ДИАЛОГ",			AutoExecThread::toDialog);
		fs_map.insert("ВЫХОД",			AutoExecThread::exit);
		fs_map.insert("СТОП",			AutoExecThread::stop);
		fs_map.insert("ВЫПОЛНИТЬ",		AutoExecThread::execScript);
		fs_map.insert("ВВЕСТИ",			AutoExecThread::inInform);
		fs_map.insert("ВЫВЕСТИ",		AutoExecThread::printText);
		fs_map.insert("ALT",			AutoExecThread::alternative);
		fs_map.insert("ВЫВЕСТИ_В_ФАЙЛ",	AutoExecThread::textToFile);
		fs_map.insert("ОЖИДАНИЕ",		AutoExecThread::waitTime);
		fs_map.insert("ПРОПУСТИТЬ_НПК",	AutoExecThread::skipNPK);
		fs_map.insert("ПРЕОБРАЗОВАТЬ",	AutoExecThread::convertTime);
		fs_map.insert("ВОССТАНОВИТЬ",	AutoExecThread::restoreVars);
		fs_map.insert("ЗАПОМНИТЬ",		AutoExecThread::storeVars);
		fs_map.insert("ВЫБРАТЬ",		AutoExecThread::chooseVal);

		//Ждем окончания чтения XML с директивами и получаем список директив
		////////////////////////////////////////////////////////////////////////
		//WaitForSingleObject(ITCObject::Instance().autoThreadExec,INFINITE);
		com_map = XMLReader::Instance().getCommands();
		////////////////////////////////////////////////////////////////////////
		//Чтение списка счетчиков наработки
		////////////////////////////////////////////////////////////////////////
		QFile file(QCoreApplication::applicationDirPath() + "/indicators.txt");
		if(!file.open(QIODevice::ReadOnly | QIODevice::Text))
			LOGSMODEL::Instance().addProtocol("Ошибка открытия файла признаков!");
		else
		{
			QTextStream in(&file);
			in.setCodec("UTF-8");
			QString line;
			while(!in.atEnd())
			{
				QStringList line_el = in.readLine().split(QRegExp("(\\s+)"));
				if(line_el.count() >= 2)
					indicators.insert(line_el[0], line_el[1]);
			} 
			file.close();
		}
		////////////////////////////////////////////////////////////////////////
	
		//Чтение значений сохраненных переменных
		vars_settings = std::shared_ptr<QSettings>(new QSettings(QCoreApplication::applicationDirPath()+"/values.vars",QSettings::IniFormat));

		time_map.insert("мс",	1);
		time_map.insert("с",	1000);
		time_map.insert("мин",	60000);
		time_map.insert("час",	1440000);
	
		nesting_lvl = 0;

		while(flag)
		{
			//Ожидание запуска скрипта
			WaitForSingleObject(ITCObject::Instance().autoThreadExec,INFINITE);
			QScriptEngine local_engine;
			if(!flag) break;
			if(!debug) 
				setEngine(&local_engine);

			stopped = false;
			QString program = ITCObject::Instance().getFilePath();
			evaluateFile(program, engine, true);
			
			(ITCObject::Instance().getCurrentThreadMode() == ExecParams::AM) ? emit execFinishAM(stopped) : emit finishEditorExec();

			local_engine.abortEvaluation();
		}
	}
	CATCH_EXCEPTION("AutoExecThread::run()");
}

void AutoExecThread::toDM()
{
	mode_before_dialog = ITCObject::Instance().getCurrentThreadMode();
	last_at_com = last_com;
	SetEvent(ITCObject::Instance().backToAM);
	toDialog(NULL, 0);
}

void AutoExecThread::resume()
{
	debug ? userDialogClosed() : SetEvent(ITCObject::Instance().serverErrorEvent);
}
void AutoExecThread::restartLC()
{
	if(instruments::exe_com(ExecParams(last_com.value("name").toString(), last_com.value("head").toString(), ITCObject::Instance().getCurrentThreadMode(), last_com.value("values").toList(), last_com.value("show_values").toStringList(), true)).toBool())
		need_restart = true;
	resume();
}

void AutoExecThread::stopThread()
{
	flag = false;
	SetEvent(ITCObject::Instance().autoThreadExec);
}

void AutoExecThread::setAutoModeLC(QString name,QString head,QVariantList values,QStringList show_values)
{
	last_com.insert("name",			name);
	last_com.insert("head",			head);
	last_com.insert("values",		values);
	last_com.insert("show_values",	show_values);
}

void AutoExecThread::stopEvaluate()
{
	try
	{
		stopped = true;
		engine->clearExceptions();
		engine->abortEvaluation();
		LOGSMODEL::Instance().addProtocol("Прекращение выполнения текущего процесса и всех вызвавших его процессов");
		resume();
	}
	CATCH_EXCEPTION("AutoExecThread::stopEvaluate()");
}

QScriptValue AutoExecThread::execFunction(QScriptContext* ctx, QScriptEngine*eng)
{
	try
	{
		QScriptValue params = ctx->callee().property("prototype");
		QString name = params.property("name").toString();
		QString head = params.property("head").toString();

		QStringList tmp_list = head.split(",");
		QList<int> ret_par_indexes;
		for(int i = 0, end = tmp_list.count(); i < end; ++i)
			if(tmp_list[i].contains("&"))
				ret_par_indexes.push_back(i);

		
		int params_count = ctx->argumentCount();
		int need_params = (head.contains("()")) ? 0 : tmp_list.count();
		QVariantList values;
		QStringList show_values;

		//Чтение аргументов функции
		////////////////////////////////////////////////////////////////////////
		for(int i = 0, end = params_count; i < end; ++i)
		{
			QVariant val = ctx->argument(i).toVariant();
			if(ret_par_indexes.contains(i))
				values << QVariant();
			else
				values << val;
			show_values << instruments::QVariantToString(val, true);
		}
		////////////////////////////////////////////////////////////////////////
		//Сохранение имени команды и её параметров(как последней ушедшей на исполнение)
		ITCObject::Instance().getAutoExecThread().setAutoModeLC(name, head, values, show_values);
		if(params_count != need_params)
		{
			errorToProtocol(params_count, need_params, name);
			return 1;
		}
		ExecParams e_params(name, head, ITCObject::Instance().getCurrentThreadMode(), values, show_values, true, true);
		QVariant res = instruments::exe_com(e_params);
		foreach(int ind, ret_par_indexes)
			ctx->thisObject().setProperty(ctx->argument(ind).toString(), instruments::QVariantToScriptValue(e_params.values[ind], eng));

		return res.toInt();
	}
	CATCH_EXCEPTION("AutoExecThread::execFunction()");
	return 1;
}

void AutoExecThread::connectFunctionToEngine(QScriptEngine* eng, QString name, QString header, QScriptEngine::FunctionSignature fs, const QScriptValue::PropertyFlags &flags)
{
	try
	{
		QScriptValue paramProto = eng->newObject();
	
		paramProto.setProperty("name", name);
		paramProto.setProperty("head", header);
	
		eng->globalObject().setProperty(name,eng->newFunction(fs, paramProto),flags);
	}
	CATCH_EXCEPTION("AutoExecThread::connectFunctionToEngine()");
}

void AutoExecThread::setVarValue(const QString& name,QVariant value)
{
	try
	{
		vars_settings->setValue(name, value);
		vars_settings->sync();
	}
	CATCH_EXCEPTION("AutoExecThread::setVarValue()");
}

QVariant AutoExecThread::getVarValue(const QString& name)
{
	try
	{
		return vars_settings->value(name, 0);
	}
	CATCH_EXCEPTION("AutoExecThread::getVarValue()");
	return 1;
}

QScriptValue AutoExecThread::execScript(QScriptContext* ctx, QScriptEngine*eng)
{
	if(ctx->argumentCount() == 0)
	{
		LOGSMODEL::Instance().addProtocol("Ошибка выполнения директивы ВЫПОЛНИТЬ: незадано имя файла.");
		return 1;
	}
	
	bool isDebug = ITCObject::Instance().getAutoExecThread().isDebug(); 
	bool isEditorExec = (ITCObject::Instance().getCurrentThreadMode() == ExecParams::ED);
	QFileInfo f_info(QString("%1/%2.js").arg(ITCObject::Instance().getAutoExecThread().getCurPath()).arg(ctx->argument(0).toString()));
	QString fileName = f_info.canonicalFilePath();
	
	if(!isDebug && !isEditorExec)
		QMetaObject::invokeMethod(&ITCObject::Instance().getAutoExecThread(), "processExecuting", Qt::DirectConnection, Q_ARG(QString, f_info.fileName()));

	ITCObject::Instance().getAutoExecThread().evaluateFile(fileName, eng);
	
	if(!isDebug && !isEditorExec)
		QMetaObject::invokeMethod(&ITCObject::Instance().getAutoExecThread(), "returnToPrevious", Qt::DirectConnection);

	return 0;
}

QScriptValue AutoExecThread::inInform(QScriptContext* ctx, QScriptEngine*eng)
{
	try
	{
		short n = ctx->argumentCount();
		/* Ожидается что будет введено:
		 * 1)имя переменной(которой будет присвоено значение)
		 * 2)введенное значение переменной
		 * 3)алгоритм проверки правильности введенного значения (может отсутствовать, при отсутствии все введенные значения считаются допустимыми)
		 */
		if((n < 2) || (n > 3))
		{
			LOGSMODEL::Instance().addProtocol(QString("Ошибка выполнения директивы ВВЕСТИ: неверное количество входных параметров(введено - %1, минимальное количество - 2 без условия и 3 с условием)").arg(n));
			return 1;  
		}        
		QString text = ctx->argument(0).toString();
		QString name = ctx->argument(1).toString();

		QString reg_limit =	(n != 3) ? "true" : ctx->argument(2).toString();

		LOGSMODEL::Instance().addProtocol(QString("Выполняется оператор ВВЕСТИ(\"%1\",\"%2\"%3)").arg(text).arg(name).arg((n != 3) ? "" : QString(",\"%1\"").arg(reg_limit)));
		if(LOGSMODEL::Instance().isConsoleMode())
		{
			LOGSMODEL::Instance().strToTestFile("Невозможно выполенение оператора выбора в консольном режиме");
			return 1;
		}
		/* Вызов окна ввода данных и ожидание ввода данных пользователем.
		 * Это необходимо из-за невозможности вызова графических элементов вне основного потока приложения
		 */
		////////////////////////////////////////////////////////////////////////////////////////////////////
		QMetaObject::invokeMethod(&ITCObject::Instance(), "inputValue", Qt::QueuedConnection, Q_ARG(QString, text), Q_ARG(QString, name), Q_ARG(QString, reg_limit));
		ITCObject::Instance().getAutoExecThread().waitUser(ITCObject::Instance().inputDataEvent);
		////////////////////////////////////////////////////////////////////////////////////////////////////

		QVariant res = ITCObject::Instance().readRes();

		LOGSMODEL::Instance().addProtocol("Было введено " + res.toString());
	
		return instruments::QVariantToScriptValue(res, eng);
	}
	CATCH_EXCEPTION("AutoExecThread::inInform()");
	return 0;
}


void AutoExecThread::waitUser(HANDLE hHandle, bool to_dialog_mode)
{
	try
	{
		if(!debug)
			WaitForSingleObject(hHandle, INFINITE);
		else
		{
			bool& flag = to_dialog_mode ? returnFromDialog : user_ready;
			while(!user_ready)
			{
				QCoreApplication::processEvents();
				Sleep(user_wait_time);
			}
			flag = false;
		}
	}
	CATCH_EXCEPTION("AutoExecThread::waitUser()");
}

QScriptValue AutoExecThread::printText(QScriptContext *ctx, QScriptEngine *eng)
{
	QString msg = ctx->argument(0).isDate() ? ctx->argument(0).toString().remove(QRegExp("\\s[(].*[)]")) : ctx->argument(0).toString();

	LOGSMODEL::Instance().addProtocol(msg);
	return 0;
}

QScriptValue AutoExecThread::alternative(QScriptContext *ctx, QScriptEngine *eng)
{
	try
	{
		ITCObject::Instance().getAutoExecThread().setServerError(true);
		ITCObject::Instance().getAutoExecThread().setRestartFlag(false);

		if(LOGSMODEL::Instance().isConsoleMode())
		{
			LOGSMODEL::Instance().strToTestFile("Невозможно выполенение оператора выбора в консольном режиме");
			return 1;
		}
		QVariantMap lc_map	= ITCObject::Instance().getAutoExecThread().getAutoModeLC();
		QString tmp_lc		= lc_map.value("name").toString()+"("+lc_map.value("show_values").toString()+")";
		LOGSMODEL::Instance().addProtocol("Вызов автоматического обработчика ошибок.");
		//Вызов окна выбора альтернативы продолжения выполнения директивы
		QMetaObject::invokeMethod(&ITCObject::Instance(), "serverError", Qt::QueuedConnection, Q_ARG(QString, "Ошибка оператора: " + tmp_lc));
	
		ITCObject::Instance().getAutoExecThread().waitUser(ITCObject::Instance().serverErrorEvent);

		if(ITCObject::Instance().getAutoExecThread().getRestartFlag())
			AutoExecThread::alternative(ctx, eng);

		ITCObject::Instance().getAutoExecThread().setServerError(false);
		return ITCObject::Instance().readRes().toInt();
	}
	CATCH_EXCEPTION("AutoExecThread::alternative()");
	return 0;
}

void AutoExecThread::findIncludes(QString program, QString cur_dir)
{
	QRegExp rx("\\W*@include[\\t\\s]*\"([а-яА-ЯЁёa-zA-Z0-9_/\\(\\.\\.)]+\\.js)\"\\W");
	int pos = 0;
	while ((pos = rx.indexIn(program, pos)) != -1)
	{
		QString fileName = QFileInfo(QString("%1/%2").arg(cur_dir).arg(rx.cap(1))).canonicalFilePath();

		if(!QFile::exists(fileName))
			return LOGSMODEL::Instance().addProtocol(QString("Ошибка добавления описаний из файла %1. Файл не найден").arg(fileName));

		if(!include_files.contains(fileName))
		{
			include_files << fileName;
			QString inc_program = instruments::readFile(fileName);
			findIncludes(inc_program, fileName.left(fileName.lastIndexOf('/')));
			engine->evaluate(inc_program, fileName);
		}
		pos += rx.matchedLength();
	}
}

void AutoExecThread::evaluateFile(QString fileName, QScriptEngine* _engine, bool reset_nesting_level)
{
	try
	{
		(reset_nesting_level) ? nesting_lvl = 0 : ++nesting_lvl;
		
		QString previousPath = getCurPath();
		setCurPath(fileName.left(fileName.lastIndexOf('/')));
		if(!QFile::exists(fileName))
			return LOGSMODEL::Instance().addProtocol(QString("Ошибка: не найден файл %1").arg(fileName));

		QString tmp_str = debug ? "отлаживание" : "выполнение";
		LOGSMODEL::Instance().addProtocol(QString("%1 Начато %2 файла %3").arg(ITCObject::Instance().getServerTime()).arg(tmp_str).arg(fileName));
		QString program = instruments::readFile(fileName);
		findIncludes(program, getCurPath());
		_engine->evaluate(program,fileName);
		if(exception_msg)
			protocolEngineErrors(_engine);
		exception_msg = true;

		if(!reset_nesting_level)
			--nesting_lvl;

		LOGSMODEL::Instance().addProtocol(QString("%1 Завершено %2 файла %3").arg(ITCObject::Instance().getServerTime()).arg(tmp_str).arg(fileName));

		setCurPath(previousPath);
		include_files.clear();
	}
	CATCH_EXCEPTION("AutoExecThread::evaluateFile()");
}

QScriptValue AutoExecThread::toDialog(QScriptContext* ctx, QScriptEngine*eng)
{
	try
	{
		if(LOGSMODEL::Instance().isConsoleMode())
		{
			LOGSMODEL::Instance().strToTestFile("Невозможно выполенение оператора перехода в диалоговый режим в консольном режиме.");
			return 1;
		}
		if(ITCObject::Instance().getAutoExecThread().isDebug())
			QMetaObject::invokeMethod(&ITCObject::Instance(),"setDebuggerBlock",Qt::QueuedConnection,Q_ARG(bool,true));

		QMetaObject::invokeMethod(&ITCObject::Instance(),"changemode", Qt::DirectConnection, Q_ARG(int, ExecParams::DM));
		ITCObject::Instance().getAutoExecThread().waitUser(ITCObject::Instance().backToAM/* true*/);
		
		return 0;
	}
	CATCH_EXCEPTION("AutoExecThread::toDialog()");
	return 1;
}

QScriptValue AutoExecThread::exit(QScriptContext* ctx, QScriptEngine*eng)
{
	try
	{
		if(LOGSMODEL::Instance().isConsoleMode())
			LOGSMODEL::Instance().strToTestFile("Оператор окончания процесса (остановки исполнения очереди) в консольном режиме игнорируется.");
		else
		{
			eng->clearExceptions();
			eng->abortEvaluation();
		}
		return 0;
	}
	CATCH_EXCEPTION("AutoExecThread::exit()");
	return 1;
}

QScriptValue AutoExecThread::stop(QScriptContext* ctx, QScriptEngine*eng)
{
	ITCObject::Instance().getAutoExecThread().stopEvaluate();
	return 0;
}

void AutoExecThread::connectVarsToEngine(QScriptEngine* _engine)
{
	try
	{
		_engine->globalObject().setProperty("НОРМА", 0, QScriptValue::ReadOnly);

		_engine->globalObject().setProperty("УРОВЕНЬ_ПУ",_engine->newFunction(AutoExecThread::readNestingLvl), QScriptValue::PropertyGetter);

		//Подключение всех счетчиков наработки к МИИП для отображения и использования их в скриптах
		for(QMap<QString, QString>::iterator i = indicators.begin(); i != indicators.end(); ++i)
		{
			QScriptValue proto = _engine->newObject();
			proto.setProperty("head", i.value());
			proto.setProperty("name", i.key());
			_engine->globalObject().setProperty(i.key(), _engine->newFunction(AutoExecThread::readProperty, proto), QScriptValue::PropertyGetter);
			_engine->globalObject().setProperty(i.key(), _engine->newFunction(AutoExecThread::writePropertyErrorCatch, proto), QScriptValue::PropertySetter);
		}
	
		//Подключение всех локальных директив к МИИП для использования их в скриптах
		for(str_fs_map::iterator i = fs_map.begin(); i != fs_map.end(); ++i)
			_engine->globalObject().setProperty(i.key(), _engine->newFunction(fs_map.value(i.key())), QScriptValue::ReadOnly);

		//Подключение всех не локальных директив к МИИП для использования их в скриптах
		for(str_map::iterator i = com_map.begin(); i != com_map.end(); ++i)
		{
			if(!fs_map.contains(i.key()))
				connectFunctionToEngine(_engine, i.key(), i.value(), AutoExecThread::execFunction, QScriptValue::ReadOnly);
		}
	}
	CATCH_EXCEPTION("AutoExecThread::connectVarsToEngine()");
}

QScriptEngine* AutoExecThread::getEngine()
{
	return engine;
}

void AutoExecThread::setEngine(QScriptEngine* _engine)
{
	connectVarsToEngine(_engine);

	engine = _engine;
}

QScriptValue AutoExecThread::readNestingLvl(QScriptContext* ctx, QScriptEngine*eng)
{
	return ITCObject::Instance().getAutoExecThread().getNestingLvl();
}

QScriptValue AutoExecThread::readProperty(QScriptContext* ctx, QScriptEngine*eng)
{
	try
	{
		QScriptValue prot = ctx->callee().property("prototype");
		QString head = prot.property("head").toString();

		ExecParams e_params = ExecParams("", head, ITCObject::Instance().getCurrentThreadMode());
		ITCObject::Instance().writeStructure(e_params);
		ITCObject::Instance().getMainExecThread()->exe(e_params.unblockGui, mth_exe_mode::PROPERTY);
		return instruments::QVariantToScriptValue(ITCObject::Instance().readRes(), eng);
	}
	CATCH_EXCEPTION("AutoExecThread::readProperty()");
	return false;
}

QScriptValue AutoExecThread::writePropertyErrorCatch(QScriptContext* ctx, QScriptEngine*eng)
{
	QScriptContextInfo sci(ctx->parentContext());
	QString msg = QString("Ошибка присвоения значения переменной %1 - только для чтения(строка: %2 символ: %3)")
					.arg(ctx->callee().property("prototype").property("name").toString())
					.arg(sci.lineNumber())
					.arg(sci.columnNumber());
	LOGSMODEL::Instance().addProtocol(msg);
	return false;
}


QScriptValue AutoExecThread::textToFile(QScriptContext* ctx, QScriptEngine*eng)
{
	try
	{
		short n = ctx->argumentCount();
		/* Ожидается что будет введено:
		 * 1)имя файла протокола
		 * 2)текст протокола
		 */
		if(n != 2)
		{
			errorToProtocol(n, 2, "ВЫВЕСТИ_В_ФАЙЛ");
			return 1;
		}

		QString fname = ctx->argument(0).toString();
		if(!fname.contains(":"))
			fname = QString("%1/%2").arg(ITCObject::Instance().getAutoExecThread().getCurPath()).arg(fname);

		QFile file(fname);
		QDir file_dir = QFileInfo(file).absoluteDir();
		QString str = file.exists() ? "\r\n" : "";
		if(!file_dir.exists())
			file_dir.mkpath(file_dir.path());

		if(!file.open(QIODevice::Append | QIODevice::Text))
		{
			LOGSMODEL::Instance().addProtocol("Невозможно записать данные в файл.");
			return 1;
		}
		str += ctx->argument(1).toString();
		file.write(str.toLocal8Bit());
		file.close();
		return 0;
	}
	CATCH_EXCEPTION("AutoExecThread::textToFile()");
	return 1;
}

QScriptValue AutoExecThread::waitTime(QScriptContext* ctx, QScriptEngine*eng)
{
	try
	{
		short n = ctx->argumentCount();
		 /* Ожидается что будет введено:
		 * 1)время ожидания
		 * 2)размерность
		 */
		if(n != 2)
		{
			errorToProtocol(n, 2, "ОЖИДАНИЕ");
			return 1;
		}

		QMap<QString,int> map = ITCObject::Instance().getAutoExecThread().getTimeMap();
		QString k_str = ctx->argument(1).toString();
		if(!map.contains(k_str))
		{
			LOGSMODEL::Instance().addProtocol("Ошибка выполнения директивы ОЖИДАНИЕ: неправильно задан тип времени");
			return 1;
		}
		int t = ctx->argument(0).toInt32();
		if(t <= 0)
		{
			LOGSMODEL::Instance().addProtocol("Ошибка выполнения директивы ОЖИДАНИЕ: время не может быть отрицательным");
			return 1;
		}
		DWORD wait_time = map.value(k_str) * t + GetTickCount();
		while((GetTickCount() < wait_time) && !ITCObject::Instance().getAutoExecThread().getInterruptWaitTime())
		{
			QCoreApplication::processEvents();
			Sleep(10);
		}
		ITCObject::Instance().getAutoExecThread().setInterruptWaitTime(false);
		return 0;
	}
	CATCH_EXCEPTION("AutoExecThread::waitTime()");
	return 1;
}

QScriptValue AutoExecThread::convertTime(QScriptContext* ctx, QScriptEngine*eng)
{
	try
	{
		short n = ctx->argumentCount();
		/* Ожидается что будет введено:
		 * 1)имя входной переменной или минутного счетчика
		 * 2)имя выходной переменной 
		 */
		if(n != 2)
			errorToProtocol(n, 2, "ПРЕОБРАЗОВАТЬ");
		else
		{
			QScriptValue sv_time = ctx->thisObject().property(ctx->argument(0).toString());
			if(sv_time.isNumber())
			{
				int time = sv_time.toUInt32();
				return QTime(time/60,time%60).toString("hh час mm мин");
			}
			else
				LOGSMODEL::Instance().addProtocol("Ошибка выполнения директивы ПРЕОБРАЗОВАТЬ: несоответствии типа входной переменной.");
		}
		return "";
	}
	CATCH_EXCEPTION("AutoExecThread::convertTime()");
	return 1;
}

QScriptValue AutoExecThread::restoreVars(QScriptContext* ctx, QScriptEngine*eng)
{	
	try
	{
		QString param_values = "";

		short n = ctx->argumentCount();
	
		/* Ожидается что будет введено:
		 * 1)массив имен перевенных, значения которых подлежат загрузки из файла
		 */
		if(n != 1)
		{
			errorToProtocol(n, 1, "ВОССТАНОВИТЬ");
			return 1;
		}

		//Перевод данных файла с сохраненными значениями переменных в данные скрипта и запись их в именнованные переменные
		///////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		bool res_val = true;
		foreach(QString name,ctx->argument(0).toVariant().toStringList())
		{
			QScriptValue sc_val = instruments::QVariantToScriptValue(ITCObject::Instance().getAutoExecThread().getVarValue(name), eng);
			findAndSetVar(ctx, name, sc_val);
			//ctx->parentContext()->activationObject().setProperty(name, sc_val);
			param_values += QString("%1 = %2, ").arg(name).arg(instruments::QVariantToString(sc_val.toVariant(), true));
		}
		///////////////////////////////////////////////////////////////////////////////////////////////////////////////////

		param_values.chop(1);

		LOGSMODEL::Instance().addProtocol("Операция восстановления значений: " + param_values);
		return res_val;
	}
	CATCH_EXCEPTION("AutoExecThread::restoreVars()");
	return 1;
}

QScriptValue AutoExecThread::storeVars(QScriptContext* ctx, QScriptEngine*eng)
{
	try
	{
		short n = ctx->argumentCount();
	
	   /* Ожидается что будет введено:
		* 1)массив имен перевенных, значения которых подлежат сохранению в файл
		*/
		if(n!=1)
		{
			errorToProtocol(n, 1, "ЗАПОМНИТЬ");
			return 1;
		}

		QString param_values = "";
		//Перевод данных скрипта с значениями переменных в данные файла
		///////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		QVariant val = ctx->argument(0).toVariant();
		if(!val.canConvert<QStringList>())
		{
			LOGSMODEL::Instance().addProtocol(QString("Ошибка выполнения директивы ЗАПОМНИТЬ: неправильно задан входной параметр."));
			return 1;
		}
		foreach(QString name, ctx->argument(0).toVariant().toStringList())
		{
			QScriptValue sc_val = findVar(ctx, name);
			if(!sc_val.isValid())        
				LOGSMODEL::Instance().addProtocol(QString("Ошибка выполнения директивы ЗАПОМНИТЬ: Отсутствует переменная с именем: %1. Операция сохранения значения переменной невозможна.").arg(name));
			else
			{
				ITCObject::Instance().getAutoExecThread().setVarValue(name,sc_val.toVariant());
				param_values+=QString("%1 = %2,").arg(name).arg(instruments::QVariantToString(sc_val.toVariant(), true));
			}
		}
		///////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		if(!param_values.isEmpty())
		{
			param_values.chop(1);
			LOGSMODEL::Instance().addProtocol("Операция сохранения значений: "+param_values);
		}
		return 0;
	}
	CATCH_EXCEPTION("AutoExecThread::storeVars()");
	return 1;
}

void AutoExecThread::findAndSetVar(QScriptContext* ctx, const QString& name, QScriptValue val)
{
	if(!ctx->activationObject().property(name).isValid())
	{
		QScriptContext* parent_ctx = ctx->parentContext();
		(parent_ctx) ? findAndSetVar(parent_ctx, name, val) : ctx->thisObject().setProperty(name, val);
	}
	else
		ctx->activationObject().setProperty(name, val);
}

QScriptValue AutoExecThread::findVar(QScriptContext* ctx, const QString& name)
{
	QScriptValue tmp_val = ctx->activationObject().property(name);
	
	if(!tmp_val.isValid())
	{
		QScriptContext* parent_ctx = ctx->parentContext();
		return (parent_ctx) ? findVar(parent_ctx, name) : ctx->thisObject();
	}
	else
		return  tmp_val;
}

QScriptValue AutoExecThread::chooseVal(QScriptContext* ctx, QScriptEngine*eng)
{
	try
	{
		short n = ctx->argumentCount();

		if(n != 2)
		{
			errorToProtocol(n, 2, "ВЫБРАТЬ");
			return 1;  
		}        
		QString text = ctx->argument(0).toString();
		QVariantList vals = ctx->argument(1).toVariant().toList();
		QStringList str_vals;

		for(QVariantList::const_iterator begin(vals.begin()), itr(begin), end(vals.end()); itr != end; ++itr)
			str_vals.push_back(instruments::QVariantToString(*itr,true));


		LOGSMODEL::Instance().addProtocol(QString("Выполняется оператор ВЫБРАТЬ(\"%1\",%2)").arg(text).arg(instruments::variantListToString(vals,true)));
		if(LOGSMODEL::Instance().isConsoleMode())
		{
			LOGSMODEL::Instance().strToTestFile("Невозможно выполенение оператора множественного выбора в консольном режиме");
			return 1;
		}
		/* Вызов окна ввода данных и ожидание ввода данных пользователем.
		 * Это необходимо из-за невозможности вызова графических элементов вне основного потока приложения
		 */
		////////////////////////////////////////////////////////////////////////////////////////////////////
		QMetaObject::invokeMethod(&ITCObject::Instance(), "chooseValue", Qt::QueuedConnection, Q_ARG(QString, text), Q_ARG(QStringList, str_vals));
		ITCObject::Instance().getAutoExecThread().waitUser(ITCObject::Instance().inputDataEvent);
		////////////////////////////////////////////////////////////////////////////////////////////////////
		int ind = ITCObject::Instance().readRes().toInt();

		LOGSMODEL::Instance().addProtocol("Выбрано " + str_vals[ind]);
	
		return instruments::QVariantToScriptValue(vals[ind], eng);
	}
	CATCH_EXCEPTION("AutoExecThread::chooseVal()");
	return 1;
}

QScriptValue AutoExecThread::skipNPK(QScriptContext* ctx, QScriptEngine*eng)
{
	return true;
}

void AutoExecThread::protocolEngineErrors(QScriptEngine* eng)
{
	try
	{
		if(eng->hasUncaughtException())
		{
			QScriptValue exp = eng->uncaughtException();
			LOGSMODEL::Instance().addProtocol(QString("Ошибка в файле %1 в строке %2;%3").arg(exp.property(QLatin1String("fileName")).toString())
																						 .arg(exp.property(QLatin1String("lineNumber")).toInt32())
																						 .arg(exp.property(QLatin1String("message")).toString()));
		}
	}
	CATCH_EXCEPTION("AutoExecThread::protocolEngineErrors()");
}

void AutoExecThread::setBreakPoint(QString fileName, int lineNumber, int ignoreCount, QString condition, bool single_shot, bool enabled)
{
	BPInfo bpi = BPInfo(fileName, lineNumber, ignoreCount, condition, single_shot, enabled);
	auto list_itr = std::find_if(bp_list.begin(), bp_list.end(), 
		[fileName, lineNumber](BPInfo bp)
		{
			return ((bp.file_name == fileName) && (bp.line_num == lineNumber));
		});
	if(list_itr != bp_list.end())
		bp_list.replace(list_itr - bp_list.begin(), bpi);
	else
		bp_list.push_back(bpi);
}

void AutoExecThread::removeBreakPoint(QString fileName, int lineNumber)
{
	auto list_itr = std::find_if(bp_list.begin(), bp_list.end(), 
		[fileName, lineNumber](BPInfo bp)
		{
			return ((bp.file_name == fileName) && (bp.line_num == lineNumber));
		});
	bp_list.removeAt(list_itr - bp_list.begin());
}

void AutoExecThread::toAM()
{
	last_com = last_at_com;

	instruments::changeModeMsg((mode_before_dialog == ExecParams::ED) ? "Переход в редактор" : "Переход в автоматический режим");
	QMetaObject::invokeMethod(&ITCObject::Instance(),"changemode", Qt::DirectConnection, Q_ARG(int, mode_before_dialog));

	if(debug)
	{
		QMetaObject::invokeMethod(&ITCObject::Instance(),"setDebuggerBlock", Qt::QueuedConnection, Q_ARG(bool, false));
		ITCObject::Instance().getAutoExecThread().userDialogClosed();
		//returnFromDialog = true;
	}
	else
		SetEvent(ITCObject::Instance().backToAM);

	
	
	if(server_error)
	{
		QString tmp_lc = QString("%1(%2)").arg(last_com.value("name").toString()).arg(last_com.value("show_values").toString());
		QMetaObject::invokeMethod(&ITCObject::Instance(), "serverError", Qt::QueuedConnection, Q_ARG(QString, "Возврат из диалога. Оператор: " + tmp_lc));
	}
}