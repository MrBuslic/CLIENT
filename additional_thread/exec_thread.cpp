#include "exec_thread.h"
#include "itc_object.h"
#include "../common_functions/instruments.h"
#include "../xmlreader/myxmlreader.h"
#include <QScriptContextInfo>
#include <algorithm>

Evaluator* AutoExecThread::getEvaluator()
{
	return atev;
}

AutoExecThread::AutoExecThread(QObject* parent) : QThread(parent), 
	cur_alt(RESUME), execute(true),  mode_before_dialog(ExecParams::AM), 
	server_error(false), remote_engine(false), atev(NULL), last_ind_name("")
	
{}

AutoExecThread::~AutoExecThread()
{
}

QVariant AutoExecThread::getParam(exec_params param)
{
	//Trace T("AutoExecThread::getParam");
	//T << "Start with " << param << std::endl;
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
	//Trace T("AutoExecThread::setParam");
	//T << "Start with " << QString::number(param).toStdString() << " " << instruments::QVariantToString(val, false).toStdString() << std::endl;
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
	::CoInitialize(0);
	try
	{
		atev = new Evaluator(op);
		int event_loop_time_delay = op->get(ClientOptions::SYS_EVENT_LOOP_DEL).toInt();

		while(execute)
		{
			
			/*Переключение режимов работы: 
			 * 1) Ожидание сигналов от сервера
			 * 2) Подключение к серверу
			 * 3) Тестирование модулей
			 * 4) Установка зависимости модулей на сервере
			 * 5) Запрос списка модулей с сервера
			 * 6) Запуск повторного тестирования оборудования из панели управления + запрет на любые действия до окончания 
			 * 7) Нормальный - исполнение директивы
			 */
			bool event_loop_flag = true;
			cur_mode = EVENT_LOOP;
			do
			{
				Sleep(event_loop_time_delay);
				QGuiApplication::processEvents(QEventLoop::EventLoopExec);
				
				mutex.lock();
				event_loop_flag = exec_queue.isEmpty();
				mutex.unlock();

			}while(event_loop_flag && execute);

			
			if(exec_queue.isEmpty())//Если вышел из ожидания  сигналов и очередь пуста значит требуется завершить поток
				break;

			cur_mode = exec_queue.takeFirst();

			switch(cur_mode)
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
				case RECONFIG_MODULES :	atev->srv_controller->reconfig_modules(); break;
				case QUERY_MODULES_STATUS : atev->srv_controller->query_modules_status(); break;
				case UPDATE_MODULES_LIST :  atev->srv_controller->update_modules_list(); break;
				case PROPERTY :
				{
					if(last_ind_name.isEmpty())
						ITCObject::Instance().writeRes(QVariant());
					else
					{
						int srv_num = 0;
						QVariant ret_val;
						if(LOGSMODEL::Instance().monitorContains(last_ind_name, true))
							ret_val = ITCObject::Instance().monitorExec(last_ind_name);
						else
						{
							RPC_SLOT_Object* obj = atev->srv_controller->getServerContainsDirective(last_ind_name,
																		last_ind_name, srv_num, true);
							ret_val = obj ? obj->dynamic_call(last_ind_name, QVariantList()) : QVariant();
						}
						ITCObject::Instance().writeRes(ret_val);
						last_ind_name.clear();
					}
					ITCObject::Instance().setPropertyFlag(false);
					break;
				}
				//Неизвестный режим
				default:
				{
					LOGSMODEL::Instance().addProtocol("Неизвестный режим работы");
					QMessageBox::critical(0, "Ошибка", "Неизвестный режим работы");
				}
			}//end switch

		}//end while
		if(atev)
			delete atev;
		emit finished({});
	}
	catch(...)
	{
		LOGSMODEL::Instance().addProtocol("Отладочная информация: неизвестное исключение в "\
													"AutoExecThread::run()");
	}
	::CoUninitialize();
};

void AutoExecThread::addMode(exe_mode md)
{
	QMutexLocker locker(&mutex);
	exec_queue.push_back(md);
}

int AutoExecThread::getCurrentMode()
{
	return cur_mode;
}

void AutoExecThread::toDM()
{
	try
	{
		savePreviousExecMode();
		cur_alt = MOVE_TO_DM;
		ITCObject::Instance().userReady();
	}
	catch(...)
	{
		LOGSMODEL::Instance().addProtocol("Отладочная информация: неизвестное исключение в "\
													"AutoExecThread::toDM()");
	}
}

void AutoExecThread::toAM()
{
	try
	{
		instruments::changeModeMsg((mode_before_dialog == ExecParams::ED) ? "Переход в редактор" 
									: "Переход в автоматический режим");
		ITCObject::Instance().setEvalParam(Evaluator::DIRECTIVE_SIGNAL, false);
		ITCObject::Instance().setCurrentThreadMode(mode_before_dialog);
		QMetaObject::invokeMethod(&ITCObject::Instance(),"changemode", Qt::DirectConnection, 
																	Q_ARG(int, mode_before_dialog));
		/*if(atev->getParam(Evaluator::DEBUG).toBool())
		{
			//T << "unblock debugger " << std::endl;*/
			QMetaObject::invokeMethod(&ITCObject::Instance(),"setDebuggerBlock", Qt::QueuedConnection, 
																				Q_ARG(bool, false));
			ITCObject::Instance().userReady();
		/*}
		else
			SetEvent(ITCObject::Instance().autoThreadExec);*/

		typedef DataStructure DS;
		if(server_error)
		{
			QString str_lc = QString("%1(%2)").arg(last_com.value("name").toString())
												.arg(last_com.value("show_values").toString());

			QMetaObject::invokeMethod(&ITCObject::Instance(), "serverError", Qt::QueuedConnection, 
												Q_ARG(QString, "Возврат из диалога. Оператор: " + str_lc), 
												Q_ARG(int, DS::RESUME_BTN | DS::STOP_BTN | DS::DIALOG_BTN));
		}
	}
	catch(...)
	{
		LOGSMODEL::Instance().addProtocol("Отладочная информация: неизвестное исключение в "\
													"AutoExecThread::toAM()");
	}
}

void AutoExecThread::stopThread()
{
	quit();
	if(isRunning())
		wait(5000);
}

void AutoExecThread::savePreviousExecMode()
{
	mode_before_dialog = ITCObject::Instance().getCurrentThreadMode();
}

void AutoExecThread::resume()
{
	cur_alt = RESUME;
	ITCObject::Instance().userReady();
}

void AutoExecThread::restartLC()
{
	cur_alt = RESTART;
	ITCObject::Instance().userReady();
}


void Evaluator::updateCommands()
{
	com_list = XMLReader::Instance().getCommands();
	connectVarsToEngine(dial_engine);
}

Evaluator::Evaluator(const ClientOptions* options, QObject* parent) : QObject(parent),
	debug(false), op(options), exception_msg(true), nesting_lvl(0), directiveSignal(true),
	from_alternative(false), stopped(false), document_path(""), dial_engine(NULL), engine(NULL), curPath("")
{
	srv_controller = new ServerController(op);
	connect(srv_controller, SIGNAL(NPKError(int, QString)), this, SLOT(npkError(int, QString)));

	setServiceDirectives();
	readIndicators();
	com_list = XMLReader::Instance().getCommands();
	vars_settings = std::shared_ptr<QSettings>(new QSettings(QCoreApplication::applicationDirPath()+
												"/values.vars",QSettings::IniFormat));
	
	engine = new QScriptEngine();
	dial_engine = new QScriptEngine;
	CmdAgent* cmd_agent = new CmdAgent(dial_engine);
	dial_engine->setAgent(cmd_agent);
	connectVarsToEngine(dial_engine);

	time_map.insert("мс",	1);
	time_map.insert("с",	1000);
	time_map.insert("мин",	60000);
	time_map.insert("час",	1440000);
}

Evaluator::~Evaluator()
{
	delete srv_controller;
	delete dial_engine;
	if(engine)
		delete engine;
}

void Evaluator::evaluate()
{
	try
	{
		if(ITCObject::Instance().getCurrentThreadMode() == ExecParams::DM)
			evaluateDirective();
		else
		{
			if(curPath != QFileInfo(ITCObject::Instance().getExeFileName()).canonicalPath())
			{
				QScriptEngine local_engine;

				CmdAgent agent(&local_engine);
				
				local_engine.setAgent(&agent);
				if(!debug) 
				{
					if(engine)
						delete engine;

					setEngine(&local_engine);
				}
				stopped = false;
				evaluateFile(ITCObject::Instance().getExeFileName(), engine, true);

				(ITCObject::Instance().getCurrentThreadMode() == ExecParams::AM) ? emit execFinishAM(stopped) 
																				 : emit finishEditorExec();

				if(!debug)
					local_engine.abortEvaluation();
				else
					engine->abortEvaluation();
			}
		}
	}
	catch(...)
	{
		LOGSMODEL::Instance().addProtocol("Отладочная информация: неизвестное исключение в "\
													"Evaluator::evaluate()");
	}
	engine = NULL;
	document_path.clear();
	bool isDebug = ITCObject::Instance().getEvalParam(Evaluator::DEBUG).toBool();
	
	if (isDebug)
	{
		if (nesting_lvl == 0)
			curPath.clear();
	}
	else
		curPath.clear();
	stopped = false;
}

void Evaluator::disableExceptionMsg()
{
	exception_msg = false;
}


void AutoExecThread::stopEvaluateAlt()
{
	try
	{
		cur_alt = STOP;
		if(!ITCObject::Instance().getEvalParam(Evaluator::DEBUG).toBool() && 
			(ITCObject::Instance().getCurrentThreadMode() == ExecParams::DM))
		{
			SetEvent(ITCObject::Instance().npkWaitUser);
		}
		else
			ITCObject::Instance().userReady();
	}
	catch(...)
	{
		LOGSMODEL::Instance().addProtocol("Отладочная информация: неизвестное исключение в "\
													"AutoExecThread::stopEvaluateAlt()");
	}
}

void Evaluator::stopEvaluate()
{
	try
	{
		stopped = true;
		if(!engine)
			return;

		engine->clearExceptions();
		if(engine->isEvaluating())
			engine->abortEvaluation();
	}
	catch(...)
	{
		LOGSMODEL::Instance().addProtocol("Отладочная информация: неизвестное исключение в "\
													"Evaluator::stopEvaluate()");
	}
}



QVariant Evaluator::createEmptyVal(QString val_type, QVariant def_val)
{
	if(!val_type.contains("&") && !def_val.isNull())
		return def_val;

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
		return execFunctionInternal(ctx, eng);
	}
	catch(...)
	{
		LOGSMODEL::Instance().addProtocol("Отладочная информация: неизвестное исключение в "\
			"Evaluator::execFunction()");
		LOGSMODEL::Instance().addProtocol("Повторная попытка выполнения");
		try
		{
			return execFunctionInternal(ctx, eng);
		}
		catch(...)
		{
			LOGSMODEL::Instance().addProtocol("Отладочная информация: повторное неизвестное исключение в "\
				"Evaluator::execFunction()");
			return 1;
		}
	}
}
QScriptValue Evaluator::execFunctionInternal(QScriptContext* ctx, QScriptEngine*eng)
{    
	AutoExecThread& aet = ITCObject::Instance().getAutoExecThread();

	bool rem_eng = aet.getParam(AutoExecThread::REMOTE_ENGINE).toBool();

	//Trace T("Evaluator::execFunction");
	if(ITCObject::Instance().getEvalParam(Evaluator::STOP_EVALUATE).toBool())
	{
		eng->abortEvaluation();
		return 1;
	}
	//T << "Start with " << QString(ctx->toString()).toStdString() << std::endl;
	QScriptValue params = ctx->callee().property("prototype");
	QString name = params.property("name").toString();
	QString head = params.property("head").toString();
	int par_count = params.property("par_count").toInt32();
	int min_par = params.property("min_par").toInt32();
	QVariantList ret_par_indexes = params.property("ret_params").toVariant().toList();
	QScriptValue par_types = params.property("par_types");
	QScriptValue def_val_map = params.property("default_map");
	//T << "start read arguments " << std::endl;
	int script_params_count = ctx->argumentCount(), params_count = 0;
	//T << "input arguments count " << script_params_count << std::endl;
	QVariantList values;
	QStringList show_values;
	//Чтение аргументов функции
	////////////////////////////////////////////////////////////////////////
	//T << "build arguments " << std::endl;
	for(int i = 0, end = par_count; i <end; ++i)
	{
		QString par_type = par_types.property(i).toString();
		if(i >= script_params_count)
		{
			QScriptValue d_val = def_val_map.property(i);
			if(!ret_par_indexes.contains(i) && !d_val.isValid() && 
				(ExecParams::DM  != ITCObject::Instance().getCurrentThreadMode()))
				break;

			QVariant tmp_def_val = instruments::QScriptValueToVariant(def_val_map.property(i), eng);
			values << Evaluator::createEmptyVal(par_type, tmp_def_val);
			if(d_val.isValid())
				show_values << instruments::QVariantToString(tmp_def_val, 
											(par_type.contains("int") ||  par_type.contains("List"))
										);
			++params_count;
		}
		else
		{
			QVariant val = ctx->argument(i).toVariant();
			if((ExecParams::DM  != ITCObject::Instance().getCurrentThreadMode()) 
				&& ret_par_indexes.contains(i))
			{
				QScriptValue val_from_script = aet.getEvaluator()->findVar(ctx, val.toString());
				if(!val_from_script.isNull())
				{
					values << instruments::QScriptValueToVariant(val_from_script, eng);
					show_values << instruments::QVariantToString(values.last(), 
										(par_type.contains("int") ||  par_type.contains("List"))
									);
					++params_count;
					continue;
				}
			}
				
			values << (ret_par_indexes.contains(i) ? createEmptyVal(par_type, 
								instruments::QScriptValueToVariant(def_val_map.property(i), eng)) 
							: val);

			show_values << instruments::QVariantToString(val, 
								(par_type.contains("int") ||  par_type.contains("List"))
							);//, par_type.contains("int"));

			++params_count;
		}
	}
	//T << "check arguments count" << std::endl;
	if((params_count > par_count) || (params_count < min_par))
	{
		errorToProtocol(params_count, min_par, name);
		ITCObject::Instance().writeRes(1);
		return 1;
	}

	QString showValuesStr = show_values.join(",");
	if(rem_eng)
	{
		//T << "remote exec" << std::endl;
		aet.setParam(AutoExecThread::REMOTE_ENGINE, false);
			
		ExecParams::threadMode mode_before = ITCObject::Instance().getCurrentThreadMode();
		//ITCObject::Instance().getAutoExecThread().savePreviousExecMode();
		ITCObject::Instance().setGuiFlag(true);
		ITCObject::Instance().evalProgram(QString("%1(%2);\n").arg(name).arg(showValuesStr));
		//T << "start wait exec in another thread" << std::endl;
		while(ITCObject::Instance().getGuiFlag())
		{
			Sleep(20);
			QGuiApplication::processEvents();
			if(ITCObject::Instance().getEvalParam(Evaluator::STOP_EVALUATE).toBool())
			{
				eng->abortEvaluation();
				break;
			}
		}
		//T << "finish wait exec in another thread" << std::endl;
		ITCObject::Instance().setCurrentThreadMode(mode_before);
		values = aet.getParam(AutoExecThread::RETURN_PARAMS).toList();
		//T << "need build return values " << ret_par_indexes.count() << std::endl;
		std::sort(ret_par_indexes.begin(), ret_par_indexes.end(), 
					[](QVariant a, QVariant b){return a.toInt() < b.toInt();});
		if(!ret_par_indexes.isEmpty() && (values.count() > ret_par_indexes.last().toInt()))
		{
			foreach(QVariant ind, ret_par_indexes)
			{
				findAndSetVar(ctx, ctx->argument(ind.toInt()).toString(), 
					instruments::QVariantToScriptValue(values[ind.toInt()], eng));
			}
		}
		aet.setParam(AutoExecThread::REMOTE_ENGINE, true);
		//T << "read res and return it" << std::endl;
		QVariant res = ITCObject::Instance().readRes();
			
		return res.toInt();
	}
	else
	{
		////////////////////////////////////////////////////////////////////////
		//Сохранение имени команды и её параметров(как последней ушедшей на исполнение)
		//T << "build params for exec" << std::endl;
		if(!ITCObject::Instance().getEvalParam(Evaluator::FROM_ALTERNATIVE).toBool())
		{
			QVariantMap lc;
			lc.insert("name",		 name);
			lc.insert("head",		 head);
			lc.insert("values",		 values);
			lc.insert("show_values", showValuesStr);
			
			aet.setParam(AutoExecThread::LAST_COMMAND, lc);
		}
		QString time = ITCObject::Instance().getServerTime();
		int srv_num = 0;
		QVariant ret_val;

		bool monitor_com = LOGSMODEL::Instance().monitorContains(head, true);//находится ли команда в мониторе
			
		RPC_SLOT_Object* obj = nullptr;
		if(!monitor_com)
			obj = aet.getEvaluator()->srv_controller->getServerContainsDirective(head, name, srv_num);

		if(obj || monitor_com)
		{
			QString tmpShowValuesStr = "";
			for(auto itr(show_values.begin()), end(show_values.end()); itr != end; ++itr)
			{
				if((name == "КОНТРОЛЬ_СП_ТЕСТ") && (itr->count() > 200)) 
				{ 
					tmpShowValuesStr += itr->left(200) + "...";
					break;
				}
				else
					tmpShowValuesStr += *itr + ",";
			}
			if(!show_values.isEmpty())
				tmpShowValuesStr.chop(1);

			LOGSMODEL::Instance().addProtocol(QString("%1 Выполняется директива  %2(%3)")
									.arg(time).arg(name).arg(tmpShowValuesStr));
				
			QVariant res = monitor_com ? ITCObject::Instance().monitorExec(head, values, false) : obj->dynamic_call(head, values);

			instruments::makeProtocolMessage(QString("%1 %2(%3)")
												.arg(ITCObject::Instance().getServerTime())
												.arg(name)
												.arg(tmpShowValuesStr), 
										res);
			if(ITCObject::Instance().getCurrentThreadMode() != ExecParams::DM)
			{
				foreach(QVariant ind, ret_par_indexes)
					findAndSetVar(ctx, ctx->argument(ind.toInt()).toString(), 
								instruments::QVariantToScriptValue(values[ind.toInt()], eng));
			}
			if(!ITCObject::Instance().getEvalParam(Evaluator::FROM_ALTERNATIVE).toBool())
				aet.setParam(AutoExecThread::RETURN_PARAMS, values);

			ITCObject::Instance().writeRes(res);
				
				
			/*if(ITCObject::Instance().getEvalParam(Evaluator::DEBUG).toBool() || 
					(ITCObject::Instance().getCurrentThreadMode() != ExecParams::DM))
			{
				QVariantList npk_val = ITCObject::Instance().getEvalParam(Evaluator::NPK_ERROR).toList();
				if(npk_val.count() == 3)
				{
					typedef DataStructure DS;
					int btns = DS::RESUME_BTN | DS::STOP_BTN;// | DS::DIALOG_BTN;
					eng->evaluate(QString("ALT(\"%1\", %2)").arg(npk_val[1].toString()).arg(btns));
					ITCObject::Instance().setEvalParam(Evaluator::NPK_ERROR, QVariant());
				}
			}*/
			return res.toInt();
		}
		return 1;
	}
}

void Evaluator::connectFunctionToEngine(QScriptEngine* eng, 
										ComDataForEval com_data, 
										QScriptEngine::FunctionSignature fs, 
										const QScriptValue::PropertyFlags &flags)
{
	try
	{
		QScriptValue paramProto = eng->newObject();
		QString header = com_data.getHead();
		QString name = com_data.getName();
		QStringList tmp_list = QStringList();
		if(!header.contains("()"))
			tmp_list = header.remove(QRegExp("\\^*(")).split(',');

		QVariantList ret_par_indexes;
		QScriptValue par_types = eng->newArray();
		int min_params = 0;
		for(QStringList::const_iterator start(tmp_list.begin()), itr(start), end(tmp_list.end()); 
				itr != end; ++itr)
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
		QScriptValue def_val = eng->newObject();
		QMap<int, QString> tmp_map = com_data.getDefaultData();
		for(auto itr(tmp_map.begin()), end(tmp_map.end()); itr != end; ++itr)
			def_val.setProperty(itr.key(), itr.value());

		paramProto.setProperty("default_map", def_val);

		eng->setProcessEventsInterval(100);
		eng->globalObject().setProperty(name,eng->newFunction(fs, paramProto),flags);
	}
	catch(...)
	{
		LOGSMODEL::Instance().addProtocol("Отладочная информация: неизвестное исключение в "\
													"Evaluator::connectFunctionToEngine()");
	}
}

void Evaluator::setVarValue(const QString& name,QVariant value)
{
	try
	{
		vars_settings->setValue(name, value);
		vars_settings->sync();
	}
	catch(...)
	{
		LOGSMODEL::Instance().addProtocol("Отладочная информация: неизвестное исключение в "\
													"Evaluator::setVarValue()");
	}
}

QVariant Evaluator::getVarValue(const QString& name)
{
	try
	{
		return vars_settings->value(name, 0);
	}
	catch(...)
	{
		LOGSMODEL::Instance().addProtocol("Отладочная информация: неизвестное исключение в "\
													"Evaluator::getVarValue()");
	}
	return QVariant();
}

QScriptValue Evaluator::execScript(QScriptContext* ctx, QScriptEngine*eng)
{
	QString fileName ="";
	try
	{
		if(ctx->argumentCount() == 0)
		{
			LOGSMODEL::Instance().addProtocol("Ошибка выполнения директивы ВЫПОЛНИТЬ: "\
																"не задано имя файла.");
			return 1;
		}
		
		AutoExecThread& aet = ITCObject::Instance().getAutoExecThread();
		
		bool isDebug = ITCObject::Instance().getEvalParam(Evaluator::DEBUG).toBool(); 
		bool isEditorExec = (ITCObject::Instance().getCurrentThreadMode() == ExecParams::ED);
		QString f_name = (ctx->argument(0).toString().right(3) == ".js") 
											? ctx->argument(0).toString() 
											: ctx->argument(0).toString() + ".js";

		QString full_fname = QString("%1/%2")
							.arg(ITCObject::Instance().getEvalParam(
								Evaluator::CURRENT_PATH).toString())
							.arg(f_name);

		QFileInfo f_info(full_fname);
		fileName = f_info.canonicalFilePath();
	
		if(!isDebug && !isEditorExec)
			QMetaObject::invokeMethod(&aet, "processExecuting", 
					Qt::DirectConnection, Q_ARG(QString, f_info.fileName()));

		if(!aet.getEvaluator()->evaluateFile(full_fname, eng))
			return 1;

		if(!isDebug && !isEditorExec)
			QMetaObject::invokeMethod(&aet, "returnToPrevious", 
						Qt::DirectConnection);

		/*if(ITCObject::Instance().getEvalParam(Evaluator::STOP_EVALUATE).toBool())
			eng->abortEvaluation();*/
		return 0;
	}
	catch(...)
	{
		LOGSMODEL::Instance().addProtocol(
						QString("Отладочная информация: неизвестное исключение в "\
						"Evaluator::execScript(). Невозможно выполнить файл %1")
						.arg(fileName));
	}
	return 1;
}

QScriptValue Evaluator::inInform(QScriptContext* ctx, QScriptEngine*eng)
{
	try
	{
		//Trace T("Evaluator::inInform");
		short n = ctx->argumentCount();
		/* Ожидается что будет введено:
		 * 1)имя переменной(которой будет присвоено значение)
		 * 2)введенное значение переменной
		 * 3)алгоритм проверки правильности введенного значения (может отсутствовать, при отсутствии все введенные значения считаются допустимыми)
		 */
		if((n < 2) || (n > 3))
		{
			LOGSMODEL::Instance().addProtocol(QString("Ошибка выполнения директивы ВВЕСТИ: "\
												"неверное количество входных параметров(введено - %1, "\
												"минимальное количество - 2 без условия и 3 с условием)")
											.arg(n));
			return 1;  
		}        
		QString text = ctx->argument(0).toString();
		QString name = ctx->argument(1).toString();

		QString reg_limit =	(n != 3) ? "true" : ctx->argument(2).toString();

		LOGSMODEL::Instance().addProtocol(QString("Выполняется оператор ВВЕСТИ(\"%1\",\"%2\"%3)")
											.arg(text)
											.arg(name)
											.arg((n != 3) ? "" : QString(",\"%1\"")
											.arg(reg_limit)));

		if(LOGSMODEL::Instance().isConsoleMode())
		{
			LOGSMODEL::Instance().strToTestFile("Невозможно выполенение оператора выбора "\
													"в консольном режиме");
			return 1;
		}
		/* Вызов окна ввода данных и ожидание ввода данных пользователем.
		 * Это необходимо из-за невозможности вызова графических элементов вне основного потока приложения
		 */
		////////////////////////////////////////////////////////////////////////////////////////////////////
		QVariant res;
		if (ITCObject::Instance().get_ki142_process())
		{
			ITCObject::Instance().showInputDialogSlot(QString("%1  %2").arg(text)
														.arg((n != 3) ? "" : ctx->argument(2).toString()),
													res);
			res = ITCObject::Instance().readRes();
		}
		else
		{
			QMetaObject::invokeMethod(&ITCObject::Instance(), "inputValue", Qt::QueuedConnection, 
																			Q_ARG(QString, text), 
																			Q_ARG(QString, name), 
																			Q_ARG(QString, reg_limit));
			ITCObject::Instance().waitUser();
			res = ITCObject::Instance().readRes();
		}
		////////////////////////////////////////////////////////////////////////////////////////////////////
		 

		LOGSMODEL::Instance().addProtocol("Было введено " + res.toString());
	
		return instruments::QVariantToScriptValue(res, eng);
	}
	catch(...)
	{
		LOGSMODEL::Instance().addProtocol("Отладочная информация: неизвестное исключение в "\
													"Evaluator::inInform()");
	}
	return 1;
}

QScriptValue Evaluator::printText(QScriptContext *ctx, QScriptEngine* /*eng*/)
{
	try
	{
		if(ctx->argumentCount() == 0)
		{
			LOGSMODEL::Instance().addProtocol("Ошибка выполнения директивы ВЫВЕСТИ: "\
												"незадано выводимое значение.");
			return 1;
		} 
		QScriptValue val = ctx->argument(0);
		QString msg = "";
		if(val.isDate())
			msg = ctx->argument(0).toString().remove(QRegExp("\\s[(].*[)]"));
		else
			msg = (val.isString()) ? val.toString() : 
					instruments::QVariantToString(ctx->argument(0).toVariant(), true);
		
		LOGSMODEL::Instance().addProtocol(msg);
		return 0;
	}
	catch(...)
	{
		LOGSMODEL::Instance().addProtocol("Отладочная информация: неизвестное исключение в "\
													"Evaluator::printText()");
	}
	return 1;
}

QScriptValue Evaluator::alternative(QScriptContext *ctx, QScriptEngine* /*eng*/)
{
	try
	{
		//Trace T("Evaluator::alternative");
		//T << "Start " << std::endl;
		AutoExecThread& aet = ITCObject::Instance().getAutoExecThread();
		aet.setParam(AutoExecThread::SERVER_ERROR, true);
	
		if(LOGSMODEL::Instance().isConsoleMode())
		{
			LOGSMODEL::Instance().strToTestFile("Невозможно выполнение оператора выбора в консольном режиме");
			return 1;
		}
		QVariantMap lc_map	= aet.getParam(AutoExecThread::LAST_COMMAND).toMap();
		QString tmp_lc		= lc_map.value("name").toString()+"("+lc_map.value("show_values").toString()+")";
		LOGSMODEL::Instance().addProtocol("Вызов автоматического обработчика ошибок.");
		//Вызов окна выбора альтернативы продолжения выполнения директивы
		//T << "emit show window " << std::endl;
		QString msg = ctx->argumentCount() ?  ctx->argument(0).toString() : "Ошибка оператора: " + tmp_lc;

		int btns = (ctx->argumentCount() >= 2) ? ctx->argument(1).toNumber() : DataStructure::ALL;

		QMetaObject::invokeMethod(&ITCObject::Instance(), "serverError", Qt::QueuedConnection, 
																			Q_ARG(QString, msg), 
																			Q_ARG(int,btns));
		ITCObject::Instance().setEvalParam(Evaluator::FROM_ALTERNATIVE, true);
		 
		while(aet.getParam(AutoExecThread::SERVER_ERROR).toBool())
		{
			//T << "start wait user " << std::endl;
			ITCObject::Instance().waitUser();

			switch(aet.getParam(AutoExecThread::ALTERNATIVE).toInt())
			{
				case AutoExecThread::RESUME :
				{
					//T << "resume " << std::endl;
					aet.setParam(AutoExecThread::SERVER_ERROR, false);
				}
				break;
				case AutoExecThread::RESTART :
				{
					//T << "restart " << std::endl;
					ITCObject::Instance().setEvalParam(Evaluator::DIRECTIVE_SIGNAL, false);
					ITCObject::Instance().writeExecStr(tmp_lc);
					aet.getEvaluator()->evaluateDirective();
					if(ITCObject::Instance().readRes().toBool())
						QMetaObject::invokeMethod(&ITCObject::Instance(), "serverError", 
													Qt::QueuedConnection, 
													Q_ARG(QString, "Ошибка оператора: " + tmp_lc), 
													Q_ARG(int, btns));
					else
						aet.setParam(AutoExecThread::SERVER_ERROR, false);
				}
				break;
				case AutoExecThread::MOVE_TO_DM :
				{
					aet.getEvaluator()->srv_controller->disconnectNPK();
					//T << "to DM " << std::endl;
					aet.getEvaluator()->toDialog(NULL, 0);
					aet.getEvaluator()->srv_controller->connectNPK();
					ITCObject::Instance().writeExecStr(tmp_lc);
				}
				break;
				case AutoExecThread::STOP : 
				{	
					//T << "stop " << std::endl;
					aet.getEvaluator()->stopEvaluate();
					LOGSMODEL::Instance().addProtocol("Прекращение выполнения текущего процесса"\
														" и всех вызвавших его процессов");
					aet.setParam(AutoExecThread::SERVER_ERROR, false);
					aet.getEvaluator()->srv_controller->disconnectNPK();
				}
				break;
			}
		}
		//T << "set param " << std::endl;
		ITCObject::Instance().setEvalParam(Evaluator::FROM_ALTERNATIVE, false);
		aet.setParam(AutoExecThread::ALTERNATIVE, AutoExecThread::RESUME);
		return ITCObject::Instance().readRes().toInt();
	}
	catch(...)
	{
		LOGSMODEL::Instance().addProtocol("Отладочная информация: неизвестное исключение в "\
													"Evaluator::alternative()");
	}
	return 1;
}

bool Evaluator::evaluateFile(QString fileName, QScriptEngine* _engine, bool reset_nesting_level)
{
	try
	{
		if(reset_nesting_level) 
		{
			nesting_lvl = 0;
			document_path.clear();
			stopped = false;
		}
		else
			++nesting_lvl;
		
		if(!QFile::exists(fileName))
		{
			LOGSMODEL::Instance().addProtocol(QString("Ошибка: не найден файл %1")
															.arg(fileName));
			return false;
		}
		QString tmp_str = debug ? "отлаживание" : "выполнение";
		
		if(debug)
		{
			QList<BPInfo> bp_list =	ITCObject::Instance().getAutoExecThread().getEvaluator()->getBreakPoints();
			foreach(BPInfo bp, bp_list)
			{
				if(bp.file_name == fileName)
				{
					QMetaObject::invokeMethod(&ITCObject::Instance(), 
								"setBPDataToList", Qt::DirectConnection, 
						Q_ARG(QString, bp.file_name), Q_ARG(int, bp.line_num),	   
						Q_ARG(int, bp.ignore), Q_ARG(QString, bp.condition), 
						Q_ARG(bool, bp.single_shot), Q_ARG(bool, bp.enabled)
					);
					
				}
			}
		}

		if(debug || !fileName.isEmpty())
		{
			LOGSMODEL::Instance().addProtocol(QString("%1 Начато %2 файла %3")
				.arg(ITCObject::Instance().getServerTime())
				.arg(tmp_str)
				.arg(fileName)
			);
		}
		QString previousPath = curPath;
		curPath = QFileInfo(fileName).canonicalPath();
		if(!nesting_lvl)
			document_path = curPath;

		QMap<QString, QStringList> errors_map;
		instruments::fullFileCheck(fileName, curPath, QStringList(), errors_map, _engine, 0);
		//QMetaObject::invokeMethod(&ITCObject::Instance(), "hideWaitingImage",
		//	Qt::ConnectionType::DirectConnection);
		for(auto itr(errors_map.begin()), end(errors_map.end()); itr != end; ++itr)
		{
			foreach(const QString& err, itr.value())
				LOGSMODEL::Instance().addProtocol(QString("%1 %2").arg(itr.key()).arg(err));
		}

		if(exception_msg)
			protocolEngineErrors(_engine);
		
		if(!nesting_lvl)
			exception_msg = true;

		if(!reset_nesting_level)
			--nesting_lvl;

		QFileInfo fi(fileName);
		if(curPath.isEmpty())
			LOGSMODEL::Instance().addProtocol(QString("Завершено %1 процесса управления: %2 %3_%4"\
												"\nДиректория процесса: %5")
												.arg(tmp_str)
												.arg(fi.baseName())
												.arg(QDate::currentDate().toString("yyyy.MM.dd"))
												.arg(ITCObject::Instance().getServerTime())
												.arg(fi.canonicalPath())
			);
		else
			LOGSMODEL::Instance().addProtocol(QString("%1 Завершено %2 файла %3")
											.arg(ITCObject::Instance().getServerTime())
											.arg(tmp_str).arg(fileName));

		curPath = previousPath;

		if(ITCObject::Instance().getEvalParam(Evaluator::STOP_EVALUATE).toBool())
			_engine->abortEvaluation();
		
		return true;
	}
	catch(...)
	{
		LOGSMODEL::Instance().addProtocol(QString("Отладочная информация: ошибка в " \
						"Evaluator::evaluateFile. \nНевозможно выполнить %1").arg(fileName));
	}
	return false;
}

QScriptValue Evaluator::toDialog(QScriptContext* /*ctx*/, QScriptEngine* /*eng*/)
{
	try
	{
		//Trace T("Evaluator::toDialog");
		if(LOGSMODEL::Instance().isConsoleMode())
		{
			LOGSMODEL::Instance().strToTestFile("Невозможно выполенение оператора перехода "\
													"в диалоговый режим в консольном режиме.");
			return 1;
		}
		ITCObject::Instance().setEvalParam(Evaluator::DIRECTIVE_SIGNAL, true);
		if(ITCObject::Instance().getEvalParam(Evaluator::DEBUG).toBool())
			QMetaObject::invokeMethod(&ITCObject::Instance(),"setDebuggerBlock", 
										Qt::DirectConnection, Q_ARG(bool,true));
		else
			ITCObject::Instance().getAutoExecThread().savePreviousExecMode();
		
		ITCObject::Instance().setCurrentThreadMode(ExecParams::DM);
		QMetaObject::invokeMethod(&ITCObject::Instance(),"changemode", 
									Qt::DirectConnection, Q_ARG(int, ExecParams::DM));
		while(true)
		{
			ITCObject::Instance().waitUser();

			if(ITCObject::Instance().getCurrentThreadMode() != ExecParams::DM)
				break;

			ITCObject::Instance().getAutoExecThread().getEvaluator()->evaluateDirective();
		}
		return 0;
	}
	catch(...)
	{
		LOGSMODEL::Instance().addProtocol("Отладочная информация: неизвестное в "\
													"Evaluator::toDialog()");
	}
	return 1;
}

QScriptValue Evaluator::exit(QScriptContext* /*ctx*/, QScriptEngine* eng)
{
	try
	{
		if(LOGSMODEL::Instance().isConsoleMode())
			LOGSMODEL::Instance().strToTestFile("Оператор окончания процесса (остановки исполнения"\
													" очереди) в консольном режиме игнорируется.");
		else
		{
			/*eng->clearExceptions();
			eng->abortEvaluation();*/
			eng->evaluate("throw 'exit';");
		}
		return 0;
	}
	catch(...)
	{
		LOGSMODEL::Instance().addProtocol("Отладочная информация: неизвестное в "\
													"Evaluator::exit()");
	}
	return 1;
}

QScriptValue Evaluator::stop(QScriptContext* /*ctx*/, QScriptEngine* /*eng*/)
{
	try
	{
		ITCObject::Instance().getAutoExecThread().getEvaluator()->stopEvaluate();
	}
	catch(...)
	{
		LOGSMODEL::Instance().addProtocol("Отладочная информация: неизвестное в "\
													"Evaluator::stop()");
	}
	return 0;
}

void Evaluator::connectVarsToEngine(QScriptEngine* _engine)
{
	try
	{
		//Trace T("Evaluator::connectVarsToEngine");
		_engine->globalObject().setProperty("НОРМА", 0, QScriptValue::ReadOnly);

		_engine->globalObject().setProperty("УРОВЕНЬ_ПУ",_engine->newFunction(Evaluator::readNestingLvl), 
											QScriptValue::PropertyGetter);

		//Подключение всех счетчиков наработки к МИИП для отображения и использования их в скриптах
		for(QMap<QString, QString>::iterator i = indicators.begin(); i != indicators.end(); ++i)
		{
			QScriptValue proto = _engine->newObject();
			proto.setProperty("head", i.value());
			proto.setProperty("name", i.key());

			if(prop_ibep_map.contains(i.key()))
				_engine->globalObject().setProperty(i.key(), _engine->newFunction(prop_ibep_map.value(i.key())), 
											QScriptValue::PropertyGetter);
			else
				_engine->globalObject().setProperty(i.key(), _engine->newFunction(Evaluator::readProperty, proto), 
													QScriptValue::PropertyGetter);

			_engine->globalObject().setProperty(i.key(), _engine->newFunction(
														Evaluator::writePropertyErrorCatch, proto), 
													QScriptValue::PropertySetter
												);
		}

		_engine->globalObject().setProperty("ОТСТУП", _engine->newFunction(Evaluator::setPadding), 
											QScriptValue::PropertySetter);
		_engine->globalObject().setProperty("ОТСТУП", _engine->newFunction(Evaluator::getPadding), 
											QScriptValue::PropertyGetter);

		str_fs_map fs_ibep_map = getIbepFsMap();
		for(str_fs_map::iterator i = fs_ibep_map.begin(); i != fs_ibep_map.end(); ++i)
			_engine->globalObject().setProperty(i.key(), _engine->newFunction(fs_ibep_map.value(i.key())), 
												QScriptValue::ReadOnly);

		//Подключение всех локальных директив к МИИП для использования их в скриптах
		for(str_fs_map::iterator i = fs_map.begin(); i != fs_map.end(); ++i)
			_engine->globalObject().setProperty(i.key(), _engine->newFunction(fs_map.value(i.key())), 
											QScriptValue::ReadOnly);

		//Подключение всех локальных директив к МИИП для использования их в скриптах
		

		//Подключение всех не локальных директив к МИИП для использования их в скриптах
		for(auto i = com_list.begin(); i != com_list.end(); ++i)
		{
			
			if(!fs_map.contains(i->getName()) && !fs_ibep_map.contains(i->getName()))
				connectFunctionToEngine(_engine, *i, Evaluator::execFunction, QScriptValue::ReadOnly);
		}
	}
	catch(...)
	{
		LOGSMODEL::Instance().addProtocol("Отладочная информация: неизвестное в "\
													"Evaluator::connectVarsToEngine()");
	}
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

QScriptValue Evaluator::readNestingLvl(QScriptContext* /*ctx*/, QScriptEngine* /*eng*/)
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
		head += "()";
		if(head.isEmpty())
			return QScriptValue();

		AutoExecThread& a_th = ITCObject::Instance().getAutoExecThread();
		if(a_th.getParam(AutoExecThread::REMOTE_ENGINE).toBool())
		{
			AutoExecThread& aet = ITCObject::Instance().getAutoExecThread();
			ITCObject::Instance().setPropertyFlag(true);
			aet.setParam(AutoExecThread::LAST_IND_NAME, head);
			aet.addMode(AutoExecThread::PROPERTY);
			while(ITCObject::Instance().getPropertyFlag())
			{
				Sleep(20);
				QGuiApplication::processEvents(QEventLoop::EventLoopExec);
			}
			return instruments::QVariantToScriptValue(ITCObject::Instance().readRes(), eng);
		}
		else
		{
			int srv_num = 0;
			QVariant ret_val;
			if(LOGSMODEL::Instance().monitorContains(head, true))
				ret_val = ITCObject::Instance().monitorExec(head);
			else
			{
				auto ev = ITCObject::Instance().getAutoExecThread().getEvaluator();
				RPC_SLOT_Object* obj = ev->srv_controller->getServerContainsDirective(head, head, srv_num, true);
				ret_val = obj ? obj->dynamic_call(head, QVariantList()) : QVariant();
			}
			return instruments::QVariantToScriptValue(ret_val, eng);
		}
	}
	catch(...)
	{
		LOGSMODEL::Instance().addProtocol("Отладочная информация: неизвестное в "\
													"Evaluator::readProperty()");
	}
	return QScriptValue();
}

QScriptValue Evaluator::writePropertyErrorCatch(QScriptContext* ctx, QScriptEngine* /*eng*/)
{
	try
	{
		//Trace T("Evaluator::writePropertyErrorCatch");
		//T << "Start " << std::endl;
		QScriptContextInfo sci(ctx->parentContext());
		QString msg = QString("Ошибка присвоения значения переменной %1 - только для "  
								"чтения(строка: %2 символ: %3)")
						.arg(ctx->callee().property("prototype").property("name").toString())
						.arg(sci.lineNumber())
						.arg(sci.columnNumber());
		LOGSMODEL::Instance().addProtocol(msg);
	}
	catch(...)
	{
		LOGSMODEL::Instance().addProtocol("Отладочная информация: неизвестное в "\
													"Evaluator::writePropertyErrorCatch()");
	}
	return QScriptValue();
}


QScriptValue Evaluator::textToFile(QScriptContext* ctx, QScriptEngine* /*eng*/)
{
	try
	{
		//Trace T("Evaluator::textToFile");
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
		QString tmp_path = doc_path.isEmpty() ? ITCObject::Instance().getEvalParam(CURRENT_PATH).toString() 
											  : doc_path;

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
	catch(...)
	{
		LOGSMODEL::Instance().addProtocol("Отладочная информация: неизвестное в "\
													"Evaluator::textToFile()");
	}
	return 1;
}

QScriptValue Evaluator::convertTime(QScriptContext* ctx, QScriptEngine* /*eng*/)
{
	try
	{
		//Trace T("Evaluator::convertTime");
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
				LOGSMODEL::Instance().addProtocol("Ошибка выполнения директивы ПРЕОБРАЗОВАТЬ: "\
													"несоответствии типа входной переменной.");
		}
	}
	catch(...)
	{
		LOGSMODEL::Instance().addProtocol("Отладочная информация: неизвестное в "\
													"Evaluator::convertTime()");
	}
	return QScriptValue();
}

QScriptValue Evaluator::restoreVars(QScriptContext* ctx, QScriptEngine*eng)
{	
	try
	{
		//Trace T("Evaluator::restoreVars");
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
			if(name.isEmpty())
					LOGSMODEL::Instance().addProtocol("Ошибка восстановления значения переменной: "\
														"пустое имя переменной");
			else
			{
				QVariant tmp_val = eva->getVarValue(name);
				findAndSetVar(ctx, name, instruments::QVariantToScriptValue(tmp_val, eng));

				param_values += QString("%1 = %2, ").arg(name)
									.arg(instruments::QVariantToString(tmp_val, true));
			}
		}
		///////////////////////////////////////////////////////////////////////////////////////////////////////////////////

		param_values.chop(1);

		LOGSMODEL::Instance().addProtocol("Операция восстановления значений: " + param_values);
		return res_val;
	}
	catch(...)
	{
		LOGSMODEL::Instance().addProtocol("Отладочная информация: неизвестное в "\
													"Evaluator::restoreVars()");
	}
	return 1;
}

QScriptValue Evaluator::storeVars(QScriptContext* ctx, QScriptEngine*eng)
{
	try
	{
		//Trace T("Evaluator::storeVars");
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
			LOGSMODEL::Instance().addProtocol(QString("Ошибка выполнения директивы ЗАПОМНИТЬ: "\
												"неправильно задан входной параметр."));
			return 1;
		}
		QSettings* tmp_settings = ITCObject::Instance().getAutoExecThread().getEvaluator()->getSettings();
		QStringList names_list = ctx->argument(0).toVariant().toStringList();
		foreach(QString name, names_list)
		{
			QScriptValue sc_val = findVar(ctx, name);
			if(sc_val.isUndefined() || !sc_val.isValid() || sc_val.isNull())
				LOGSMODEL::Instance().addProtocol(QString("Ошибка выполнения директивы ЗАПОМНИТЬ: "
												"Отсутствует переменная с именем: %1. \n"\
												"Операция сохранения значения переменной невозможна.")
												.arg(name));
			else
			{
				if(name.isEmpty())
					LOGSMODEL::Instance().addProtocol("Ошибка сохранения значения переменной: "\
														"пустое имя переменной");
				else
				{
					QVariant tmp_val = instruments::QScriptValueToVariant(sc_val, eng);
					tmp_settings->setValue(name, tmp_val);
					param_values += QString("%1 = %2,").arg(name)
										.arg(instruments::QVariantToString(tmp_val, true));
				}
			}
		}
		tmp_settings->sync();
		///////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		if(!param_values.isEmpty())
		{
			param_values.chop(1);
			LOGSMODEL::Instance().addProtocol("Операция сохранения значений: "+param_values);
		}
		return 0;
	}
	catch(...)
	{
		LOGSMODEL::Instance().addProtocol("Отладочная информация: неизвестное в "\
													"Evaluator::storeVars()");
	}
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
	catch(...)
	{
		LOGSMODEL::Instance().addProtocol("Отладочная информация: неизвестное в "\
													"Evaluator::findAndSetVar()");
	}
}

QScriptValue Evaluator::findVar(QScriptContext* ctx, const QString& name)
{
	try
	{
		//Trace T(QString("Evaluator::findVar name %1").arg(name).toStdString());
		QScriptValue tmp_val = ctx->activationObject().property(name);
		if(!tmp_val.isValid())
		{
			QScriptContext* parent_ctx = ctx->parentContext();
			return (parent_ctx) ? findVar(parent_ctx, name) : ctx->thisObject();
		}
		else
			return  tmp_val;
	}
	catch(...)
	{
		LOGSMODEL::Instance().addProtocol("Отладочная информация: неизвестное в "\
													"Evaluator::findVar()");
	}
	return QScriptValue();
}

QScriptValue Evaluator::chooseVal(QScriptContext* ctx, QScriptEngine*eng)
{
	try
	{
		//Trace T("Evaluator::chooseVal");
		short n = ctx->argumentCount();

		if((n < 2) || (n > 5))
		{
			LOGSMODEL::Instance().addProtocol(QString("Ошибка выполнения директивы ВЫБРАТЬ: "\
							"неверное количество входных параметров(%1 вместо от 2 до 5)")
							.arg(n));
			return 1;  
		}        
		QString text = ctx->argument(0).toString();
		QVariantList vals = ctx->argument(1).toVariant().toList();
		int wait_time = (n > 2) ? ctx->argument(2).toInt32() : -1;
		int default_val = (n > 3) ? ctx->argument(3).toInt32() : 0;
		QString cb_states_name = (n > 4) ? ctx->argument(4).toString() : "";
		
		QStringList str_vals;
		for(int i = 0; i< vals.count(); ++i)
			str_vals.push_back(ctx->argument(1).toObject().property(i).toString());


		LOGSMODEL::Instance().addProtocol(QString("Выполняется оператор ВЫБРАТЬ(\"%1\",%2)")
											.arg(text).arg(instruments::variantListToString(vals,true)));
		if(LOGSMODEL::Instance().isConsoleMode())
		{
			LOGSMODEL::Instance().strToTestFile("Невозможно выполенение оператора множественного "\
												"выбора в консольном режиме");
			return 1;
		}
		/* Вызов окна ввода данных и ожидание ввода данных пользователем.
		 * Это необходимо из-за невозможности вызова графических элементов вне основного потока приложения
		 */
		////////////////////////////////////////////////////////////////////////////////////////////////////
		int ind;
		QVariantList cb_states;
		if(!cb_states_name.isEmpty())
		{
			QScriptValue sc_val = findVar(ctx, cb_states_name);
			if(!sc_val.isUndefined() && sc_val.isValid() && !sc_val.isNull())
				cb_states = instruments::QScriptValueToVariant(sc_val, eng).toList();
		}
	
		if (ITCObject::Instance().get_ki142_process())
		{
			QVariantList tmp_list;
			for (int i =0; i< str_vals.count(); ++i)
				tmp_list << str_vals[i];

			ITCObject::Instance().showDialogSlot(text, tmp_list, default_val, wait_time, ind/*, cb_states*/);
			/*QVariantList res_vals = ITCObject::Instance().readRes().toList();
			ind = res_vals.first().toInt();*/
			ind =  ITCObject::Instance().readRes().toInt();
		}
		else
		{
			QMetaObject::invokeMethod(&ITCObject::Instance(), "chooseValue", Qt::QueuedConnection,
																			Q_ARG(QString, text), 
																			Q_ARG(QStringList, str_vals), 
																			Q_ARG(int, wait_time), 
																			Q_ARG(int, default_val), 
																			Q_ARG(QVariantList, cb_states));
			ITCObject::Instance().waitUser();
			QVariantList res_vals = ITCObject::Instance().readRes().toList();
			ind = res_vals.first().toInt();
			cb_states = res_vals.at(1).toList();
		}

		////////////////////////////////////////////////////////////////////////////////////////////////////
		if((ind >= 0) && (ind < str_vals.count()))
		{
			LOGSMODEL::Instance().addProtocol("Выбрано " + str_vals[ind]);
			if(!cb_states.isEmpty())
				findAndSetVar(ctx, cb_states_name, instruments::QVariantToScriptValue(cb_states, eng));

			return instruments::QVariantToScriptValue(vals[ind], eng);
		}
		else
		{
			LOGSMODEL::Instance().addProtocol("Отмена выбора! Автоматически будет выбран первый элемент!");
			return 0;
		}
	}
	catch(...)
	{
		LOGSMODEL::Instance().addProtocol("Отладочная информация: неизвестное в "\
													"Evaluator::chooseVal()");
	}
	return 1;
}

QScriptValue Evaluator::skipNPK(QScriptContext* /*ctx*/, QScriptEngine* /*eng*/)
{
	return 0;
}

void Evaluator::protocolEngineErrors(QScriptEngine* eng)
{
	try
	{
		//Trace T("Evaluator::protocolEngineErrors");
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
	catch(...)
	{
		LOGSMODEL::Instance().addProtocol("Отладочная информация: ошибка в "\
											"Evaluator::protocolEngineErrors()");
	}
}

void Evaluator::setBreakPoint(QString fileName, int lineNumber, int ignoreCount, QString condition, 
								bool single_shot, bool enabled)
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
	catch(...)
	{
		LOGSMODEL::Instance().addProtocol("Отладочная информация: неизвестное в "\
													"Evaluator::setBreakPoint()");
	}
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
	catch(...)
	{
		LOGSMODEL::Instance().addProtocol("Отладочная информация: неизвестное в "\
													"Evaluator::removeBreakPoint()");
	}
}

void Evaluator::evaluateDirective()
{
	try
	{
		//Trace T("Evaluator::evaluateDirective");
		//T << "check name " << std::endl;
		QString program = ITCObject::Instance().readExecStr();
		//T << "start evaluate directive" << std::endl;
		dial_engine->evaluate(program);
		//T << "finish evaluate directive" << std::endl;
		if(dial_engine->hasUncaughtException())
		{
			//T << "evaluate directive error" << std::endl;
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
	catch(...)
	{
		LOGSMODEL::Instance().addProtocol("Отладочная информация: неизвестное в "\
													"Evaluator::evaluateDirective()");
	}
}

void Evaluator::setServiceDirectives()
{
	fs_map.insert("ДИАЛОГ",					Evaluator::toDialog);
	fs_map.insert("ВЫХОД",					Evaluator::exit);
	fs_map.insert("СТОП",					Evaluator::stop);
	fs_map.insert("ВЫПОЛНИТЬ",				Evaluator::execScript);
	fs_map.insert("ВВЕСТИ",					Evaluator::inInform);
	fs_map.insert("ВЫВЕСТИ",				Evaluator::printText);
	fs_map.insert("ALT",					Evaluator::alternative);
	fs_map.insert("ВЫВЕСТИ_В_ФАЙЛ",			Evaluator::textToFile);
	fs_map.insert("ПРОПУСТИТЬ_НПК",			Evaluator::skipNPK);
	fs_map.insert("ПРЕОБРАЗОВАТЬ",			Evaluator::convertTime);
	fs_map.insert("ВОССТАНОВИТЬ",			Evaluator::restoreVars);
	fs_map.insert("ЗАПОМНИТЬ",				Evaluator::storeVars);
	fs_map.insert("ВОССТАНОВИТЬ_ИЗ_ФАЙЛА",	Evaluator::restoreVarsFromFile);
	fs_map.insert("ЗАПОМНИТЬ_В_ФАЙЛ",		Evaluator::storeVarsToFile);
	fs_map.insert("ВЫБРАТЬ",				Evaluator::chooseVal);
	fs_map.insert("СТАРТ_ПРИЕМ_СООБЩ",		Evaluator::startReceiveLogs);
	fs_map.insert("СТОП_ПРИЕМ_СООБЩ",		Evaluator::stopReceiveLogs);
	fs_map.insert("ЧТЕНИЕ_ФАЙЛА_МАССИВ",	Evaluator::readFileToByteArray);
	fs_map.insert("ВЫВЕСТИ_В_ФАЙЛ_МАССИВ",	Evaluator::writeByteArrayToFile);
	fs_map.insert("ЦЕЛОЕ_В_ДЕЙСТВ",			Evaluator::intToDbl);
	fs_map.insert("ДЕЙСТВ_В_ЦЕЛОЕ",			Evaluator::dblToInt);
	fs_map.insert("УСТ_ОТОБРАЖЕНИЕ_МКО",	Evaluator::setMKOShow);
	fs_map.insert("ВЫДАТЬ_КОМ_ИУКП",		Evaluator::sendIUKP);
	fs_map.insert("ТРАНСЛЯЦИЯ_МКО",         Evaluator::setMkoProxyState);
	fs_map.insert("ЖДАТЬ", Evaluator::clientWait);

	prop_ibep_map.insert("ИБЭП_P",		Evaluator::getP);
	prop_ibep_map.insert("ИБЭП_I",		Evaluator::getI);
	prop_ibep_map.insert("ИБЭП_U",		Evaluator::getU);
	prop_ibep_map.insert("ИБЭП_Rmin",	Evaluator::getRmin);
	prop_ibep_map.insert("ИБЭП_Rplus",	Evaluator::getRplus);
	prop_ibep_map.insert("СООБЩ_ИУКП",  Evaluator::getIUKP);
}

void Evaluator::readIndicators()
{
	try
	{
		//Trace T("Evaluator::readIndicators");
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
	catch(...)
	{
		LOGSMODEL::Instance().addProtocol("Отладочная информация: неизвестное в "\
													"Evaluator::readIndicators()");
	}
}

QString Evaluator::getIndicatorHead(const QString& _name)
{
	try
	{
		QMap<QString, QString>::iterator itr = indicators.find(_name);
		if (itr != indicators.end())
			return itr.value();
	}
	catch(...)
	{
		LOGSMODEL::Instance().addProtocol("Отладочная информация: неизвестное в "\
													"Evaluator::getIndicatorHead()");
	}
	return "";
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
	LOGSMODEL::Instance().addProtocol(QString("Ошибка выполнения директивы %1: неверное "\
										"количество входных параметров(%2 вместо %3)")
										.arg(name).arg(params_count).arg(need_params));
}

QVariant Evaluator::getParam(Evaluator::PARAMS param)
{
	//Trace T("Evaluator::getParam");
	//T << "get param " << param << std::endl;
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


QScriptValue Evaluator::setPadding(QScriptContext* ctx, QScriptEngine* /*eng*/)
{
	//Trace T("Evaluator::setPadding");
	LOGSMODEL::Instance().setPadding(ctx->argument(0).toInt32());
	return true;
}

QScriptValue Evaluator::getPadding(QScriptContext* /*ctx*/, QScriptEngine* /*eng*/)
{
	//Trace T("Evaluator::getPadding");
	return LOGSMODEL::Instance().getPadding();
}

void Evaluator::abortAll()
{
	try
	{
		//Trace T("Evaluator::abortAll");
		//T << "check is alternative" << std::endl;
		if(from_alternative)
			ITCObject::Instance().getAutoExecThread().stopEvaluateAlt();//Функция потока
		//T << "check engine is alive" << std::endl;
		if(engine)
			stopEvaluate();
		//T << "abort" << std::endl;
		dial_engine->abortEvaluation();
		dial_engine->clearExceptions();
	}
	catch(...)
	{
		LOGSMODEL::Instance().addProtocol("Отладочная информация: неизвестное в "\
													"Evaluator::abortAll()");
	}
}

void Evaluator::npkError(int /*code*/, QString msg)
{
	try
	{
		if(ITCObject::Instance().getCurrentThreadMode() == ExecParams::DM)
			directiveSignal = false;

		typedef DataStructure DS;
		int btns = DS::RESUME_BTN | DS::STOP_BTN;

		AutoExecThread& aet = ITCObject::Instance().getAutoExecThread();
		if(!debug && (ITCObject::Instance().getCurrentThreadMode() == ExecParams::DM))
		{
			aet.setParam(AutoExecThread::SERVER_ERROR, true);
			QMetaObject::invokeMethod(&ITCObject::Instance(), "serverError", Qt::QueuedConnection,
																			Q_ARG(QString, msg), 
																			Q_ARG(int, btns));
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
						srv_controller->disconnectNPK();
						LOGSMODEL::Instance().addProtocol("Прекращение выполнения текущей очереди");
						aet.setParam(AutoExecThread::SERVER_ERROR, false);
						if(ITCObject::Instance().getCurrentThreadMode() == ExecParams::DM)
						{
							QMetaObject::invokeMethod(&ITCObject::Instance().getAutoExecThread(), 
																				"stopDialogExec");
						}
					}
					break;
				}
			}
		}
		else
		{
			btns |= DS::DIALOG_BTN;
			if(!engine || !engine->isEvaluating())
			{
				btns = DS::RESUME_BTN | DS::DIALOG_BTN;
				dial_engine->evaluate(QString("ALT(\"%1\", %2)").arg(msg).arg(btns));
			}
			else
				engine->evaluate(QString("ALT(\"%1\", %2)").arg(msg).arg(btns));
		}
	}
	catch(...)
	{
		LOGSMODEL::Instance().addProtocol("Отладочная информация: неизвестное в "\
													"Evaluator::npkError()");
	}
}

QSettings* Evaluator::getSettings()
{
	return vars_settings.get();
}

QScriptValue Evaluator::restoreVarsFromFile(QScriptContext* ctx, QScriptEngine* eng)
{
	try
	{
		//Trace T("Evaluator::restoreVarsFromFile");
		QString param_values = "";

		short n = ctx->argumentCount();
	
		/* Ожидается что будет введено:
		 * 1)массив имен перевенных, значения которых подлежат загрузки из файла
		 */
		if(n != 2)
		{
			errorToProtocol(n, 2, "ВОССТАНОВИТЬ_ИЗ_ФАЙЛА");
			return 1;
		}

		//Перевод данных файла с сохраненными значениями переменных в данные скрипта и запись их в именнованные переменные
		///////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		bool res_val = 0;
		QStringList names_list = ctx->argument(1).toVariant().toStringList();
		QString tmp_path = QString("%1/%2.vars")
								.arg(ITCObject::Instance().getEvalParam(CURRENT_PATH).toString())
								.arg(ctx->argument(0).toString());

		QSettings tmp_vars_settings(tmp_path, QSettings::IniFormat);
		foreach(QString name, names_list)
		{
			if(name.isEmpty())
					LOGSMODEL::Instance().addProtocol("Ошибка восстановления значения переменной: "\
														"пустое имя переменной");
			else
			{
				QVariant tmp_val = tmp_vars_settings.value(name, 0);

				findAndSetVar(ctx, name, instruments::QVariantToScriptValue(tmp_val, eng));

				param_values += QString("%1 = %2, ").arg(name)
								.arg(instruments::QVariantToString(tmp_val, true));
			}
		}
		///////////////////////////////////////////////////////////////////////////////////////////////////////////////////

		param_values.chop(1);

		LOGSMODEL::Instance().addProtocol("Операция восстановления значений: " + param_values);
		return res_val;
	}
	catch(...)
	{
		LOGSMODEL::Instance().addProtocol("Отладочная информация: неизвестное в "\
													"Evaluator::restoreVars()");
	}
	return 1;
}

QScriptValue Evaluator::storeVarsToFile(QScriptContext* ctx, QScriptEngine* eng)
{
	try
	{
		//Trace T("Evaluator::storeVarsToFile");
		short n = ctx->argumentCount();
	
	   /* Ожидается что будет введено:
		* 1)массив имен перевенных, значения которых подлежат сохранению в файл
		*/
		if(n!=2)
		{
			errorToProtocol(n, 2, "ЗАПОМНИТЬ_В_ФАЙЛ");
			return 1;
		}

		QString param_values = "";
		//Перевод данных скрипта с значениями переменных в данные файла
		///////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		QVariant val = ctx->argument(1).toVariant();
		if(!val.canConvert<QStringList>())
		{
			LOGSMODEL::Instance().addProtocol(QString("Ошибка выполнения директивы ЗАПОМНИТЬ: "\
												"неправильно задан входной параметр."));
			return 1;
		}
		QString tmp_path = QString("%1/%2.vars")
								.arg(ITCObject::Instance().getEvalParam(CURRENT_PATH).toString())
								.arg(ctx->argument(0).toString());

		QSettings tmp_vars_settings(tmp_path, QSettings::IniFormat);

		QStringList names_list = ctx->argument(1).toVariant().toStringList();
		foreach(QString name, names_list)
		{
			QScriptValue sc_val = findVar(ctx, name);
			if(sc_val.isUndefined() || !sc_val.isValid() || sc_val.isNull())
				LOGSMODEL::Instance().addProtocol(QString("Ошибка выполнения директивы ЗАПОМНИТЬ: "\
													"Отсутствует переменная с именем: %1. "\
													"Операция сохранения значения переменной невозможна.")
													.arg(name));
			else
			{
				if(name.isEmpty())
					LOGSMODEL::Instance().addProtocol("Ошибка сохранения значения переменной: "\
														"пустое имя переменной");
				else
				{
					QVariant tmp_val = instruments::QScriptValueToVariant(sc_val, eng);
					tmp_vars_settings.setValue(name, tmp_val);
					param_values += QString("%1 = %2,").arg(name)
											.arg(instruments::QVariantToString(tmp_val, true));
				}
			}
		}
		tmp_vars_settings.sync();
		///////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		if(!param_values.isEmpty())
		{
			param_values.chop(1);
			LOGSMODEL::Instance().addProtocol("Операция сохранения значений: "+param_values);
		}
		return 0;
	}
	catch(...)
	{
		LOGSMODEL::Instance().addProtocol("Отладочная информация: неизвестное в "\
													"Evaluator::storeVars()");
	}
	return 1;
}


QScriptValue Evaluator::startReceiveLogs(QScriptContext* ctx, QScriptEngine* /*eng*/)
{
	try
	{
		short n = ctx->argumentCount();
	
		if(n!=1)
		{
			errorToProtocol(n, 1, "СТАРТ_ПРИЕМ_СООБЩ");
			return 1;
		}
		QString common_name = ctx->argument(0).toString();
		if(common_name.isEmpty())
		{
			LOGSMODEL::Instance().addProtocol("Имя не может быть пустым!");
			return 1;
		}
		LOGSMODEL::Instance().startAdditionalJP(common_name);
		return 0;
	}
	catch(...)
	{
		LOGSMODEL::Instance().addProtocol("Отладочная информация: неизвестное в "\
													"Evaluator::startReceiveLogs()");
	}
	return 1;
}
	
QScriptValue Evaluator::stopReceiveLogs(QScriptContext* /*ctx*/, QScriptEngine* /*eng*/)
{
	LOGSMODEL::Instance().stopAdditionalJP();
	return 0;
}

QScriptValue Evaluator::readFileToByteArray(QScriptContext* ctx, QScriptEngine* eng)
{
	try
	{
		short n = ctx->argumentCount();
	
		if(n!=2)
		{
			errorToProtocol(n, 2, "ЧТЕНИЕ_ФАЙЛА_МАССИВ");
			return 1;
		}

		QString fname = ctx->argument(0).toString(), var_name = ctx->argument(1).toString();
	
		QFile file(fname);
		if(!file.open(QIODevice::ReadOnly))
		{
			LOGSMODEL::Instance().addProtocol("Ошибка при открытии файла " + 
										QFileInfo(fname).absoluteFilePath());
			return 1;
		}
		if(file.size() > (0x280000000 * sizeof(BYTE)))
		{
			LOGSMODEL::Instance().addProtocol("Ошибка размер файла превышает допустимые 100Мбайт");
			return 1;
		}

		QByteArray ba = file.readAll();
		file.close();
		QScriptValue val = eng->newArray(ba.count());
		for(auto itr(ba.begin()), end(ba.end()); itr != end; ++itr)
			val.setProperty(std::distance(ba.begin(), itr), unsigned char(*itr));

		findAndSetVar(ctx, var_name, val);

		return 0;
	}
	catch(...)
	{
		LOGSMODEL::Instance().addProtocol("Отладочная информация: неизвестное в "\
													"Evaluator::readFileToByteArray()");
	}
	return 1;
}

QScriptValue Evaluator::writeByteArrayToFile(QScriptContext* ctx, QScriptEngine* eng)
{
	try
	{
		short n = ctx->argumentCount();

		if (n != 2)
		{
			errorToProtocol(n, 2, "ВЫВЕСТИ_В_ФАЙЛ_МАССИВ");
			return 1;
		}

		QString fname = ctx->argument(0).toString();
		QScriptValue sc_val = ctx->argument(1);

		QFile file(fname);
		if (!file.open(QIODevice::Append))
		{
			LOGSMODEL::Instance().addProtocol("Ошибка при открытии файла " +
				QFileInfo(fname).absoluteFilePath());
			return 1;
		}
		QVariant tmp_var = sc_val.toVariant();
		QByteArray ba;
		if (tmp_var.canConvert<QVariantList>())
		{
			QVariantList tmp_list = tmp_var.toList();
			for (QVariantList::iterator itr = tmp_list.begin(); itr != tmp_list.end(); itr++)
			{
				ba.push_back(unsigned char(itr->toInt()));
			}
			file.write(ba);
		}
		else
			file.write(tmp_var.toByteArray());
		file.close();
		return 0;
	}
	catch (...)
	{
		LOGSMODEL::Instance().addProtocol("Отладочная информация: неизвестное в "\
			"Evaluator::writeByteArrayToFile()");
	}
	return 1;
}



template <int len, typename T>
union convert_ints
{
	static const int DATA_LEN = len;

	explicit convert_ints(QVariantList int_vals)
	{
		if(int_vals.count() != DATA_LEN)
			throw std::runtime_error("Неправильный формат входных данных");

		std::transform(int_vals.begin(), int_vals.end(), s, [](const QVariant& val){return val.toUInt();});
	}
	explicit convert_ints(T f_val)
	{
		f = f_val;
	}

	unsigned short s[DATA_LEN];
	T f;
};

QScriptValue Evaluator::intToDbl(QScriptContext* ctx, QScriptEngine* /*eng*/)
{
	try
	{
		short n = ctx->argumentCount();

		if(n!=1)
		{
			errorToProtocol(n, 1, "ЦЕЛОЕ_В_ДЕЙСТВ");
			return 1;
		}

		QVariant tmp_val = ctx->argument(0).toVariant();
		if(!tmp_val.canConvert(QVariant::List))
		{
			LOGSMODEL::Instance().addProtocol("Ошибка типа параметра, параметр должен быть массивом байт");
			return 0;
		}
		QVariantList vals = ctx->argument(0).toVariant().toList();
	
		if(vals.count() == 4)
			return convert_ints<4, double>(vals).f;
		else
			return convert_ints<2, float>(vals).f;
	}
	catch(...)
	{
		LOGSMODEL::Instance().addProtocol("Отладочная информация: неизвестное в "\
													"Evaluator::intToDbl()");
	}
	return QScriptValue();
}

QScriptValue Evaluator::dblToInt(QScriptContext* ctx, QScriptEngine* eng)
{
	try
	{
		short n = ctx->argumentCount();

		if(n!=2)
		{
			errorToProtocol(n, 2, "ДЕЙСТВ_В_ЦЕЛОЕ");
			return 1;
		}
	
		double val = ctx->argument(0).toVariant().toDouble();
		int count = ctx->argument(1).toInteger();
		if(count == 4)
		{
			auto vals = convert_ints<4, double>(val).s;
			QScriptValue result = eng->newArray(4);
			for(int i = 0; i < 4; ++i)
				result.setProperty(i, vals[i]);

			return result;
		}

		auto vals = convert_ints<2, float>(static_cast<float>(val)).s;
		QScriptValue result = eng->newArray(2);
		for(int i = 0; i < 2; ++i)
			result.setProperty(i, vals[i]);

		return result;
	}
	catch(...)
	{
		LOGSMODEL::Instance().addProtocol("Отладочная информация: неизвестное в "\
													"Evaluator::dblToInt()");
	}
	return QScriptValue();
}

QScriptValue Evaluator::setMKOShow(QScriptContext* ctx, QScriptEngine* /* eng*/)
{
	try
	{
		short n = ctx->argumentCount();
		if(n!=1)
		{
			errorToProtocol(n, 1, "УСТ_ОТОБРАЖЕНИЕ_МКО");
			return 1;
		}
		LOGSMODEL::Instance().setShowMKOLOgsFlag(ctx->argument(0).toBool());
		LOGSMODEL::Instance().updateLogOptions();
		return 0;
	}
	catch(...)
	{
		LOGSMODEL::Instance().addProtocol("Отладочная информация: неизвестное в "\
													"Evaluator::setMKOShow()");
	}
	return 1;
}

QScriptValue Evaluator::clientWait(QScriptContext* ctx, QScriptEngine* /*eng*/)
{
	try
	{
		short n = ctx->argumentCount();

		if (n != 1)
		{
			errorToProtocol(n, 1, "ЖДАТЬ");
			return 1;
		}

		QVariant tmp_val = ctx->argument(0).toVariant();
		if (!tmp_val.canConvert(QVariant::Int))
		{
			LOGSMODEL::Instance().addProtocol("Ошибка типа параметра, параметр должен быть целым числом");
			return 0;
		}
		int tmp_sleep = tmp_val.toInt();

		for (int i = 0; i < tmp_sleep / 100; i++)
		{
			QCoreApplication::processEvents();
			Sleep(100);
		}
		return 0;
	}
	catch (...)
	{
		LOGSMODEL::Instance().addProtocol("Отладочная информация: неизвестное в "\
			"Evaluator::intToDbl()");
	}
	return QScriptValue();
}

QScriptValue Evaluator::ibepState(QScriptContext* ctx, QScriptEngine* eng)
{
	try
	{
		short n = ctx->argumentCount();
		if(n!=1)
		{
			errorToProtocol(n, 1, "СОСТОЯНИЕ_ИБЭП");
			return 1;
		}
		QString name = "СОСТОЯНИЕ_ИБЭП";

		LOGSMODEL::Instance().addProtocol(QString("%1 Выполняется директива  %2()")
			.arg(ITCObject::Instance().getServerTime()).arg(name));

		IBEPClass& ibep_cl = ITCObject::Instance().getIbep();
		BYTE states = (ibep_cl.isConnected()) ? ibep_cl.getBSStates() : 0;
		LOGSMODEL::Instance().addProtocol(QString("Состояние ИБЭП: \
									\n\tпризнак установки сетевого соединения с ИБЭП: %1 установлено, \
									\n\tпризнак подключение коммутируемой БС: %2,\
									\n\tпризнак подключение некоммутируемой БС: %3,\
									\n\tпризнак подключение контроля тока утечки: %4")
									.arg(ibep_cl.isConnected() ? "" : "НЕ").arg((states & 0x01)).arg((states & 0x02)).arg(ibep_cl.getCtrlIUtech()));
		QVariantMap vmap;
		vmap.insert("ConnIBEP", ibep_cl.isConnected());
		vmap.insert("CommBC", (states & 0x01));
		vmap.insert("NoCommBC", (states & 0x02));
		vmap.insert("CntrIUt", ibep_cl.getCtrlIUtech());

		QString val_name = ctx->argument(0).toString();
		findAndSetVar(ctx, val_name, instruments::QVariantToScriptValue(vmap, eng)); 

		instruments::makeProtocolMessage(QString("%1 %2(\"%3\")")
			.arg(ITCObject::Instance().getServerTime())
			.arg(name)
			.arg(val_name), 
			0);

		return 0;
	}
	catch(...)
	{
		LOGSMODEL::Instance().addProtocol("Отладочная информация: неизвестное в "\
													"Evaluator::ibepState()");
	}
	return 1;
}

QScriptValue Evaluator::ibepInf(QScriptContext* ctx, QScriptEngine* eng)
{
	try
	{
		short n = ctx->argumentCount();
		if(n!=1)
		{
			errorToProtocol(n, 1, "ИНФОРМАЦИЯ_ИБЭП");
			return 1;
		}

		QString name = "ИНФОРМАЦИЯ_ИБЭП";

		float U = 0.0, I = 0.0, P = 0.0;
		double Rplus = 0.0, Rmin = 0.0;
		QVariantMap vmap;
		int res = 1;
		if(ibepFuncCheck(name))
		{
			IBEPClass& ibep_cl = ITCObject::Instance().getIbep();
			const ResistClass& resist = ITCObject::Instance().getResist();

			ibep_cl.getCurrentData(U, I, P);
			Rplus = resist.getRplus();
			Rmin = resist.getRmin();

			LOGSMODEL::Instance().addProtocol(QString("Информация ИБЭП: \n\tсила тока %1 А, \
													  \n\tнапряжение питания %2 В,\
													  \n\tмощность %3 Вт,\
													  \n\tсопротивление изоляции по минусовой шине %4КОм,\
													  \n\tсопротивление изоляции по плюсовой шине %5КОм")
													  .arg(I).arg(U).arg(P).arg(Rmin/1000).arg(Rplus/1000));
			res = 0;
		}

		vmap.insert("U", U);
		vmap.insert("I", I);
		vmap.insert("P", P);
		vmap.insert("Rmin", Rmin);
		vmap.insert("Rplus", Rplus);

		QString val_name = ctx->argument(0).toString();
		findAndSetVar(ctx, val_name, instruments::QVariantToScriptValue(vmap, eng)); 
		
		instruments::makeProtocolMessage(QString("%1 %2(\"%3\")")
			.arg(ITCObject::Instance().getServerTime())
			.arg(name)
			.arg(val_name), 
			res);

		return 0;
	}
	catch(...)
	{
		LOGSMODEL::Instance().addProtocol("Отладочная информация: неизвестное в "\
													"Evaluator::ibepInf()");
	}
	return 1;
}

QScriptValue Evaluator::connectToIbep(QScriptContext* /*ctx*/, QScriptEngine* /*eng*/)
{
	int res = 1;

	QString name = "ПОДКЛ_К_ИБЭП";

	LOGSMODEL::Instance().addProtocol(QString("%1 Выполняется директива  %2()")
		.arg(ITCObject::Instance().getServerTime()).arg(name));

	IBEPClass& ibep_cl = ITCObject::Instance().getIbep();
	if(ibep_cl.connectToIbep())
	{
		QMetaObject::invokeMethod(&ITCObject::Instance(), "startIbepTimer");
		res = 0;
	}
	
	instruments::makeProtocolMessage(QString("%1 %2()")
		.arg(ITCObject::Instance().getServerTime())
		.arg(name), 
		res);

	return res;
}

QScriptValue Evaluator::disconnectFromIbep(QScriptContext* /*ctx*/, QScriptEngine* /*eng*/)
{
	QString name = "ОТКЛ_ИБЭП";

	LOGSMODEL::Instance().addProtocol(QString("%1 Выполняется директива  %2()")
		.arg(ITCObject::Instance().getServerTime()).arg(name));

	IBEPClass& ibep_cl = ITCObject::Instance().getIbep();
	int res = !ibep_cl.disconnectFromIbep();
	QMetaObject::invokeMethod(&ITCObject::Instance(), "stopIbepTimer");
	QMetaObject::invokeMethod(&ITCObject::Instance(), "changeIbep", Q_ARG(QString, "<font color=\"red\">Нет соединения c ИБЭП</font>"));

	instruments::makeProtocolMessage(QString("%1 %2()")
		.arg(ITCObject::Instance().getServerTime())
		.arg(name), 
		res);

	if (!res)
	{
		ITCObject::Instance().updateFlagResistCtrl(false);
		ITCObject::Instance().updateFlagUCtrl(false);
		ITCObject::Instance().startBAOTempCtrl(false);
	}

	return res;
}

QScriptValue Evaluator::setIbepU(QScriptContext* ctx, QScriptEngine* /*eng*/)
{
	try
	{
		QString name = "УСТАНОВКА_НАПР_ИБЭП";
		short n = ctx->argumentCount();
		if(n!=1)
		{
			errorToProtocol(n, 1, name);
			return 1;
		}

		int res = 1;
		double U = 0.0;
		if(ibepFuncCheck(name))
		{
			IBEPClass& ibep_cl = ITCObject::Instance().getIbep();
			U = ctx->argument(0).toNumber();
			res = !ibep_cl.setU(U);
		}

		instruments::makeProtocolMessage(QString("%1 %2(%3)")
			.arg(ITCObject::Instance().getServerTime())
			.arg(name)
			.arg(U), 
			res);

		return res;
	}
	catch(...)
	{
		LOGSMODEL::Instance().addProtocol("Отладочная информация: неизвестное в "\
													"Evaluator::setIbepU()");
	}
	return 1;
}

QScriptValue Evaluator::connectSwitchedBus(QScriptContext* ctx, QScriptEngine* eng)
{
	QString name = "ПОДКЛ_КОММУТ_БС";
	//Включение с защитой, по умолчанию включено
	bool with_protection = true;
	if(ctx && (ctx->argumentCount() > 0))
		with_protection = ctx->argument(0).toBool();

	int res = (ibepFuncCheck(name)) ? !ITCObject::Instance().getIbep().setCommBS(true, with_protection) : 1;

	QString val = (eng && ctx) ? instruments::QVariantToString(
					instruments::QScriptValueToVariant(ctx->argument(0), eng), 
					false)
					: "1";

	instruments::makeProtocolMessage(QString("%1 %2(%3)")
		.arg(ITCObject::Instance().getServerTime())
		.arg(name)
		.arg(val), 
		res);

	if (ITCObject::Instance().resistCtrlFlag() && Evaluator::twoBSReady())
		ITCObject::Instance().updateFlagResistCtrl(true);

	if (ITCObject::Instance().UCtrlFlag() && Evaluator::twoBSReady())
		ITCObject::Instance().updateFlagUCtrl(true);
	if (ITCObject::Instance().getBAOTempCtrlFlag() && Evaluator::twoBSReady())
		ITCObject::Instance().startBAOTempCtrl(true);

	return res;
}

QScriptValue Evaluator::disconnectSwitchedBus(QScriptContext* ctx, QScriptEngine* eng)
{
	QString name = "ОТКЛ_КОММУТ_БС";
	//Выключение с защитой, по умолчанию включено
	bool with_protection = true;
	if(ctx && (ctx->argumentCount() > 0))
		with_protection = ctx->argument(0).toBool();

	int res = (ibepFuncCheck(name)) ? !ITCObject::Instance().getIbep().setCommBS(false, with_protection) : 1;


	QString val = (eng && ctx) ? instruments::QVariantToString(
					instruments::QScriptValueToVariant(ctx->argument(0), eng), 
					false)
					: "1";
	instruments::makeProtocolMessage(QString("%1 %2(%3)")
		.arg(ITCObject::Instance().getServerTime())
		.arg(name)
		.arg(val), 
		res);
	
	if (!res)
	{
		if (ITCObject::Instance().resistCtrlFlag())
			ITCObject::Instance().updateFlagResistCtrl(false);
		if (ITCObject::Instance().UCtrlFlag())
			ITCObject::Instance().updateFlagUCtrl(false);
		if (ITCObject::Instance().getBAOTempCtrlFlag())
			ITCObject::Instance().startBAOTempCtrl(false);
	}

	return res;
}

QScriptValue Evaluator::connectNotSwitchedBus(QScriptContext* ctx, QScriptEngine* eng)
{
	QString name = "ПОДКЛ_НЕКОММУТ_БС";
	//Включение с защитой, по умолчанию включено
	bool with_protection = false;
	if(ctx && (ctx->argumentCount() > 0))
		with_protection = ctx->argument(0).toBool();

	int res = (ibepFuncCheck(name)) ? !ITCObject::Instance().getIbep()
								.setNoCommBS(true, with_protection) : 1;

	QString val = (eng && ctx) ? instruments::QVariantToString(
					instruments::QScriptValueToVariant(ctx->argument(0), eng), 
					false)
					: "0";
	instruments::makeProtocolMessage(QString("%1 %2(%3)")
		.arg(ITCObject::Instance().getServerTime())
		.arg(name)
		.arg(val), 
		res);
	
	if (ITCObject::Instance().resistCtrlFlag() && Evaluator::twoBSReady())
		ITCObject::Instance().updateFlagResistCtrl(true);

	if (ITCObject::Instance().UCtrlFlag() && Evaluator::twoBSReady())
		ITCObject::Instance().updateFlagUCtrl(true);

	if (ITCObject::Instance().getBAOTempCtrlFlag() && Evaluator::twoBSReady())
		ITCObject::Instance().startBAOTempCtrl(true);

	return res;
}

QScriptValue Evaluator::disconnectNotSwitchedBus(QScriptContext* ctx, QScriptEngine* eng)
{
	QString name = "ОТКЛ_НЕКОММУТ_БС";
	//Выключение с защитой, по умолчанию включено
	bool with_protection = false;
	int res = 0;
	if(ctx && (ctx->argumentCount() > 0))
		with_protection = ctx->argument(0).toBool();
	if(with_protection)//если с защитой то вырубаю только некомметируемую шину а не обе
		res = (ibepFuncCheck(name)) ? !ITCObject::Instance().getIbep()
									.setNoCommBS(false, with_protection) : 1;
	else
		res = (ibepFuncCheck(name)) ? !ITCObject::Instance().getIbep()
		.setTwoBS(false, with_protection) : 1;

	QString val = (eng && ctx) ? instruments::QVariantToString(
					instruments::QScriptValueToVariant(ctx->argument(0), eng), 
					false)
					: "0";
	instruments::makeProtocolMessage(QString("%1 %2(%3)")
		.arg(ITCObject::Instance().getServerTime())
		.arg(name)
		.arg(val), 
		res);

	if (!res)
	{
		ITCObject::Instance().updateFlagResistCtrl(false);
		ITCObject::Instance().updateFlagUCtrl(false);
		ITCObject::Instance().startBAOTempCtrl(false);
	}
	
	return res;
}

QScriptValue Evaluator::setNPKPower(QScriptContext* ctx, QScriptEngine* /*eng*/)
{
	short n = ctx->argumentCount();
	QString name = "УСТАНОВИТЬ_НПК_МОЩ";
	if(n!=2)
	{
		errorToProtocol(n, 2, name);
		return 1;
	}

	double P = ctx->argument(0).toNumber();

	int res = 1;
	if(ibepFuncCheck(name))
	{
		IBEPClass& ibep_cl = ITCObject::Instance().getIbep();

		ibep_cl.SetMaxPower(P);
		ibep_cl.SetNPKMoschArmed(true);
	}

	instruments::makeProtocolMessage(QString("%1 %2(%3)")
		.arg(ITCObject::Instance().getServerTime())
		.arg(name)
		.arg(P), 
		res);

	return res;
}

QScriptValue Evaluator::setMkoProxyState(QScriptContext* ctx, QScriptEngine* /*eng*/)
{
	short n = ctx->argumentCount();

	/* Ожидается что будет введено:
	* 1)массив имен перевенных, значения которых подлежат загрузки из файла
	*/
	if (n != 1)
	{
		errorToProtocol(n, 1, "ТРАНСЛЯЦИЯ_МКО");
		return 1;
	}

	bool flag = ctx->argument(0).toVariant().toBool();

	ClientKika::setMkoProxyState(flag);

	instruments::makeProtocolMessage(QString("%1 %2(%3)")
		.arg(ITCObject::Instance().getServerTime())
		.arg("ТРАНСЛЯЦИЯ_МКО")
		.arg(QString("%1").arg(flag)),
		0);

	return 0;
}

QScriptValue Evaluator::sendIUKP(QScriptContext* ctx, QScriptEngine* /*eng*/)
{
	short n = ctx->argumentCount();

	/* Ожидается что будет введено:
	* 1)массив имен перевенных, значения которых подлежат загрузки из файла
	*/
	if (n != 4)
	{
		errorToProtocol(n, 4, "ВЫДАТЬ_КОМ_ИУКП");
		return 1;
	}

	QString cmd_name = ctx->argument(0).toVariant().toString();
	int msg_id = ctx->argument(1).toVariant().toInt();
	int bvs_mode = ctx->argument(2).toVariant().toInt();
	int uv_param = ctx->argument(3).toVariant().toInt();

	ITCObject::Instance().sendIUKP(cmd_name, msg_id, bvs_mode, uv_param);

	instruments::makeProtocolMessage(QString("%1 %2(%3)")
		.arg(ITCObject::Instance().getServerTime())
		.arg("ВЫДАТЬ_КОМ_ИУКП")
		.arg(QString("%1, %2, %3, %4").arg(cmd_name).arg(msg_id).arg(bvs_mode).arg(uv_param)),
		0);

	return 0;
}

QScriptValue Evaluator::getIUKP(QScriptContext* /*ctx*/, QScriptEngine* /*eng*/)
{
	return ITCObject::Instance().get_IUKP_msg();
}

QScriptValue Evaluator::getI(QScriptContext* /*ctx*/, QScriptEngine* /*eng*/)
{
	IBEPClass& ibep_cl = ITCObject::Instance().getIbep();
	float U = 0.0, I = 0.0, P = 0.0;
	ibep_cl.getCurrentData(U, I, P);
	return I;
}

QScriptValue Evaluator::getP(QScriptContext* /*ctx*/, QScriptEngine* /*eng*/)
{
	IBEPClass& ibep_cl = ITCObject::Instance().getIbep();
	float U = 0.0, I = 0.0, P = 0.0;
	ibep_cl.getCurrentData(U, I, P);
	return P;
}

QScriptValue Evaluator::getU(QScriptContext* /*ctx*/, QScriptEngine* /*eng*/)
{
	IBEPClass& ibep_cl = ITCObject::Instance().getIbep();
	float U = 0.0, I = 0.0, P = 0.0;
	ibep_cl.getCurrentData(U, I, P);
	return U;
}

QScriptValue Evaluator::getRmin(QScriptContext* /*ctx*/, QScriptEngine* /*eng*/)
{
	return ITCObject::Instance().getResist().getRmin();
}

QScriptValue Evaluator::getRplus(QScriptContext* /*ctx*/, QScriptEngine* /*eng*/)
{
	return ITCObject::Instance().getResist().getRplus();
}

bool Evaluator::ibepFuncCheck(QString name)
{
	LOGSMODEL::Instance().addProtocol(QString("%1 Выполняется директива  %2()")
		.arg(ITCObject::Instance().getServerTime()).arg(name));

	if(!ITCObject::Instance().getIbep().isConnected())
	{
		LOGSMODEL::Instance().addProtocol("Нет подключения к ИБЭП: выполение оператора невозможно.");
		return false;
	}
	return true;
}

bool Evaluator::twoBSReady()
{
	IBEPClass& ibep_cl = ITCObject::Instance().getIbep();
	BYTE states = (ibep_cl.isConnected()) ? ibep_cl.getBSStates() : 0;
	return (states & 0x3);
}

str_fs_map Evaluator::getIbepFsMap()
{
	str_fs_map fs_ibep_map;
	fs_ibep_map.insert("ПОДКЛ_К_ИБЭП",			Evaluator::connectToIbep);
	fs_ibep_map.insert("ОТКЛ_ИБЭП",				Evaluator::disconnectFromIbep);
	fs_ibep_map.insert("УСТАНОВКА_НАПР_ИБЭП",	Evaluator::setIbepU);
	fs_ibep_map.insert("ПОДКЛ_КОММУТ_БС",		Evaluator::connectSwitchedBus);
	fs_ibep_map.insert("ОТКЛ_КОММУТ_БС",		Evaluator::disconnectSwitchedBus);
	fs_ibep_map.insert("ПОДКЛ_НЕКОММУТ_БС",		Evaluator::connectNotSwitchedBus);
	fs_ibep_map.insert("ОТКЛ_НЕКОММУТ_БС",		Evaluator::disconnectNotSwitchedBus);
	fs_ibep_map.insert("УСТАНОВИТЬ_НПК_МОЩ",	Evaluator::setNPKPower);
	fs_ibep_map.insert("СОСТОЯНИЕ_ИБЭП",		Evaluator::ibepState);
	fs_ibep_map.insert("ИНФОРМАЦИЯ_ИБЭП",		Evaluator::ibepInf);
	 
	return fs_ibep_map;
}

	


void CmdAgent::execBV()
{
	QStringList tmp = ITCObject::Instance().getUrgentList();
	if(!tmp.isEmpty())
	{
		foreach(QString str, tmp)
			engine()->evaluate(str);
	}
}


