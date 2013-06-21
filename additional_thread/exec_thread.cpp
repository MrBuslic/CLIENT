#include "exec_thread.h"
#include "itc_object.h"
#include "../common_functions/instruments.h"
#include "../xmlreader/myxmlreader.h"
#include <QScriptContextInfo>
#include <QScriptEngineAgent>

#pragma pack(push, 1)
#include "../mca_dll/MCAPUOP.h"
#pragma pack(pop)

Evaluator* AutoExecThread::getEvaluator()
{
	return atev;
}

AutoExecThread::AutoExecThread(QObject* parent) : MyExecThread(parent), 
	cur_alt(RESUME), mode_before_dialog(ExecParams::AM), 
	server_error(false), remote_engine(false), atev(NULL)
	
{}

AutoExecThread::~AutoExecThread()
{
	if(atev)
		delete atev;
}

QVariant AutoExecThread::getParam(exec_params param)
{
	Trace T("AutoExecThread::getParam");
	T << "Start with " << param << std::endl;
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
	Trace T("AutoExecThread::setParam");
	T << "Start with " << QString::number(param).toStdString() << " " << instruments::QVariantToString(val, false).toStdString() << std::endl;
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

AutoExecThread::exe_mode AutoExecThread::getMode()
{
	mutex.lock();
	return exec_queue.isEmpty() ? EVENT_LOOP : mode;
	mutex.unlock();
}

void AutoExecThread::run()
{
	try
	{
		//::CoInitialize(0);
		atev = new Evaluator(op);
		int event_loop_time_delay = op->get(ClientOptions::SYS_EVENT_LOOP_DEL).toInt();
		
		while(execute)
		{
			
			/*WaitForSingleObject(ITCObject::Instance().autoThreadExec, INFINITE);
			ResetEvent(ITCObject::Instance().autoThreadExec);*/
			/*Переключение режимов работы: 
			 * 1) Ожидание сигналов от сервера
			 * 2) Подключение к серверу
			 * 3) Тестирование модулей
			 * 4) Установка зависимости модулей на сервере
			 * 5) Запрос списка модулей с сервера
			 * 6) Запуск повторного тестирования оборудования из панели управления + запрет на любые действия до окончания 
			 * 7) Нормальный - исполнение директивы
			 */
			do
			{
				Sleep(event_loop_time_delay);
				QApplication::processEvents(QEventLoop::EventLoopExec);
			}while(exec_queue.isEmpty() && execute);

			if(exec_queue.isEmpty())//Если вышел из ожидания  сигналов и очередь пуста значит требуется завершить поток
				break;

			mutex.lock();
			mode = exec_queue.takeFirst();
			mutex.unlock();

			switch(mode)
			{
				//Основной режим исполнения
				case NORMAL :
				{
					atev->evaluate();	
					ITCObject::Instance().setGuiFlag(false);
				}
				break;
				//Дополнительные режимы
				case CONNECT_SERVER : execute = atev->srv_controller->connect_to_servers(); break;
				case TEST_MODULES :	atev->srv_controller->test_modules(); break;
				case SET_DEP_MODULES : atev->srv_controller->set_dep_modules(); break;
				case RECONFIG_MODULES : atev->srv_controller->reconfig_modules(); break;
				case QUERY_MODULES_STATUS : atev->srv_controller->query_modules_status(); break;
				case UPDATE_MODULES_LIST : atev->srv_controller->update_modules_list(); break;
				case PROPERTY :
				{
					if(last_ind_name.isEmpty())
						ITCObject::Instance().writeRes(QVariant());
					else
					{
						QAxObject* obj = atev->srv_controller->getServerContainsDirective(last_ind_name, last_ind_name, true);
						
						ITCObject::Instance().writeRes(obj ? obj->property(last_ind_name.toLocal8Bit()) : QVariant());
						last_ind_name.clear();
					}
					ITCObject::Instance().setGuiFlag(false);
				}
				case TIME_MARK :			
				{
					srv_time = atev->srv_controller->getTimeMark(execute);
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
			/*if(ev_flag)
				startEventLoop();*/
	
		}//end while
		emit finished();
	}
	CATCH_EXCEPTION("AutoExecThread::run()");
};

void AutoExecThread::addMode(exe_mode md)
{
	Trace T("AutoExecThread::addMode");
	T << "Start " << std::endl;

	mutex.lock();

	exec_queue.push_back(md);

	mutex.unlock();
	
	T << "Finish " << std::endl;
}

void AutoExecThread::toDM()
{
	try
	{
		Trace T("AutoExecThread::toDM");
		T << "Start " << std::endl;
		savePreviousExecMode();
		cur_alt = MOVE_TO_DM;
		atev->getParam(Evaluator::DEBUG).toBool() ? ITCObject::Instance().userReady() : SetEvent(ITCObject::Instance().autoThreadExec);
	}
	CATCH_EXCEPTION("AutoExecThread::toDM()");
}

void AutoExecThread::toAM()
{
	try
	{
		Trace T("AutoExecThread::toAM");
		T << "Start " << std::endl;
		instruments::changeModeMsg((mode_before_dialog == ExecParams::ED) ? "Переход в редактор" : "Переход в автоматический режим");
		QMetaObject::invokeMethod(&ITCObject::Instance(),"changemode", Qt::DirectConnection, Q_ARG(int, mode_before_dialog));
		ITCObject::Instance().setEvalParam(Evaluator::DIRECTIVE_SIGNAL, false);
		ITCObject::Instance().setCurrentThreadMode(mode_before_dialog);
		if(atev->getParam(Evaluator::DEBUG).toBool())
		{
			T << "unblock debugger " << std::endl;
			QMetaObject::invokeMethod(&ITCObject::Instance(),"setDebuggerBlock", Qt::QueuedConnection, Q_ARG(bool, false));
			ITCObject::Instance().userReady();
		}
		else
			SetEvent(ITCObject::Instance().autoThreadExec);

		if(server_error)
		{
			T << "return via server error " << std::endl;
			QString str_lc = QString("%1(%2)").arg(last_com.value("name").toString()).arg(last_com.value("show_values").toStringList().join(","));
			QMetaObject::invokeMethod(&ITCObject::Instance(), "serverError", Qt::QueuedConnection, Q_ARG(QString, "Возврат из диалога. Оператор: " + str_lc));
		}
	}
	CATCH_EXCEPTION("AutoExecThread::toAM()");
}


void AutoExecThread::savePreviousExecMode()
{
	mode_before_dialog = ITCObject::Instance().getCurrentThreadMode();
}

Evaluator::Evaluator(const ClientOptions* options, QObject* parent) : 
	debug(false), op(options), exception_msg(true), nesting_lvl(0), directiveSignal(true), from_alternative(false), stopped(false)
{
	::CoInitialize(0);
	srv_controller = new ServerController(op);
	connect(srv_controller, SIGNAL(NPKError(int, QString)), this, SLOT(npkError(int, QString)));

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
	delete srv_controller;
	delete dial_engine;
	if(engine)
		delete engine;
	::CoUninitialize();
}

void Evaluator::evaluate()
{
	try
	{
		//Trace T("Evaluator::evaluate");
		//T << "Start " << std::endl;
		if(ITCObject::Instance().getCurrentThreadMode() == ExecParams::DM)
		{
			evaluateDirective();
		}
		else
		{
			//T << "evaluate in AM " << std::endl;
			curPath.clear();
			QScriptEngine local_engine;
			QScriptEngineAgent agent(&local_engine);
			local_engine.setAgent(&agent);
			if(!debug) 
			{
				if(engine)
					delete engine;

				setEngine(&local_engine);
			}
			emit updateDebugger();
			WaitForSingleObject(ITCObject::Instance().updateDebuggerEvent, INFINITE);
			stopped = false;
			evaluateFile(ITCObject::Instance().getExeFileName(), engine, true);

			(ITCObject::Instance().getCurrentThreadMode() == ExecParams::AM) ? emit execFinishAM(stopped) : emit finishEditorExec();

			if(!debug)
				local_engine.abortEvaluation();
			else
				engine->abortEvaluation();
		}
	}
	CATCH_EXCEPTION("Evaluator::evaluate()");
	engine = NULL;
	document_path.clear();
}

void Evaluator::disableExceptionMsg()
{
	exception_msg = false;
}

void AutoExecThread::resume()
{
	cur_alt = RESUME;
	if(!ITCObject::Instance().getEvalParam(Evaluator::DEBUG).toBool() && (ITCObject::Instance().getCurrentThreadMode() == ExecParams::DM))
		SetEvent(ITCObject::Instance().npkWaitUser);
	else
		atev->getParam(Evaluator::DEBUG).toBool() ? ITCObject::Instance().userReady() : SetEvent(ITCObject::Instance().autoThreadExec);
}

void AutoExecThread::restartLC()
{
	cur_alt = RESTART;
	atev->getParam(Evaluator::DEBUG).toBool() ? ITCObject::Instance().userReady() : SetEvent(ITCObject::Instance().autoThreadExec);
}

void Evaluator::stopEvaluate()
{
	try
	{
		Trace T("Evaluator::stopEvaluate");
		T << "Start " << std::endl;
		stopped = true;
		if(!engine)
			return;

		engine->clearExceptions();
		T << "after clear " << std::endl;
		if(engine->isEvaluating())
		{
			T << "before abort" << std::endl;
			engine->abortEvaluation();
		}
	}
	CATCH_EXCEPTION("Evaluator::stopEvaluate()");
}
void AutoExecThread::stopEvaluateAlt()
{
	try
	{
		cur_alt = STOP;
		if(!ITCObject::Instance().getEvalParam(Evaluator::DEBUG).toBool() && (ITCObject::Instance().getCurrentThreadMode() == ExecParams::DM))
			SetEvent(ITCObject::Instance().npkWaitUser);
		else
			atev->getParam(Evaluator::DEBUG).toBool() ? ITCObject::Instance().userReady() : SetEvent(ITCObject::Instance().autoThreadExec);
	}
	CATCH_EXCEPTION("AutoExecThread::stopEvaluateAlt()");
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
	if(val_type.contains("double") || val_type.contains("float"))
		return 0.0;

	return 0;
}

QScriptValue Evaluator::execFunction(QScriptContext* ctx, QScriptEngine*eng)
{    
	try
	{
		if(ITCObject::Instance().getEvalParam(Evaluator::STOP_EVALUATE).toBool())
		{
			eng->abortEvaluation();
			return 1;
		}
		Trace T("Evaluator::execFunction");
		T << "Start with " << ctx->toString().toLocal8Bit().data() << std::endl;
		QScriptValue params = ctx->callee().property("prototype");
		QString name = params.property("name").toString();
		QString head = params.property("head").toString();
		int par_count = params.property("par_count").toInt32();
		int min_par = params.property("min_par").toInt32();
		QVariantList ret_par_indexes = params.property("ret_params").toVariant().toList();
		QScriptValue par_types = params.property("par_types");
		T << "start read arguments " << std::endl;
		int script_params_count = ctx->argumentCount(), params_count = 0;
		T << "input arguments count " << script_params_count << std::endl;
		QVariantList values;
		QStringList show_values;
		//Чтение аргументов функции
		////////////////////////////////////////////////////////////////////////
		T << "build arguments " << std::endl;
		for(int i = 0, end = par_count; i <end; ++i)
		{
			QString par_type = par_types.property(i).toString();
			if(i > script_params_count)
			{
				if(!ret_par_indexes.contains(i) && (ExecParams::DM  != ITCObject::Instance().getCurrentThreadMode()))
					break;

				values << Evaluator::createEmptyVal(par_type);
				++params_count;
			}
			else
			{
				QVariant val = ctx->argument(i).toVariant();
				values << (ret_par_indexes.contains(i) ? createEmptyVal(par_type) : val);
				show_values << instruments::QVariantToString(val, par_type.contains("int"));
				++params_count;
			}
		}
		T << "func params " << show_values.join(", ").toStdString() << std::endl;
		T << "check arguments count" << std::endl;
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
			T << "remote exec" << std::endl;
			aet.setParam(AutoExecThread::REMOTE_ENGINE, false);
			ITCObject::Instance().setGuiFlag(true);
			ExecParams::threadMode mode_before = ITCObject::Instance().getCurrentThreadMode();
			ITCObject::Instance().getAutoExecThread().savePreviousExecMode();
			ITCObject::Instance().evalProgram(QString("%1(%2);\n").arg(name).arg(showValuesStr));
			T << "start wait exec in another thread" << std::endl;
			while(ITCObject::Instance().getGuiFlag())
			{
				Sleep(20);
				QApplication::processEvents();
				if(ITCObject::Instance().getEvalParam(Evaluator::STOP_EVALUATE).toBool())
				{
					eng->abortEvaluation();
					break;
				}
			}
			T << "finish wait exec in another thread" << std::endl;
			ITCObject::Instance().setCurrentThreadMode(mode_before);
			values = aet.getParam(AutoExecThread::RETURN_PARAMS).toList();
			T << "need build return values " << ret_par_indexes.count() << std::endl;
			std::sort(ret_par_indexes.begin(), ret_par_indexes.end(), [](QVariant a, QVariant b){return a.toInt() < b.toInt();});
			if(!ret_par_indexes.isEmpty() && (values.count() > ret_par_indexes.last().toInt()))
				foreach(QVariant ind, ret_par_indexes)
					findAndSetVar(ctx, ctx->argument(ind.toInt()).toString(), instruments::QVariantToScriptValue(values[ind.toInt()], eng));

			aet.setParam(AutoExecThread::REMOTE_ENGINE, true);
			T << "read res and return it" << std::endl;
			QVariant res = ITCObject::Instance().readRes();
			
			return res.toInt();
		}
		else
		{
			////////////////////////////////////////////////////////////////////////
			//Сохранение имени команды и её параметров(как последней ушедшей на исполнение)
			T << "build params for exec" << std::endl;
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
			T << "lok for directive in server" << std::endl;
			QAxObject* obj = aet.getEvaluator()->srv_controller->getServerContainsDirective(head, name);
			if(obj)
			{
				T << "directive find in server" << std::endl;
				LOGSMODEL::Instance().addProtocol(QString("%1 Выполняется директива  %2(%3)").arg(time).arg(name).arg(showValuesStr));
				
				T << "start exec directive " << head.toStdString() <<  " " << instruments::variantListToString(values).toStdString() <<std::endl;
				QVariant res = 	obj->dynamicCall(head.toAscii(), values);
				//QVariant res = obj->dynamicCall("SetNPKError(int, QString)", QVariantList() << 0 << "TEST NPK!"); //для тестов
				T << "finish exec directive" << std::endl;

				instruments::makeProtocolMessage(QString("%1 %2(%3)").arg(ITCObject::Instance().getServerTime()).arg(name).arg(showValuesStr), res);
				T << "check mode" << std::endl;
				if(ITCObject::Instance().getCurrentThreadMode() != ExecParams::DM)
				{
					T << "set return vals" << std::endl;
					foreach(QVariant ind, ret_par_indexes)
						findAndSetVar(ctx, ctx->argument(ind.toInt()).toString(), instruments::QVariantToScriptValue(values[ind.toInt()], eng));
				}
				if(!ITCObject::Instance().getEvalParam(Evaluator::FROM_ALTERNATIVE).toBool())
					aet.setParam(AutoExecThread::RETURN_PARAMS, values);
				T << "write res and return" << std::endl;
				ITCObject::Instance().writeRes(res);
				
				
				if(ITCObject::Instance().getEvalParam(Evaluator::DEBUG).toBool() || (ITCObject::Instance().getCurrentThreadMode() != ExecParams::DM))
				{
					aet.getEvaluator()->mutex.lock();
					QVariantList npk_val = ITCObject::Instance().getEvalParam(Evaluator::NPK_ERROR).toList();
					aet.getEvaluator()->mutex.unlock();
					if(npk_val.count() == 3)
					{
						typedef DataStructure DS;
						int btns = DS::RESUME_BTN | DS::STOP_BTN;// | DS::DIALOG_BTN;
						eng->evaluate(QString("ALT(\"%1\", %2)").arg(npk_val[1].toString()).arg(btns));
						npk_val.clear();
					}
				}
				return res.toInt();
			}
		}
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
		Trace T("Evaluator::setVarValue");
		T << "Start " << std::endl;
		vars_settings->setValue(name, value);
		T << "sync data " << std::endl;
		vars_settings->sync();
	}
	CATCH_EXCEPTION("Evaluator::setVarValue()");
}

QVariant Evaluator::getVarValue(const QString& name)
{
	try
	{
		Trace T("Evaluator::getVarValue");
		T << "Start " << std::endl;
		return vars_settings->value(name, 0);
	}
	CATCH_EXCEPTION("Evaluator::getVarValue()");
	return 1;
}

QScriptValue Evaluator::execScript(QScriptContext* ctx, QScriptEngine*eng)
{
	try
	{
		Trace T("Evaluator::execScript");
		T << "Start " << std::endl;
		if(ctx->argumentCount() == 0)
		{
			LOGSMODEL::Instance().addProtocol("Ошибка выполнения директивы ВЫПОЛНИТЬ: незадано имя файла.");
			return 1;
		}
		
		bool isDebug = ITCObject::Instance().getEvalParam(Evaluator::DEBUG).toBool(); 
		bool isEditorExec = (ITCObject::Instance().getCurrentThreadMode() == ExecParams::ED);
		QString f_name = (ctx->argument(0).toString().right(3) == ".js") ? ctx->argument(0).toString() : ctx->argument(0).toString() + ".js";
		QFileInfo f_info(QString("%1/%2").arg(ITCObject::Instance().getEvalParam(Evaluator::CURRENT_PATH).toString()).arg(f_name));
		QString fileName = f_info.canonicalFilePath();
	
		if(!isDebug && !isEditorExec)
			QMetaObject::invokeMethod(&ITCObject::Instance().getAutoExecThread(), "processExecuting", Qt::DirectConnection, Q_ARG(QString, f_info.fileName()));
		T << "start evaluate " << std::endl;
		ITCObject::Instance().getAutoExecThread().getEvaluator()->evaluateFile(fileName, eng);
		T << "finish evaluate " << std::endl;
		if(!isDebug && !isEditorExec)
			QMetaObject::invokeMethod(&ITCObject::Instance().getAutoExecThread(), "returnToPrevious", Qt::DirectConnection);
		T << "check for stop" << std::endl;
		/*if(ITCObject::Instance().getEvalParam(Evaluator::STOP_EVALUATE).toBool())
			eng->abortEvaluation();*/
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
		Trace T("Evaluator::printText");
		T << "create msg " << std::endl;
		QString msg = ctx->argument(0).isDate() ? ctx->argument(0).toString().remove(QRegExp("\\s[(].*[)]")) : instruments::QVariantToString(ctx->argument(0).toVariant(), true);
		T << "add to protocol " << std::endl;
		LOGSMODEL::Instance().addProtocol(msg);
	}
	CATCH_EXCEPTION("Evaluator::printText()");
	return 0;
}

QScriptValue Evaluator::alternative(QScriptContext *ctx, QScriptEngine *eng)
{
	try
	{
		Trace T("Evaluator::alternative");
		T << "Start " << std::endl;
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
		T << "emit show window " << std::endl;
		QString msg = ctx->argumentCount() ?  ctx->argument(0).toString() : "Ошибка оператора: " + tmp_lc;

		int btns = (ctx->argumentCount() >= 2) ? ctx->argument(1).toNumber() : DataStructure::ALL;

		QMetaObject::invokeMethod(&ITCObject::Instance(), "serverError", Qt::QueuedConnection, Q_ARG(QString, msg), Q_ARG(int, btns));
		ITCObject::Instance().setEvalParam(Evaluator::FROM_ALTERNATIVE, true);
		 
		while(aet.getParam(AutoExecThread::SERVER_ERROR).toBool())
		{
			T << "start wait user " << std::endl;
			ITCObject::Instance().waitUser(ITCObject::Instance().autoThreadExec);

			switch(aet.getParam(AutoExecThread::ALTERNATIVE).toInt())
			{
				case AutoExecThread::RESUME :
				{
					T << "resume " << std::endl;
					aet.setParam(AutoExecThread::SERVER_ERROR, false);
				}
				break;
				case AutoExecThread::RESTART :
				{
					T << "restart " << std::endl;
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
					T << "to DM " << std::endl;
					aet.getEvaluator()->toDialog(NULL, 0);
					ITCObject::Instance().writeExecStr(tmp_lc);
				}
				break;
				case AutoExecThread::STOP : 
				{	
					T << "stop " << std::endl;
					aet.getEvaluator()->stopEvaluate();
					LOGSMODEL::Instance().addProtocol("Прекращение выполнения текущего процесса и всех вызвавших его процессов");
					aet.setParam(AutoExecThread::SERVER_ERROR, false);
				}
				break;
			}
		}
		T << "set param " << std::endl;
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
		QRegExp rx("@include[\\t\\s]+(\"?[а-яА-ЯЁёa-zA-Z0-9\\+\\=\\-_/\\(\\.\\.)]+\\.[a-zA-Z]{1,5}\"?)\\W");
		int pos = 0;
		while ((pos = rx.indexIn(program, pos)) != -1)
		{
			QString format = rx.cap(0);
			QString f_name = rx.cap(1);
			if(f_name.contains(QRegExp("^[\"|\']")))
			{
				QString tmp_fname = QString("%1/%2").arg(cur_dir).arg(f_name).replace(QRegExp("[\"\']"), "");
				QString fileName = QFileInfo(tmp_fname).canonicalFilePath();

				if(!QFile::exists(fileName))
					return LOGSMODEL::Instance().addProtocol(QString("Ошибка добавления описаний из файла %1. Файл не найден").arg(tmp_fname));

				QString inc_program = instruments::readFile(fileName);
				findIncludes(inc_program, fileName.left(fileName.lastIndexOf('/')));
				//inc_program = QString("try{\n%1\n}\ncatch(e)\n{\n if(e!=='exit')\n  throw e;\n}").arg(inc_program);
				engine->evaluate(inc_program, fileName);
			}
			else
				LOGSMODEL::Instance().addProtocol(QString("Ошибка добавления описаний из файла %1. Неправильный формат добавления. Ожидается @include \"имя файла\"").arg(format)); 

			pos += rx.matchedLength();
		}
	}
	CATCH_EXCEPTION("Evaluator::findIncludes()");
}


void Evaluator::evaluateFile(QString fileName, QScriptEngine* _engine, bool reset_nesting_level)
{
	try
	{
		Trace T("Evaluator::evaluateFile");
		T << "inc nesting level " << std::endl;
		if(reset_nesting_level) 
		{
			nesting_lvl = 0;
			document_path.clear();
			stopped = false;
		}
		else
			++nesting_lvl;
		
		if(!QFile::exists(fileName))
			return LOGSMODEL::Instance().addProtocol(QString("Ошибка: не найден файл %1").arg(fileName));

		QString tmp_str = debug ? "отлаживание" : "выполнение";
		bool rem_eng = ITCObject::Instance().getAutoExecThread().getParam(AutoExecThread::REMOTE_ENGINE).toBool();
		
		T << "check path " << std::endl;
		if(debug || !curPath.isEmpty())
		{
			LOGSMODEL::Instance().addProtocol(QString("%1Начато %2 файла %3")
				.arg(ITCObject::Instance().getServerTime(rem_eng))
				.arg(tmp_str)
				.arg(fileName)
			);
		}
		QString previousPath = curPath;
		curPath = QFileInfo(fileName).canonicalPath();
		if(!nesting_lvl)
			document_path = curPath;
		T << "read file " << std::endl;
		QString program = instruments::readFile(fileName);
		findIncludes(program, curPath);
		T << "start evaluate " << std::endl;
		program = QString("try{\n%1\n}\ncatch(e)\n{\n if(e!=='exit')\n  throw e;\n}").arg(program);
		_engine->evaluate(program,fileName);
		T << "finish evaluate " << std::endl;
		if(exception_msg)
			protocolEngineErrors(_engine);
		
		if(!nesting_lvl)
			exception_msg = true;

		if(!reset_nesting_level)
			--nesting_lvl;
		T << "make msg " << std::endl;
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

		if(ITCObject::Instance().getEvalParam(Evaluator::STOP_EVALUATE).toBool())
			_engine->abortEvaluation();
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
			QMetaObject::invokeMethod(&ITCObject::Instance(),"setDebuggerBlock", Qt::DirectConnection, Q_ARG(bool,true));
		else
			ITCObject::Instance().getAutoExecThread().savePreviousExecMode();
		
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
			/*eng->clearExceptions();
			eng->abortEvaluation();*/
			eng->evaluate("throw 'exit';");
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
	Trace T("Evaluator::getEngine");
	T << "get engine " << std::endl;
	return engine;
}

void Evaluator::setEngine(QScriptEngine* _engine, bool need_connect)
{
	Trace T("Evaluator::setEngine");
	T << "check function connects" << std::endl;
	if(need_connect)
		connectVarsToEngine(_engine);
	T << "replace engine" << std::endl;
	engine = _engine;
}

QScriptValue Evaluator::readNestingLvl(QScriptContext* ctx, QScriptEngine*eng)
{
	Trace T("Evaluator::readNestingLvl");
	T << "read nesting lvl" << std::endl;
	return ITCObject::Instance().getEvalParam(NESTING_LVL).toInt();
}


QScriptValue Evaluator::readProperty(QScriptContext* ctx, QScriptEngine*eng)
{
	try
	{
		Trace T("Evaluator::readProperty");
		T << "read prototype data" << std::endl;
		QScriptValue prot = ctx->callee().property("prototype");
		QString head = prot.property("head").toString();
		QString name = prot.property("name").toString();
		T << "check head" << std::endl;
		if(head.isEmpty())
			return QScriptValue();


		if(ITCObject::Instance().getAutoExecThread().getParam(AutoExecThread::REMOTE_ENGINE).toBool())
		{
			T << "remote property call" << std::endl;
			AutoExecThread& aet = ITCObject::Instance().getAutoExecThread();
			ITCObject::Instance().setGuiFlag(true);
			aet.setParam(AutoExecThread::LAST_IND_NAME, head);
			aet.addMode(AutoExecThread::PROPERTY);
			T << "start wait property call" << std::endl;
			while(ITCObject::Instance().getGuiFlag())
			{
				Sleep(20);
				QApplication::processEvents();
			}
			T << "finish wait property call" << std::endl;
			return instruments::QVariantToScriptValue(ITCObject::Instance().readRes(), eng);
		}
		else
		{
			T << "direct property call" << std::endl;
			QAxObject* obj = ITCObject::Instance().getAutoExecThread().getEvaluator()->srv_controller->getServerContainsDirective(head, head, true);
			T << "finish direct property call" << std::endl;
			return obj ? instruments::QVariantToScriptValue(obj->property(head.toLocal8Bit()), eng) : QScriptValue();
		}
	}
	CATCH_EXCEPTION("Evaluator::readProperty()");
	return QScriptValue();
}

QScriptValue Evaluator::writePropertyErrorCatch(QScriptContext* ctx, QScriptEngine*eng)
{
	try
	{
		Trace T("Evaluator::writePropertyErrorCatch");
		T << "Start " << std::endl;
		QScriptContextInfo sci(ctx->parentContext());
		QString msg = QString("Ошибка присвоения значения переменной %1 - только для чтения(строка: %2 символ: %3)")
						.arg(ctx->callee().property("prototype").property("name").toString())
						.arg(sci.lineNumber())
						.arg(sci.columnNumber());
		LOGSMODEL::Instance().addProtocol(msg);
	}
	CATCH_EXCEPTION("Evaluator::writePropertyErrorCatch()");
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

		QString doc_path = ITCObject::Instance().getEvalParam(DOC_PATH).toString();

		QString fname = ctx->argument(0).toString();
		QString tmp_path = doc_path.isEmpty() ? ITCObject::Instance().getEvalParam(CURRENT_PATH).toString() : doc_path;

		if(!fname.contains(":"))
			fname = QString("%1/%2").arg(tmp_path).arg(fname);
	
		QFileInfo fi(fname);
		QString str = fi.exists() ? "\r\n" : "";
		QDir file_dir = fi.absoluteDir();
		if(!file_dir.exists())
			file_dir.mkpath(file_dir.path());
		
		if(doc_path.isEmpty())
		{
			doc_path = tmp_path;
			ITCObject::Instance().setEvalParam(DOC_PATH, doc_path);
		}
	
		QFile file(fname);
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
		QStringList names_list = ctx->argument(0).toVariant().toStringList();
		Evaluator* eva = ITCObject::Instance().getAutoExecThread().getEvaluator();
		foreach(QString name, names_list)
		{
			QVariant tmp_val = eva->getVarValue(name);
			findAndSetVar(ctx, name, instruments::QVariantToScriptValue(tmp_val, eng));

			param_values += QString("%1 = %2, ").arg(name).arg(instruments::QVariantToString(tmp_val, true));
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
		Evaluator* eva = ITCObject::Instance().getAutoExecThread().getEvaluator();
		QStringList names_list = ctx->argument(0).toVariant().toStringList();
		foreach(QString name, names_list)
		{
			QScriptValue sc_val = findVar(ctx, name);
			if(sc_val.isUndefined() || !sc_val.isValid() || sc_val.isNull())
				LOGSMODEL::Instance().addProtocol(QString("Ошибка выполнения директивы ЗАПОМНИТЬ: Отсутствует переменная с именем: %1. Операция сохранения значения переменной невозможна.").arg(name));
			else
			{
				QVariant tmp_val = instruments::QScriptValueToVariant(sc_val, eng);
				eva->setVarValue(name, tmp_val);
				param_values += QString("%1 = %2,").arg(name).arg(instruments::QVariantToString(tmp_val, true));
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

		if((n < 2) || (n > 4))
		{
			LOGSMODEL::Instance().addProtocol(QString("Ошибка выполнения директивы ВЫБРАТЬ: неверное количество входных параметров(%1 вместо 2 или 4(с таймером ожидания и значением по умолчанию)").arg(n));
			return 1;  
		}        
		QString text = ctx->argument(0).toString();
		QVariantList vals = ctx->argument(1).toVariant().toList();
		int wait_time = (n > 2) ? ctx->argument(2).toInt32() : -1;
		int default_val = (n > 2) ? ctx->argument(3).toInt32() : 0;
		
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
		QMetaObject::invokeMethod(&ITCObject::Instance(), "chooseValue", Qt::QueuedConnection, Q_ARG(QString, text), Q_ARG(QStringList, str_vals), Q_ARG(int, wait_time), Q_ARG(int, default_val));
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
		Trace T("Evaluator::evaluateDirective");
		T << "check name " << std::endl;
		QString program = ITCObject::Instance().readExecStr();
		T << "start evaluate directive" << std::endl;
		dial_engine->evaluate(program);
		T << "finish evaluate directive" << std::endl;
		if(dial_engine->hasUncaughtException())
		{
			T << "evaluate directive error" << std::endl;
			QScriptValue exp = dial_engine->uncaughtException();
			LOGSMODEL::Instance().addProtocol(QString("Ошибка при выполнении оператора: %1 - %2")
				.arg(program)
				.arg(exp.property(QLatin1String("message")).toString()));
		}
		mutex.lock();																			
		if(directiveSignal)
			QMetaObject::invokeMethod(&ITCObject::Instance(), "execFinishDM");
		mutex.unlock();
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
	fs_map.insert("ПОДКЛ_К_ИБЭП",Evaluator::connectIBEP);
	fs_map.insert("СОСТОЯНИЕ_ИБЭП",Evaluator::GetStateIBEP);
	fs_map.insert("ИНФОРМАЦИЯ_ИБЭП",Evaluator::GetIBEPInfo);
	fs_map.insert("УСТАНОВКА_НАПР_ИБЭП",Evaluator::SetU);
	fs_map.insert("ПОДКЛ_КОММУТ_БС",Evaluator::SetCommBS);
	fs_map.insert("ПОДКЛ_НЕКОММУТ_БС",Evaluator::SetNoCommBS);
	fs_map.insert("ПЕРИОД_ТОКА_УТЕЧКИ",Evaluator::SetTimeCntrIut);
	fs_map.insert("ВКЛ_КОНТРОЛЬ_ТОКА_УТЕЧКИ",Evaluator::SetCntrIut);
	fs_map.insert("ОТКЛ_КОНТРОЛЬ_ТОКА_УТЕЧКИ",Evaluator::ResetCntrIut);
	fs_map.insert("ОТКЛ_КОММУТ_БС",Evaluator::ResetCommBS);
	fs_map.insert("ОТКЛ_НЕКОММУТ_БС",Evaluator::ResetNoCommBS);
	fs_map.insert("ОТКЛ_ИБЭП",Evaluator::disconnectIBEP);
	fs_map.insert("ОТКЛ_ЦВК",Evaluator::connectCVK);
	fs_map.insert("ПОДКЛ_ЦВК",Evaluator::disconnectCVK);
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
	Trace T("Evaluator::getParam");
	T << "get param " << param << std::endl;
	switch(param)
	{
		case DEBUG :			return debug;
		case NESTING_LVL :		return nesting_lvl;
		case CURRENT_PATH :		return curPath;
		case DIRECTIVE_SIGNAL : return directiveSignal;
		case FROM_ALTERNATIVE : return from_alternative;
		case STOP_EVALUATE	:	return stopped;
		case NPK_ERROR :        return npk_err;
		case DOC_PATH :			return document_path;
		default :				return QVariant();
	}
}

void Evaluator::setParam(Evaluator::PARAMS param, QVariant val)
{
	
	Trace T("Evaluator::setParam");
	T << "set param " << (int)param << " " << instruments::QVariantToString(val, false).toStdString() << std::endl;
	switch(param)
	{
		case DEBUG :			debug = val.toBool();			 break;
		case NESTING_LVL :		nesting_lvl = val.toBool();		 break;
		case CURRENT_PATH :		curPath = val.toString();		 break;
		case DIRECTIVE_SIGNAL : directiveSignal = val.toBool();  break;
		case FROM_ALTERNATIVE : from_alternative = val.toBool(); break;
		case STOP_EVALUATE :	stopped = val.toBool();			 break;
		case NPK_ERROR :        npk_err = val.toList();			 break;
		case DOC_PATH :			document_path = val.toString();	 break;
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
		Trace T("Evaluator::abortAll");
		T << "check is alternative" << std::endl;
		if(from_alternative)
			ITCObject::Instance().getAutoExecThread().stopEvaluateAlt();//Функция потока
		T << "check engine is alive" << std::endl;
		if(engine)
			stopEvaluate();
		T << "abort" << std::endl;
		dial_engine->abortEvaluation();
		dial_engine->clearExceptions();
	}
	CATCH_EXCEPTION("Evaluator::abortAll()");
}

void Evaluator::npkError(int code, QString msg)
{
	mutex.lock();
	npk_err = QVariantList() << true << msg << false;
	if(ITCObject::Instance().getCurrentThreadMode() == ExecParams::DM)
		directiveSignal = false;
	mutex.unlock();

	typedef DataStructure DS;
	int btns = DS::RESUME_BTN | DS::STOP_BTN;

	AutoExecThread& aet = ITCObject::Instance().getAutoExecThread();
	if(!debug && (ITCObject::Instance().getCurrentThreadMode() == ExecParams::DM))
	{
		aet.setParam(AutoExecThread::SERVER_ERROR, true);
		QMetaObject::invokeMethod(&ITCObject::Instance(), "serverError", Qt::QueuedConnection, Q_ARG(QString, msg), Q_ARG(int, btns));
		while(aet.getParam(AutoExecThread::SERVER_ERROR).toBool())
		{
			WaitForSingleObject(ITCObject::Instance().npkWaitUser, INFINITE);
			ResetEvent(ITCObject::Instance().npkWaitUser);
			switch(aet.getParam(AutoExecThread::ALTERNATIVE).toInt())
			{
				case AutoExecThread::RESUME :
				{
					aet.setParam(AutoExecThread::SERVER_ERROR, false);
					if(ITCObject::Instance().getCurrentThreadMode() == ExecParams::DM)
						QMetaObject::invokeMethod(&ITCObject::Instance(), "execFinishDM");
				}
				break;
				case AutoExecThread::STOP : 
				{	
					LOGSMODEL::Instance().addProtocol("Прекращение выполнения текущего процесса и всех вызвавших его процессов");
					aet.setParam(AutoExecThread::SERVER_ERROR, false);
					if(ITCObject::Instance().getCurrentThreadMode() == ExecParams::DM)
						QMetaObject::invokeMethod(&ITCObject::Instance().getAutoExecThread(), "stopDialogExec");
				}
				break;
			}
		}
	}
	else
	{
		btns |= DS::DIALOG_BTN;
		/*if(!engine && !engine->isEvaluating()) 
			engine->evaluate(QString("ALT(\"%1\", %2)").arg(msg).arg(btns));
		else*/
		if(!engine || !engine->isEvaluating())
			dial_engine->evaluate(QString("ALT(\"%1\", %2)").arg(msg).arg(btns));
	}
	
}

QScriptValue Evaluator::connectIBEP(QScriptContext* ctx, QScriptEngine* eng)
{
	int res = 1;
	LOGSMODEL::Instance().addProtocol("Выполняется оператор ПОДКЛ_К_ИБЭП()");
	try
	{
		QString mca_dll_path = QCoreApplication::applicationDirPath() + "/MCAPUOP.dll";
		HMODULE mca_tmp = LoadLibrary(mca_dll_path.toStdWString().c_str());
		LOGSMODEL::Instance().addProtocol("Установка сетевого соединения с ИБЭП");
		typedef DWORD (_stdcall*conIBep)();
		conIBep con_ibep = (conIBep)GetProcAddress(mca_tmp, "ConnectIBEP");
		if(con_ibep != NULL)
			res = con_ibep();
		else
			LOGSMODEL::Instance().addProtocol("Ошибка установки сетевого соединения с ИБЭП: нулевой указатель на функцию подключения из библиотеки");
	}
	CATCH_EXCEPTION("Evaluator::connectIBEP()");
	instruments::makeProtocolMessage(QString("%1 ПОДКЛ_К_ИБЭП()").arg(ITCObject::Instance().getServerTime(true)), res);
	return res;
}

QScriptValue Evaluator::SetNoCommBS(QScriptContext* ctx, QScriptEngine* eng)
{
	int res = 1;
	LOGSMODEL::Instance().addProtocol("Выполняется оператор ПОДКЛ_КОММУТ_БС()");
	try
	{
		LOGSMODEL::Instance().addProtocol("Подключение некоммутируемой БС");
		typedef DWORD (_stdcall*setNoCom)();
		setNoCom setNoComNs = (setNoCom)GetProcAddress(ITCObject::Instance().getMCALIB(), "SetNoCommNS");
		if(setNoComNs != NULL)
			res = setNoComNs();
		else
			LOGSMODEL::Instance().addProtocol("Ошибка подключения некоммутируемой БС: нулевой указатель на функцию подключения из библиотеки");
	}
	CATCH_EXCEPTION("Evaluator::SetNoCommBS()");
	instruments::makeProtocolMessage(QString("%1 ПОДКЛ_НЕКОММУТ_БС()").arg(ITCObject::Instance().getServerTime(true)), res);
	return res;
}	

QScriptValue Evaluator::SetCommBS(QScriptContext* ctx, QScriptEngine* eng)
{
	int res = 1;
	LOGSMODEL::Instance().addProtocol("Выполняется оператор ПОДКЛ_КОММУТ_БС()");
	try
	{
		LOGSMODEL::Instance().addProtocol("Подключение некоммутируемой БС");
		typedef DWORD (_stdcall*setCombs)();
		setCombs setComBS = (setCombs)GetProcAddress(ITCObject::Instance().getMCALIB(), "SetCommBS");
		if(setComBS != NULL)
			res = setComBS();
		else
			LOGSMODEL::Instance().addProtocol("Ошибка подключения коммутируемой БС: нулевой указатель на функцию подключения из библиотеки");
	}
	CATCH_EXCEPTION("Evaluator::ResetCommBS()");
	instruments::makeProtocolMessage(QString("%1 ПОДКЛ_КОММУТ_БС()").arg(ITCObject::Instance().getServerTime(true)), res);
	return res;
}

QScriptValue Evaluator::ResetCommBS(QScriptContext* ctx, QScriptEngine* eng)
{
	int res = 1;
	LOGSMODEL::Instance().addProtocol("Выполняется оператор ОТКЛ_НЕКОММУТ_БС()");
	try
	{
		LOGSMODEL::Instance().addProtocol("Отключение коммутируемой БС");
		typedef DWORD (_stdcall*resetCom)();
		resetCom reset_com_bs = (resetCom)GetProcAddress(ITCObject::Instance().getMCALIB(), "ResetCommBS");
		if(reset_com_bs != NULL)
			res = reset_com_bs();
		else
			LOGSMODEL::Instance().addProtocol("Ошибка отключения некоммутируемой БС: нулевой указатель на функцию подключения из библиотеки");
	}
	CATCH_EXCEPTION("Evaluator::ResetCommBS()");
	instruments::makeProtocolMessage(QString("%1 ОТКЛ_КОММУТ_БС()").arg(ITCObject::Instance().getServerTime(true)), res);
	return res;
}

QScriptValue Evaluator::ResetNoCommBS(QScriptContext* ctx, QScriptEngine* eng)
{
	int res = 1;
	LOGSMODEL::Instance().addProtocol("Выполняется оператор ОТКЛ_НЕКОММУТ_БС()");
	try
	{
		LOGSMODEL::Instance().addProtocol("Отключение некоммутируемой БС");
		typedef DWORD (_stdcall*resetNoCom)();
		resetNoCom reset_no_com_bs = (resetNoCom)GetProcAddress(ITCObject::Instance().getMCALIB(), "ResetNoCommBS");
		if(reset_no_com_bs != NULL)
			res = reset_no_com_bs();
		else
			LOGSMODEL::Instance().addProtocol("Ошибка отключения некоммутируемой БС: нулевой указатель на функцию подключения из библиотеки");
	}
	CATCH_EXCEPTION("Evaluator::ResetNoCommBS()");
	instruments::makeProtocolMessage(QString("%1 ОТКЛ_НЕКОММУТ_БС()").arg(ITCObject::Instance().getServerTime(true)), res);
	return res;
}

QScriptValue Evaluator::disconnectIBEP(QScriptContext* ctx, QScriptEngine* eng)
{
	int res = 1;
	LOGSMODEL::Instance().addProtocol("Выполняется оператор ОТКЛ_ИБЭП()");
	try
	{
		LOGSMODEL::Instance().addProtocol("Разрыв сетевого соединения с ИБЭП");
		typedef DWORD (_stdcall*discIbep)();
		discIbep disc_ibep = (discIbep)GetProcAddress(ITCObject::Instance().getMCALIB(), "DisconnectIBEP");
		if(disc_ibep != NULL)
			res = disc_ibep();
		else
			LOGSMODEL::Instance().addProtocol("Ошибка разрыва сетевого соединения с ИБЭП: нулевой указатель на функцию подключения из библиотеки");
	}
	CATCH_EXCEPTION("Evaluator::disconnectIBEP()");
	instruments::makeProtocolMessage(QString("%1 ОТКЛ_ИБЭП()").arg(ITCObject::Instance().getServerTime(true)), res);
	return res;
}

QScriptValue Evaluator::SetCntrIut(QScriptContext* ctx, QScriptEngine* eng)
{
	int res = 1;
	LOGSMODEL::Instance().addProtocol("Выполняется оператор ВКЛ_КОНТРОЛЬ_ТОКА_УТЕЧКИ()");
	try
	{
		LOGSMODEL::Instance().addProtocol("Начало контроля тока утечки");
		typedef DWORD (_stdcall*setCntrI)();
		setCntrI set_cntr_i = (setCntrI)GetProcAddress(ITCObject::Instance().getMCALIB(), "SetCntrIut");
		if(set_cntr_i != NULL)
			res = set_cntr_i();
		else
			LOGSMODEL::Instance().addProtocol("Ошибка начала контроля тока утечки: нулевой указатель на функцию подключения из библиотеки");
	}
	CATCH_EXCEPTION("Evaluator::SetCntrIut()");
	instruments::makeProtocolMessage(QString("%1 ВКЛ_КОНТРОЛЬ_ТОКА_УТЕЧКИ()").arg(ITCObject::Instance().getServerTime(true)), res);
	return res;
}
QScriptValue Evaluator::ResetCntrIut(QScriptContext* ctx, QScriptEngine* eng)
{
	int res = 1;
	LOGSMODEL::Instance().addProtocol("Выполняется оператор ОТКЛ_КОНТРОЛЬ_ТОКА_УТЕЧКИ()");
	try
	{
		LOGSMODEL::Instance().addProtocol("Прекращение контроля тока утечки");
		typedef DWORD (_stdcall*resetCntrI)();
		resetCntrI reset_cntr_i = (resetCntrI)GetProcAddress(ITCObject::Instance().getMCALIB(), "ResetCntrIut");
		if(reset_cntr_i != NULL)
			res = reset_cntr_i();
		else
			LOGSMODEL::Instance().addProtocol("Ошибка прекращения контроля тока утечки: нулевой указатель на функцию подключения из библиотеки");
	}
	CATCH_EXCEPTION("Evaluator::ResetCntrIut()");
	instruments::makeProtocolMessage(QString("%1 ОТКЛ_КОНТРОЛЬ_ТОКА_УТЕЧКИ()").arg(ITCObject::Instance().getServerTime(true)), res);
	return res;
}
QScriptValue Evaluator::SetTimeCntrIut(QScriptContext* ctx, QScriptEngine* eng)
{
	int res = 1;
	int time = -1;
	try
	{
		short n = ctx->argumentCount();
	
		if(n!=1)
		{
			errorToProtocol(n, 1, "ПЕРИОД_ТОКА_УТЕЧКИ");
			return 1;
		}        

		time = ctx->argument(0).toInt32();
		LOGSMODEL::Instance().addProtocol(QString("Выполняется оператор ПЕРИОД_ТОКА_УТЕЧКИ()").arg(time));
		LOGSMODEL::Instance().addProtocol("Установка периода контроля тока утечки");
		typedef DWORD (_stdcall*setCntrITime)(DWORD);
		setCntrITime set_cntr_i_time = (setCntrITime)GetProcAddress(ITCObject::Instance().getMCALIB(), "SetTimeCntrIut");
		if(set_cntr_i_time != NULL)
			res = set_cntr_i_time(time);
		else
			LOGSMODEL::Instance().addProtocol("Ошибка установки периода контроля тока утечки: нулевой указатель на функцию подключения из библиотеки");
	}
	CATCH_EXCEPTION("Evaluator::SetU()");
	instruments::makeProtocolMessage(QString("%1 ПЕРИОД_ТОКА_УТЕЧКИ(%2)").arg(ITCObject::Instance().getServerTime(true)).arg(time), res);
	return res;
}

QScriptValue Evaluator::SetU(QScriptContext* ctx, QScriptEngine* eng)
{
	int res = 1;

	try
	{
		short n = ctx->argumentCount();
	
		if(n!=1)
		{
			errorToProtocol(n, 1, "УСТАНОВКА_НАПР_ИБЭП");
			return 1;
		}  
		float u = ctx->argument(0).toNumber();
		LOGSMODEL::Instance().addProtocol(QString("Выполняется оператор УСТАНОВКА_НАПР_ИБЭП(%1)").arg(u));
		typedef DWORD (_stdcall*setU)(float);
		setU set_u = (setU)GetProcAddress(ITCObject::Instance().getMCALIB(), "SetU");
		if(set_u != NULL)
			res = set_u(u);
		else
			LOGSMODEL::Instance().addProtocol("Ошибка установки напряжения: нулевой указатель на функцию подключения из библиотеки");
		instruments::makeProtocolMessage(QString("%1 УСТАНОВКА_НАПР_ИБЭП(%2)").arg(ITCObject::Instance().getServerTime(true)).arg(u), res);
	}
	CATCH_EXCEPTION("Evaluator::SetU()");
	return res;
}

QScriptValue Evaluator::GetIBEPInfo(QScriptContext* ctx, QScriptEngine* eng)
{
	int res = 1;
	LOGSMODEL::Instance().addProtocol("Выполняется оператор ИНФОРМАЦИЯ_ИБЭП()");
	try
	{
		short n = ctx->argumentCount();
	
		if(n!=1)
		{
			errorToProtocol(n, 1, "ИНФОРМАЦИЯ_ИБЭП");
			return 1;
		}

		LOGSMODEL::Instance().addProtocol("Получение информации о параметрах ИБЭП");
		typedef DWORD (_stdcall*getIbepInf)(pIBEPINFO);
		getIbepInf get_ibep_inf = (getIbepInf)GetProcAddress(ITCObject::Instance().getMCALIB(), "GetIBEPInfo");
		IBEPINFO  info;
		if(get_ibep_inf != NULL)
		{
			res = get_ibep_inf(&info);
			LOGSMODEL::Instance().addProtocol(QString("Информация ИБЭП: \n\tсила тока %1, \
							\n\tнапряжение питания %2,\
							\n\tмощность %3,\
							\n\tсопротивление изоляции по минусовой шине %4,\
							\n\tсопротивление изоляции по плюсовой шине %5")
							.arg(info.I).arg(info.U).arg(info.P).arg(info.Rmin).arg(info.Rplus));

			QScriptValue val;
			val = eng->newObject();
			val.setProperty("U",info.U);
			val.setProperty("I",info.I);
			val.setProperty("P", info.P);
			val.setProperty("Rmin", int(info.Rmin));
			val.setProperty("Rplus", int(info.Rplus));
			findAndSetVar(ctx, ctx->argument(0).toString(), val);
		}
		else
			LOGSMODEL::Instance().addProtocol("Ошибка получения информации о параметрах ИБЭП: нулевой указатель на функцию подключения из библиотеки");
	}
	CATCH_EXCEPTION("Evaluator::GetIBEPInfo()");
	instruments::makeProtocolMessage(QString("%1 ИНФОРМАЦИЯ_ИБЭП("")").arg(ITCObject::Instance().getServerTime(true)), res);
	return res;
}

QScriptValue Evaluator::GetStateIBEP(QScriptContext* ctx, QScriptEngine* eng)
{
	int res = 1;
	LOGSMODEL::Instance().addProtocol("Выполняется оператор СОСТОЯНИЕ_ИБЭП()");
	try
	{
		short n = ctx->argumentCount();
	
		if(n!=1)
		{
			errorToProtocol(n, 1, "СОСТОЯНИЕ_ИБЭП");
			return 1;
		}

		LOGSMODEL::Instance().addProtocol("Получение информации о текущем состоянии ИБЭП");
		typedef DWORD (_stdcall*getIbepSt)(pIBEPSTATE);
		getIbepSt get_ibep_st = (getIbepSt)GetProcAddress(ITCObject::Instance().getMCALIB(), "GetIBEPInfo");
		IBEPSTATE state;
		if(get_ibep_st != NULL)
		{
			res = get_ibep_st(&state);
			LOGSMODEL::Instance().addProtocol(QString("Состояние ИБЭП: \n\tпризнак установки сетевого соединения с ИБЭП %1, \
								\n\tпризнак подключение коммутируемой БС %2,\
								\n\tпризнак подключение некоммутируемой БС %3,\
								\n\tпризнак подключение контроля тока утечки %4")
								.arg(state.ConnIBEP).arg(state.CommBC).arg(state.NoCommBC).arg(state.CntrIUt));
			QScriptValue val;
			val = eng->newObject();
			val.setProperty("ConnIBEP",state.ConnIBEP);
			val.setProperty("CommBC",state.CommBC);
			val.setProperty("NoCommBC", state.NoCommBC);
			val.setProperty("CntrIUt", state.CntrIUt);
			findAndSetVar(ctx, ctx->argument(0).toString(), val);
		}
		else
			LOGSMODEL::Instance().addProtocol("Ошибка получения информации о текущем состоянии ИБЭП: нулевой указатель на функцию подключения из библиотеки");
	}
	CATCH_EXCEPTION("Evaluator::GetStateIBEP()");
	instruments::makeProtocolMessage(QString("%1 СОСТОЯНИЕ_ИБЭП("")").arg(ITCObject::Instance().getServerTime(true)), res);
	return res;
}

QScriptValue Evaluator::connectCVK(QScriptContext* ctx, QScriptEngine* eng)
{
	int res = 1;
	LOGSMODEL::Instance().addProtocol("Выполняется оператор ПОДКЛ_ЦВК()");
	try
	{
		const ClientOptions* cl_op = ITCObject::Instance().getOptions();
		LOGSMODEL::Instance().addProtocol("Подключение к ЦВК");
		typedef DWORD (*MCAConnect)(char*, WORD);
		MCAConnect mca_connect = (MCAConnect)GetProcAddress(ITCObject::Instance().getMCALIB(), "Connect");
		if(mca_connect != NULL)
			res = mca_connect(cl_op->get(ClientOptions::MCA_CVK_IP).toString().toLocal8Bit().data(), short(cl_op->get(ClientOptions::MCA_CVK_PORT).toUInt()));
		else
			LOGSMODEL::Instance().addProtocol("Ошибка подключения к ЦВК: нулевой указатель на функцию подключения из библиотеки");
	}
	CATCH_EXCEPTION("Evaluator::connectCVK()");
	instruments::makeProtocolMessage(QString("%1 ПОДКЛ_ЦВК()").arg(ITCObject::Instance().getServerTime(true)), res);
	return res;
}

QScriptValue Evaluator::disconnectCVK(QScriptContext* ctx, QScriptEngine* eng)
{
	int res = 1;
	try
	{
		LOGSMODEL::Instance().addProtocol("Разрыв сетевого соединения с ЦВК");
		typedef DWORD (*MCADisconnect)();
		MCADisconnect mca_disconnect = (MCADisconnect)GetProcAddress(ITCObject::Instance().getMCALIB(), "Disconnect");
		if(mca_disconnect != NULL)
			res = mca_disconnect();
		else
			LOGSMODEL::Instance().addProtocol("Ошибка разрыва сетевого соединения с ЦВК: нулевой указатель на функцию подключения из библиотеки");
		instruments::makeProtocolMessage(QString("%1 ОТКЛ_ЦВК()").arg(ITCObject::Instance().getServerTime(true)), res);
	}
	CATCH_EXCEPTION("Evaluator::disconnectCVK()");
	return res;
}
