#include "exec_thread.h"
#include "itc_object.h"
#include "../common_functions/instruments.h"
#include "../xmlreader/myxmlreader.h"
#include <QScriptContextInfo>
#include <QScriptEngineAgent>

Evaluator* AutoExecThread::getEvaluator()
{
	return atev;
}

AutoExecThread::AutoExecThread(QObject* parent) : QThread(parent), 
	cur_alt(RESUME), execute(true),  mode_before_dialog(ExecParams::AM), 
	server_error(false), remote_engine(false)
	
{}

QVariant AutoExecThread::getParam(exec_params param)
{
	switch(param)
	{
		case SERVER_ERROR :		return server_error;
		case LAST_COMMAND :		return last_com;
		case ALTERNATIVE :		return cur_alt;
		case REMOTE_ENGINE :	return remote_engine;
		case RETURN_PARAMS :	return ret_vals;
		case LAST_IND_NAME :	return last_ind_name;
		default :				return QVariant();
	}
}

void AutoExecThread::setParam(exec_params param, QVariant val)
{
	switch(param)
	{
		case SERVER_ERROR :		server_error = val.toBool();		 break;
		case LAST_COMMAND :		last_com = val.toMap();				 break;
		case ALTERNATIVE :		cur_alt = Alternatives(val.toInt()); break;
		case REMOTE_ENGINE:     remote_engine = val.toBool();		 break;
		case RETURN_PARAMS :	ret_vals = val.toList();			 break;
		case LAST_IND_NAME :	last_ind_name = val.toString();		 break;
	}
}

void AutoExecThread::run()
{
	try
	{
		::CoInitialize(0);
		atev = new Evaluator(op);
		int event_loop_time_delay = op->get(ClientOptions::SYS_EVENT_LOOP_DEL).toInt();
		LOGSMODEL::Instance().statusChangeToFile(atev->srv_controller->getTimeMark());
		bool ev_flag = true;
		while(execute)
		{
			WaitForSingleObject(ITCObject::Instance().autoThreadExec, INFINITE);
			mutex.lock();
			ev_flag = true;
			/*Переключение режимов работы: 
			 * 1) Ожидание сигналов от сервера
			 * 2) Подключение к серверу
			 * 3) Тестирование модулей
			 * 4) Установка зависимости модулей на сервере
			 * 5) Запрос списка модулей с сервера
			 * 6) Запуск повторного тестирования оборудования из панели управления + запрет на любые действия до окончания 
			 * 7) Нормальный - исполнение директивы
			 */

			switch(mode)
			{
				//Режим ожидания сигналов
				case EVENT_LOOP:
				{
					while(event_flag)
					{
						Sleep(event_loop_time_delay);
						QApplication::processEvents(QEventLoop::EventLoopExec);
					}
					ev_flag = false;
				}
				break;
				//Основной режим исполнения
				case NORMAL :
				{
					atev->evaluate();	
					ITCObject::Instance().setGuiFlag(false);
				}
				break;
				//Дополнительные режимы
				case CONNECT_SERVER :	 	execute = atev->srv_controller->connect_to_servers(); break;
				case TEST_MODULES :		    atev->srv_controller->test_modules();				  break;
				case SET_DEP_MODULES :	    atev->srv_controller->set_dep_modules();			  break;
				case QUERY_MODULES_STATUS : atev->srv_controller->query_modules_status();		  break;
				case UPDATE_MODULES_LIST :  atev->srv_controller->update_modules_list();		  break;
				case PROPERTY :
				{
					if(last_ind_name.isEmpty())
						ITCObject::Instance().writeRes(QVariant());
					else
					{
						QAxObject* obj = atev->srv_controller->getServerContainsDirective(last_ind_name, last_ind_name);
						ITCObject::Instance().writeRes(obj->property(last_ind_name.toLocal8Bit()));
						last_ind_name.clear();
					}
					ITCObject::Instance().setGuiFlag(false);
				}
				case TIME_MARK :			
				{
					srv_time = atev->srv_controller->getTimeMark();
					ITCObject::Instance().setGuiFlag(false);
				}
				break;
				//Неизвестный режим
				default:
				{
					LOGSMODEL::Instance().addProtocol("Неизвестный режим работы");
					QMessageBox::critical(0, "Ошибка", "Неизвестный режим работы");
				}
			}//end switch

			//Переходим на обработку сообщений
			if(ev_flag)
				startEventLoop();

			mutex.unlock();
		}//end while
	}
	CATCH_EXCEPTION("AutoExecThread::run()");
};

void AutoExecThread::setMode(exe_mode md)
{
	event_flag = false;
	mutex.lock();

	mode = md;

	mutex.unlock();
}

int AutoExecThread::getMode()
{
	return mode;
}

void AutoExecThread::startEventLoop()
{
	try
	{
		event_flag = true;
		mode = EVENT_LOOP;
		SetEvent(ITCObject::Instance().autoThreadExec);
	}
	CATCH_EXCEPTION("mainExecThread::startEventLoop()");
}

void AutoExecThread::toDM()
{
	mode_before_dialog = ITCObject::Instance().getCurrentThreadMode();
	cur_alt = MOVE_TO_DM;
	atev->getParam(Evaluator::DEBUG).toBool() ? ITCObject::Instance().userReady() : SetEvent(ITCObject::Instance().autoThreadExec);
}

void AutoExecThread::toAM()
{
	instruments::changeModeMsg((mode_before_dialog == ExecParams::ED) ? "Переход в редактор" : "Переход в автоматический режим");
	QMetaObject::invokeMethod(&ITCObject::Instance(),"changemode", Qt::DirectConnection, Q_ARG(int, mode_before_dialog));
	ITCObject::Instance().setEvalParam(Evaluator::DIRECTIVE_SIGNAL, false);
	ITCObject::Instance().setCurrentThreadMode(mode_before_dialog);
	if(atev->getParam(Evaluator::DEBUG).toBool())
	{
		QMetaObject::invokeMethod(&ITCObject::Instance(),"setDebuggerBlock", Qt::QueuedConnection, Q_ARG(bool, false));
		ITCObject::Instance().userReady();
	}
	else
		SetEvent(ITCObject::Instance().autoThreadExec);

	if(server_error)
	{
		QString str_lc = QString("%1(%2)").arg(last_com.value("name").toString()).arg(last_com.value("show_values").toStringList().join(","));
		QMetaObject::invokeMethod(&ITCObject::Instance(), "serverError", Qt::QueuedConnection, Q_ARG(QString, "Возврат из диалога. Оператор: " + str_lc));
	}
}

void AutoExecThread::stopThread()
{
	/*QScriptEngine* eng = atev->getEngine();
	if(eng && eng->isEvaluating())
		return terminate();//atev->stopEvaluate();*/
	
	execute = false;
	event_flag = false;
	SetEvent(ITCObject::Instance().autoThreadExec);
}

Evaluator::Evaluator(const ClientOptions* options, QObject* parent) : 
	debug(false), op(options), exception_msg(true), nesting_lvl(0), directiveSignal(true), from_alternative(false)
{
	::CoInitialize(0);
	srv_controller = new ServerController(op);

	setServiceDirectives();
	readIndicators();
	com_map = XMLReader::Instance().getCommands();
	vars_settings = std::shared_ptr<QSettings>(new QSettings(QCoreApplication::applicationDirPath()+"/values.vars",QSettings::IniFormat));
	
	engine = new QScriptEngine();
	dial_engine = new QScriptEngine;
	connectVarsToEngine(dial_engine);

	time_map.insert("мс",	1);
	time_map.insert("с",	1000);
	time_map.insert("мин",	60000);
	time_map.insert("час",	1440000);
}

Evaluator::~Evaluator()
{
	srv_controller->disconnect_servers();
	::CoUninitialize();
}

void Evaluator::evaluate()
{
	if(ITCObject::Instance().getCurrentThreadMode() == ExecParams::DM)
		evaluateDirective();
	else
	{
		curPath.clear();
		QScriptEngine local_engine;
		QScriptEngineAgent agent(&local_engine);
		local_engine.setAgent(&agent);
		if(!debug) 
			setEngine(&local_engine);
		
		stopped = false;
		evaluateFile(ITCObject::Instance().getExeFileName(), engine, true);

		(ITCObject::Instance().getCurrentThreadMode() == ExecParams::AM) ? emit execFinishAM(stopped) : emit finishEditorExec();

		local_engine.abortEvaluation();
	}
	engine = NULL;
}

void Evaluator::disableExceptionMsg()
{
	exception_msg = false;
}

void AutoExecThread::resume()
{
	cur_alt = RESUME;
	atev->getParam(Evaluator::DEBUG).toBool() ? ITCObject::Instance().userReady() : SetEvent(ITCObject::Instance().autoThreadExec);
}

void AutoExecThread::restartLC()
{
	cur_alt = RESTART;
	atev->getParam(Evaluator::DEBUG).toBool() ? ITCObject::Instance().userReady() : SetEvent(ITCObject::Instance().autoThreadExec);
}

void Evaluator::stopEvaluate()
{
	stopped = true;
	engine->clearExceptions();
	if(engine->isEvaluating())
		engine->abortEvaluation();
}
void AutoExecThread::stopEvaluateAlt()
{
	try
	{
		cur_alt = STOP;
		atev->getParam(Evaluator::DEBUG).toBool() ? ITCObject::Instance().userReady() : SetEvent(ITCObject::Instance().autoThreadExec);
	}
	CATCH_EXCEPTION("AutoExecThread::stopEvaluate()");
}

QString AutoExecThread::getSrvTime()
{
	return srv_time;
}

QVariant Evaluator::createEmptyVal(QString val_type)
{
	if(val_type.contains("QVariantList"))
		return QVariantList();
	if(val_type.contains("QString"))
		return QString();

	return 0;
}

QScriptValue Evaluator::execFunction(QScriptContext* ctx, QScriptEngine*eng)
{    
	try
	{
		QScriptValue params = ctx->callee().property("prototype");
		QString name = params.property("name").toString();
		QString head = params.property("head").toString();
		int par_count = params.property("par_count").toInt32();
		int min_par = params.property("min_par").toInt32();
		QVariantList ret_par_indexes = params.property("ret_params").toVariant().toList();
		QScriptValue par_types = params.property("par_types");
		int script_params_count = ctx->argumentCount(), params_count = 0;
		QVariantList values;
		QStringList show_values;
		//Чтение аргументов функции
		////////////////////////////////////////////////////////////////////////
		for(int i = 0, end = par_count; i <end; ++i)
		{
			if(i > script_params_count)
			{
				if(!ret_par_indexes.contains(i) && (ExecParams::DM  != ITCObject::Instance().getCurrentThreadMode()))
					break;

				values << Evaluator::createEmptyVal(par_types.property(i).toString());
				++params_count;
			}
			else
			{
				QVariant val = ctx->argument(i).toVariant();
				values << (ret_par_indexes.contains(i) ? createEmptyVal(par_types.property(i).toString()) : val);
				show_values << instruments::QVariantToString(val, true);
				++params_count;
			}
		}
		QString hh2 = show_values.join(", ");
		if((params_count > par_count) || (params_count < min_par))
		{
			errorToProtocol(params_count, min_par, name);
			ITCObject::Instance().writeRes(1);
			return 1;
		}

		AutoExecThread& aet = ITCObject::Instance().getAutoExecThread();

		bool rem_eng = aet.getParam(AutoExecThread::REMOTE_ENGINE).toBool();

		QString showValuesStr = show_values.join(",");
		if(rem_eng)
		{
			aet.setParam(AutoExecThread::REMOTE_ENGINE, false);
			ITCObject::Instance().setGuiFlag(true);
			ExecParams::threadMode mode_before = ITCObject::Instance().getCurrentThreadMode();
			ITCObject::Instance().evalProgram(QString("%1(%2);\n").arg(name).arg(showValuesStr));
			while(ITCObject::Instance().getGuiFlag())
			{
				Sleep(20);
				QApplication::processEvents();
			}
			ITCObject::Instance().setCurrentThreadMode(mode_before);
			values = aet.getParam(AutoExecThread::RETURN_PARAMS).toList();
			
			foreach(QVariant ind, ret_par_indexes)
				findAndSetVar(ctx, ctx->argument(ind.toInt()).toString(), instruments::QVariantToScriptValue(values[ind.toInt()], eng));

			aet.setParam(AutoExecThread::REMOTE_ENGINE, true);
			QVariant res = ITCObject::Instance().readRes();
			return res.toInt();
		}
		else
		{
			////////////////////////////////////////////////////////////////////////
			//Сохранение имени команды и её параметров(как последней ушедшей на исполнение)
			 
			if(!ITCObject::Instance().getEvalParam(Evaluator::FROM_ALTERNATIVE).toBool())
			{
				QVariantMap lc;
				lc.insert("name",		 name);
				lc.insert("head",		 head);
				lc.insert("values",		 values);
				lc.insert("show_values", show_values);
			
				aet.setParam(AutoExecThread::LAST_COMMAND, lc);
			}
			QString time = ITCObject::Instance().getServerTime();
			QAxObject* obj = aet.getEvaluator()->srv_controller->getServerContainsDirective(head, name);
			if(obj)
			{
				LOGSMODEL::Instance().addProtocol(QString("%1 Выполняется директива  %2(%3)").arg(time).arg(name).arg(showValuesStr));

				QVariant res = 	obj->dynamicCall(head.toAscii(), values);


				instruments::makeProtocolMessage(QString("%1 %2(%3)").arg(ITCObject::Instance().getServerTime()).arg(name).arg(showValuesStr), res);

				if(ITCObject::Instance().getCurrentThreadMode() != ExecParams::DM)
				{
					foreach(QVariant ind, ret_par_indexes)
						findAndSetVar(ctx, ctx->argument(ind.toInt()).toString(), instruments::QVariantToScriptValue(values[ind.toInt()], eng));
				}
				if(!ITCObject::Instance().getEvalParam(Evaluator::FROM_ALTERNATIVE).toBool())
					aet.setParam(AutoExecThread::RETURN_PARAMS, values);

				ITCObject::Instance().writeRes(res);

				return res.toInt();
			}
		}
		return 1;
	}
	CATCH_EXCEPTION("Evaluator::execFunction()");
	return 1;
}

void Evaluator::connectFunctionToEngine(QScriptEngine* eng, QString name, QString header, QScriptEngine::FunctionSignature fs, const QScriptValue::PropertyFlags &flags)
{
	try
	{
		QScriptValue paramProto = eng->newObject();

		QStringList tmp_list = QStringList();
		if(!header.contains("()"))
			tmp_list = header.remove(QRegExp("\\^*(")).split(',');

		QVariantList ret_par_indexes;
		QScriptValue par_types = eng->newArray();
		int min_params = 0;
		for(QStringList::const_iterator start(tmp_list.begin()), itr(start), end(tmp_list.end()); itr != end; ++itr)
		{
			int i = itr - start;
			itr->contains("&") ? ret_par_indexes.push_back(i) : min_params = i + 1;
			par_types.setProperty(i, *itr);
		}
		
		paramProto.setProperty("name", name);
		paramProto.setProperty("head", header);
		paramProto.setProperty("par_count", tmp_list.count());
		paramProto.setProperty("min_par", min_params);
		paramProto.setProperty("ret_params", instruments::QVariantToScriptValue(ret_par_indexes, eng));
		paramProto.setProperty("par_types", par_types);

		eng->globalObject().setProperty(name,eng->newFunction(fs, paramProto),flags);
	}
	CATCH_EXCEPTION("Evaluator::connectFunctionToEngine()");
}

void Evaluator::setVarValue(const QString& name,QVariant value)
{
	try
	{
		vars_settings->setValue(name, value);
		vars_settings->sync();
	}
	CATCH_EXCEPTION("Evaluator::setVarValue()");
}

QVariant Evaluator::getVarValue(const QString& name)
{
	try
	{
		return vars_settings->value(name, 0);
	}
	CATCH_EXCEPTION("Evaluator::getVarValue()");
	return 1;
}

QScriptValue Evaluator::execScript(QScriptContext* ctx, QScriptEngine*eng)
{
	try
	{
		if(ctx->argumentCount() == 0)
		{
			LOGSMODEL::Instance().addProtocol("Ошибка выполнения директивы ВЫПОЛНИТЬ: незадано имя файла.");
			return 1;
		}
	
		bool isDebug = ITCObject::Instance().getEvalParam(Evaluator::DEBUG).toBool(); 
		bool isEditorExec = (ITCObject::Instance().getCurrentThreadMode() == ExecParams::ED);
		QFileInfo f_info(QString("%1/%2.js").arg(ITCObject::Instance().getEvalParam(Evaluator::CURRENT_PATH).toString()).arg(ctx->argument(0).toString()));
		QString fileName = f_info.canonicalFilePath();
	
		if(!isDebug && !isEditorExec)
			QMetaObject::invokeMethod(&ITCObject::Instance().getAutoExecThread(), "processExecuting", Qt::DirectConnection, Q_ARG(QString, f_info.fileName()));

		ITCObject::Instance().getAutoExecThread().getEvaluator()->evaluateFile(fileName, eng);
	
		if(!isDebug && !isEditorExec)
			QMetaObject::invokeMethod(&ITCObject::Instance().getAutoExecThread(), "returnToPrevious", Qt::DirectConnection);

		if(ITCObject::Instance().getEvalParam(Evaluator::STOP_EVALUATE).toBool())
			ITCObject::Instance().getAutoExecThread().getEvaluator()->getEngine()->abortEvaluation();
	}
	CATCH_EXCEPTION("Evaluator::execScript()");

	return 0;
}

QScriptValue Evaluator::inInform(QScriptContext* ctx, QScriptEngine*eng)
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
		ITCObject::Instance().waitUser(ITCObject::Instance().inputDataEvent);
		////////////////////////////////////////////////////////////////////////////////////////////////////

		QVariant res = ITCObject::Instance().readRes();

		LOGSMODEL::Instance().addProtocol("Было введено " + res.toString());
	
		return instruments::QVariantToScriptValue(res, eng);
	}
	CATCH_EXCEPTION("Evaluator::inInform()");
	return 0;
}

QScriptValue Evaluator::printText(QScriptContext *ctx, QScriptEngine *eng)
{
	try
	{
		QString msg = ctx->argument(0).isDate() ? ctx->argument(0).toString().remove(QRegExp("\\s[(].*[)]")) : instruments::QVariantToString(ctx->argument(0).toVariant(), false);

		LOGSMODEL::Instance().addProtocol(msg);
	}
	CATCH_EXCEPTION("Evaluator::printText()");
	return 0;
}

QScriptValue Evaluator::alternative(QScriptContext *ctx, QScriptEngine *eng)
{
	try
	{
		AutoExecThread& aet = ITCObject::Instance().getAutoExecThread();

		aet.setParam(AutoExecThread::SERVER_ERROR, true);
	
		if(LOGSMODEL::Instance().isConsoleMode())
		{
			LOGSMODEL::Instance().strToTestFile("Невозможно выполнение оператора выбора в консольном режиме");
			return 1;
		}
		QVariantMap lc_map	= aet.getParam(AutoExecThread::LAST_COMMAND).toMap();
		QString tmp_lc		= lc_map.value("name").toString()+"("+lc_map.value("show_values").toStringList().join(",")+")";
		LOGSMODEL::Instance().addProtocol("Вызов автоматического обработчика ошибок.");
		//Вызов окна выбора альтернативы продолжения выполнения директивы
		QMetaObject::invokeMethod(&ITCObject::Instance(), "serverError", Qt::QueuedConnection, Q_ARG(QString, "Ошибка оператора: " + tmp_lc));
		ITCObject::Instance().setEvalParam(Evaluator::FROM_ALTERNATIVE, true);
		while(aet.getParam(AutoExecThread::SERVER_ERROR).toBool())
		{
			ITCObject::Instance().waitUser(ITCObject::Instance().autoThreadExec);

			switch(aet.getParam(AutoExecThread::ALTERNATIVE).toInt())
			{
				case AutoExecThread::RESUME :
					aet.setParam(AutoExecThread::SERVER_ERROR, false);
				break;
				case AutoExecThread::RESTART :
				{
					ITCObject::Instance().setEvalParam(Evaluator::DIRECTIVE_SIGNAL, false);
					ITCObject::Instance().writeExecStr(tmp_lc);
					aet.getEvaluator()->evaluateDirective();
					if(ITCObject::Instance().readRes().toBool())
						QMetaObject::invokeMethod(&ITCObject::Instance(), "serverError", Qt::QueuedConnection, Q_ARG(QString, "Ошибка оператора: " + tmp_lc));
					else
						aet.setParam(AutoExecThread::SERVER_ERROR, false);
				}
				break;
				case AutoExecThread::MOVE_TO_DM :
				{
					aet.getEvaluator()->toDialog(NULL, 0);
					ITCObject::Instance().writeExecStr(tmp_lc);
				}
				break;
				case AutoExecThread::STOP : 
				{	
					aet.getEvaluator()->stopEvaluate();
					LOGSMODEL::Instance().addProtocol("Прекращение выполнения текущего процесса и всех вызвавших его процессов");
					aet.setParam(AutoExecThread::SERVER_ERROR, false);
				}
				break;
			}
		}
		ITCObject::Instance().setEvalParam(Evaluator::FROM_ALTERNATIVE, false);
		aet.setParam(AutoExecThread::ALTERNATIVE, AutoExecThread::RESUME);
		return ITCObject::Instance().readRes().toInt();
	}
	CATCH_EXCEPTION("Evaluator::alternative()");
	return 0;
}

void Evaluator::findIncludes(QString program, QString cur_dir)
{
	try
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
	CATCH_EXCEPTION("Evaluator::findIncludes()");
}


void Evaluator::evaluateFile(QString fileName, QScriptEngine* _engine, bool reset_nesting_level)
{
	try
	{
		(reset_nesting_level) ? nesting_lvl = 0 : ++nesting_lvl;
		
		if(!QFile::exists(fileName))
			return LOGSMODEL::Instance().addProtocol(QString("Ошибка: не найден файл %1").arg(fileName));

		QString tmp_str = debug ? "отлаживание" : "выполнение";
		bool rem_eng = ITCObject::Instance().getAutoExecThread().getParam(AutoExecThread::REMOTE_ENGINE).toBool();
		
		if(!curPath.isEmpty())
		{
			LOGSMODEL::Instance().addProtocol(QString("%1Начато %2 файла %3")
				.arg(ITCObject::Instance().getServerTime(rem_eng))
				.arg(tmp_str)
				.arg(fileName)
			);
		}
		QString previousPath = curPath;
		curPath = QFileInfo(fileName).canonicalPath();
		QString program = instruments::readFile(fileName);
		findIncludes(program, curPath);
		_engine->evaluate(program,fileName);
		if(exception_msg)
			protocolEngineErrors(_engine);

		if(!nesting_lvl)
			exception_msg = true;

		if(!reset_nesting_level)
			--nesting_lvl;

		QFileInfo fi(fileName);
		if(curPath.isEmpty())
			LOGSMODEL::Instance().addProtocol(QString("Завершено %1 процесса управления: %2 %3_%4\nДиректория процесса: %5")
				.arg(tmp_str)
				.arg(fi.baseName())
				.arg(QDate::currentDate().toString("yyyy.MM.dd"))
				.arg(ITCObject::Instance().getServerTime(rem_eng))
				.arg(fi.canonicalPath())
			);
		else
			LOGSMODEL::Instance().addProtocol(QString("%1 Завершено %2 файла %3").arg(ITCObject::Instance().getServerTime(rem_eng)).arg(tmp_str).arg(fileName));

		curPath = previousPath;
		include_files.clear();
	}
	CATCH_EXCEPTION("Evaluator::evaluateFile()");
}

QScriptValue Evaluator::toDialog(QScriptContext* ctx, QScriptEngine*eng)
{
	try
	{
		if(LOGSMODEL::Instance().isConsoleMode())
		{
			LOGSMODEL::Instance().strToTestFile("Невозможно выполенение оператора перехода в диалоговый режим в консольном режиме.");
			return 1;
		}
		ITCObject::Instance().setEvalParam(Evaluator::DIRECTIVE_SIGNAL, true);
		if(ITCObject::Instance().getEvalParam(Evaluator::DEBUG).toBool())
			QMetaObject::invokeMethod(&ITCObject::Instance(),"setDebuggerBlock",Qt::DirectConnection,Q_ARG(bool,true));

		ITCObject::Instance().setCurrentThreadMode(ExecParams::DM);
		QMetaObject::invokeMethod(&ITCObject::Instance(),"changemode", Qt::DirectConnection, Q_ARG(int, ExecParams::DM));
		while(true)
		{
			ITCObject::Instance().waitUser(ITCObject::Instance().autoThreadExec);

			if(ITCObject::Instance().getCurrentThreadMode() != ExecParams::DM)
				break;

			ITCObject::Instance().getAutoExecThread().getEvaluator()->evaluateDirective();
		}
		return 0;
	}
	CATCH_EXCEPTION("Evaluator::toDialog()");
	return 1;
}

QScriptValue Evaluator::exit(QScriptContext* ctx, QScriptEngine*eng)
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
	CATCH_EXCEPTION("Evaluator::exit()");
	return 1;
}

QScriptValue Evaluator::stop(QScriptContext* ctx, QScriptEngine*eng)
{
	try
	{
		ITCObject::Instance().getAutoExecThread().getEvaluator()->stopEvaluate();
	}
	CATCH_EXCEPTION("Evaluator::stop()");
	return 0;
}

void Evaluator::connectVarsToEngine(QScriptEngine* _engine)
{
	try
	{
		_engine->globalObject().setProperty("НОРМА", 0, QScriptValue::ReadOnly);

		_engine->globalObject().setProperty("УРОВЕНЬ_ПУ",_engine->newFunction(Evaluator::readNestingLvl), QScriptValue::PropertyGetter);

		//Подключение всех счетчиков наработки к МИИП для отображения и использования их в скриптах
		for(QMap<QString, QString>::iterator i = indicators.begin(); i != indicators.end(); ++i)
		{
			QScriptValue proto = _engine->newObject();
			proto.setProperty("head", i.value());
			proto.setProperty("name", i.key());
			_engine->globalObject().setProperty(i.key(), _engine->newFunction(Evaluator::readProperty, proto), QScriptValue::PropertyGetter);
			_engine->globalObject().setProperty(i.key(), _engine->newFunction(Evaluator::writePropertyErrorCatch, proto), QScriptValue::PropertySetter);
		}

		_engine->globalObject().setProperty("ОТСТУП", _engine->newFunction(Evaluator::setPadding), QScriptValue::PropertySetter);
		_engine->globalObject().setProperty("ОТСТУП", _engine->newFunction(Evaluator::getPadding), QScriptValue::PropertyGetter);

		//Подключение всех локальных директив к МИИП для использования их в скриптах
		for(str_fs_map::iterator i = fs_map.begin(); i != fs_map.end(); ++i)
			_engine->globalObject().setProperty(i.key(), _engine->newFunction(fs_map.value(i.key())), QScriptValue::ReadOnly);

		//Подключение всех не локальных директив к МИИП для использования их в скриптах
		for(str_map::iterator i = com_map.begin(); i != com_map.end(); ++i)
		{
			if(!fs_map.contains(i.key()))
				connectFunctionToEngine(_engine, i.key(), i.value(), Evaluator::execFunction, QScriptValue::ReadOnly);
		}
	}
	CATCH_EXCEPTION("Evaluator::connectVarsToEngine()");
}

QScriptEngine* Evaluator::getEngine()
{
	return engine;
}

void Evaluator::setEngine(QScriptEngine* _engine, bool need_connect)
{
	if(need_connect)
		connectVarsToEngine(_engine);

	engine = _engine;
}

QScriptValue Evaluator::readNestingLvl(QScriptContext* ctx, QScriptEngine*eng)
{
	return ITCObject::Instance().getEvalParam(NESTING_LVL).toInt();
}


QScriptValue Evaluator::readProperty(QScriptContext* ctx, QScriptEngine*eng)
{
	try
	{
		QScriptValue prot = ctx->callee().property("prototype");
		QString head = prot.property("head").toString();
		QString name = prot.property("name").toString();

		if(head.isEmpty())
			return QScriptValue();


		if(ITCObject::Instance().getAutoExecThread().getParam(AutoExecThread::REMOTE_ENGINE).toBool())
		{

			AutoExecThread& aet = ITCObject::Instance().getAutoExecThread();
			//aet.setParam(AutoExecThread::REMOTE_ENGINE, false);
			ITCObject::Instance().setGuiFlag(true);
			aet.setParam(AutoExecThread::LAST_IND_NAME, head);
			aet.setMode(AutoExecThread::PROPERTY);
			SetEvent(ITCObject::Instance().autoThreadExec);
			while(ITCObject::Instance().getGuiFlag())
			{
				Sleep(20);
				QApplication::processEvents();
			}
			return instruments::QVariantToScriptValue(ITCObject::Instance().readRes(), eng);
		}
		else
		{
			QAxObject* obj = ITCObject::Instance().getAutoExecThread().getEvaluator()->srv_controller->getServerContainsDirective(head, head);
			return obj ? instruments::QVariantToScriptValue(obj->property(head.toLocal8Bit()), eng) : QScriptValue();
		}
	}
	CATCH_EXCEPTION("Evaluator::readProperty()");
	return QScriptValue();
}

QScriptValue Evaluator::writePropertyErrorCatch(QScriptContext* ctx, QScriptEngine*eng)
{
	QScriptContextInfo sci(ctx->parentContext());
	QString msg = QString("Ошибка присвоения значения переменной %1 - только для чтения(строка: %2 символ: %3)")
					.arg(ctx->callee().property("prototype").property("name").toString())
					.arg(sci.lineNumber())
					.arg(sci.columnNumber());
	LOGSMODEL::Instance().addProtocol(msg);
	return QScriptValue();
}


QScriptValue Evaluator::textToFile(QScriptContext* ctx, QScriptEngine*eng)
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
			fname = QString("%1/%2").arg(ITCObject::Instance().getEvalParam(Evaluator::CURRENT_PATH).toString()).arg(fname);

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
	CATCH_EXCEPTION("Evaluator::textToFile()");
	return 1;
}

QScriptValue Evaluator::convertTime(QScriptContext* ctx, QScriptEngine*eng)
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
				return QTime(time / 60,time % 60).toString("hh час mm мин");
			}
			else
				LOGSMODEL::Instance().addProtocol("Ошибка выполнения директивы ПРЕОБРАЗОВАТЬ: несоответствии типа входной переменной.");
		}
		return "";
	}
	CATCH_EXCEPTION("Evaluator::convertTime()");
	return 1;
}

QScriptValue Evaluator::restoreVars(QScriptContext* ctx, QScriptEngine*eng)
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
		bool res_val = 0;
		foreach(QString name,ctx->argument(0).toVariant().toStringList())
		{
			QScriptValue sc_val = instruments::QVariantToScriptValue(ITCObject::Instance().getAutoExecThread().getEvaluator()->getVarValue(name), eng);
			findAndSetVar(ctx, name, sc_val);

			param_values += QString("%1 = %2, ").arg(name).arg(instruments::QVariantToString(sc_val.toVariant(), true));
		}
		///////////////////////////////////////////////////////////////////////////////////////////////////////////////////

		param_values.chop(1);

		LOGSMODEL::Instance().addProtocol("Операция восстановления значений: " + param_values);
		return res_val;
	}
	CATCH_EXCEPTION("Evaluator::restoreVars()");
	return 1;
}

QScriptValue Evaluator::storeVars(QScriptContext* ctx, QScriptEngine*eng)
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
				ITCObject::Instance().getAutoExecThread().getEvaluator()->setVarValue(name,sc_val.toVariant());
				param_values += QString("%1 = %2,").arg(name).arg(instruments::QVariantToString(sc_val.toVariant(), true));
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
	CATCH_EXCEPTION("Evaluator::storeVars()");
	return 1;
}

void Evaluator::findAndSetVar(QScriptContext* ctx, const QString& name, QScriptValue val)
{
	try
	{
		if(name.isEmpty())
			return;

		if(!ctx->activationObject().property(name).isValid())
		{
			QScriptContext* parent_ctx = ctx->parentContext();
			(parent_ctx) ? findAndSetVar(parent_ctx, name, val) : ctx->thisObject().setProperty(name, val);
		}
		else
			ctx->activationObject().setProperty(name, val);
	}
	CATCH_EXCEPTION("Evaluator::findAndSetVar()");
}

QScriptValue Evaluator::findVar(QScriptContext* ctx, const QString& name)
{
	try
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
	CATCH_EXCEPTION("Evaluator::findVar()");
	return QScriptValue();
}

QScriptValue Evaluator::chooseVal(QScriptContext* ctx, QScriptEngine*eng)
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
			str_vals.push_back(instruments::QVariantToString(*itr, true));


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
		ITCObject::Instance().waitUser(ITCObject::Instance().inputDataEvent);
		////////////////////////////////////////////////////////////////////////////////////////////////////
		int ind = ITCObject::Instance().readRes().toInt();

		LOGSMODEL::Instance().addProtocol("Выбрано " + str_vals[ind]);
	
		return instruments::QVariantToScriptValue(vals[ind], eng);
	}
	CATCH_EXCEPTION("Evaluator::chooseVal()");
	return 1;
}

QScriptValue Evaluator::skipNPK(QScriptContext* ctx, QScriptEngine*eng)
{
	return 0;
}

void Evaluator::protocolEngineErrors(QScriptEngine* eng)
{
	try
	{
		if(eng->hasUncaughtException())
		{
			QScriptValue exp = eng->uncaughtException();
			LOGSMODEL::Instance().addProtocol(QString("Ошибка в файле %1 в строке %2;%3")
				.arg(exp.property(QLatin1String("fileName")).toString())
				.arg(exp.property(QLatin1String("lineNumber")).toInt32())
				.arg(exp.property(QLatin1String("message")).toString()));
			eng->clearExceptions();
		}
	}
	CATCH_EXCEPTION("Evaluator::protocolEngineErrors()");
}

void Evaluator::setBreakPoint(QString fileName, int lineNumber, int ignoreCount, QString condition, bool single_shot, bool enabled)
{
	try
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
	CATCH_EXCEPTION("Evaluator::setBreakPoint()");
}

void Evaluator::removeBreakPoint(QString fileName, int lineNumber)
{
	try
	{
		auto list_itr = std::find_if(bp_list.begin(), bp_list.end(), 
			[fileName, lineNumber](BPInfo bp)
			{
				return ((bp.file_name == fileName) && (bp.line_num == lineNumber));
			});
		bp_list.removeAt(list_itr - bp_list.begin());
	}
	CATCH_EXCEPTION("Evaluator::removeBreakPoint()");
}

void Evaluator::evaluateDirective()
{
	try
	{
		QString program = ITCObject::Instance().readExecStr();
		dial_engine->evaluate(program);
		if(dial_engine->hasUncaughtException())
		{
			QScriptValue exp = dial_engine->uncaughtException();
			LOGSMODEL::Instance().addProtocol(QString("Ошибка при выполнении оператора: %1 - %2")
				.arg(program)
				.arg(exp.property(QLatin1String("message")).toString()));
		}
																					
		if(directiveSignal)
			QMetaObject::invokeMethod(&ITCObject::Instance(), "execFinishDM");
	}
	CATCH_EXCEPTION("Evaluator::evaluateDirective()");
}

void Evaluator::setServiceDirectives()
{
	fs_map.insert("ДИАЛОГ",			Evaluator::toDialog);
	fs_map.insert("ВЫХОД",			Evaluator::exit);
	fs_map.insert("СТОП",			Evaluator::stop);
	fs_map.insert("ВЫПОЛНИТЬ",		Evaluator::execScript);
	fs_map.insert("ВВЕСТИ",			Evaluator::inInform);
	fs_map.insert("ВЫВЕСТИ",		Evaluator::printText);
	fs_map.insert("ALT",			Evaluator::alternative);
	fs_map.insert("ВЫВЕСТИ_В_ФАЙЛ",	Evaluator::textToFile);
	fs_map.insert("ПРОПУСТИТЬ_НПК",	Evaluator::skipNPK);
	fs_map.insert("ПРЕОБРАЗОВАТЬ",	Evaluator::convertTime);
	fs_map.insert("ВОССТАНОВИТЬ",	Evaluator::restoreVars);
	fs_map.insert("ЗАПОМНИТЬ",		Evaluator::storeVars);
	fs_map.insert("ВЫБРАТЬ",		Evaluator::chooseVal);
}

void Evaluator::readIndicators()
{
	try
	{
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
	}
	CATCH_EXCEPTION("Evaluator::readIndicators()");
}

const QMap<QString, int> Evaluator::getTimeMap()
{
	return time_map;
}

QList<BPInfo> Evaluator::getBreakPoints()
{
	return bp_list;
}

void Evaluator::errorToProtocol(int params_count, int need_params, QString name)
{
	LOGSMODEL::Instance().addProtocol(QString("Ошибка выполнения директивы %1: неверное количество входных параметров(%2 вместо %3)").arg(name).arg(params_count).arg(need_params));
}

QVariant Evaluator::getParam(Evaluator::PARAMS param)
{
	switch(param)
	{
		case DEBUG :			return debug;
		case NESTING_LVL :		return nesting_lvl;
		case CURRENT_PATH :		return curPath;
		case DIRECTIVE_SIGNAL : return directiveSignal;
		case FROM_ALTERNATIVE : return from_alternative;
		case STOP_EVALUATE	:	return stopped;
		default :				return QVariant();
	}
}

void Evaluator::setParam(Evaluator::PARAMS param, QVariant val)
{
	switch(param)
	{
		case DEBUG :			debug = val.toBool();			 break;
		case NESTING_LVL :		nesting_lvl = val.toBool();		 break;
		case CURRENT_PATH :		curPath = val.toString();		 break;
		case DIRECTIVE_SIGNAL : directiveSignal = val.toBool();  break;
		case FROM_ALTERNATIVE : from_alternative = val.toBool(); break;
		case STOP_EVALUATE :	stopped = val.toBool();			 break;
	}
}


QScriptValue Evaluator::setPadding(QScriptContext* ctx, QScriptEngine* eng)
{
	LOGSMODEL::Instance().setPadding(ctx->argument(0).toInt32());
	return true;
}

QScriptValue Evaluator::getPadding(QScriptContext* ctx, QScriptEngine* eng)
{
	return LOGSMODEL::Instance().getPadding();
}

void Evaluator::abortAll()
{
	try
	{
		if(from_alternative)
			ITCObject::Instance().getAutoExecThread().stopEvaluateAlt();//Функция потока

		if(engine)
			stopEvaluate();
		dial_engine->abortEvaluation();
		dial_engine->clearExceptions();
	}
	CATCH_EXCEPTION("Evaluator::abortAll()");
}