#include "instruments.h"
#include <QtCore>
#include <QtWidgets>
#include "../js_description/js_io.h"
#include "../logs/logs_model.h"
#include "../additional_thread/itc_object.h"
#include "../xmlreader/myxmlreader.h"
#include <windows.h>
#include <QScriptEngineDebugger>
#include "../common_widgets/status_group.h"
#include "../pages/Grammar.h"
#include "../pages/DialogPage_ui.h"
#include "../additional_thread/exec_thread.h"

#include <QDebug>


QString instruments::displayString(const QString& str, bool hexformat)
{	
	try
	{
		//Trace T(QString("instruments::displayString str %1 hexformat %2").arg(str).arg(hexformat).toStdString());
		if(str.isEmpty())
			return str;

		if(QRegExp("^[0][x][0-9a-fA-F]+$").exactMatch(str) || QRegExp("^\\d+\\.\\d+$").exactMatch(str) 
		  || QRegExp("^\\d+\\.\\d+e-?\\d+$").exactMatch(str)  || QRegExp("^\\[.*\\]$").exactMatch(str) 
		  || QRegExp("^\".*\"$").exactMatch(str) || QRegExp("^\'.*\'$").exactMatch(str))
			return str;
		bool isValid = false;
		long long int_val = str.toLongLong(&isValid);
		
		if(isValid)
		{
			unsigned short len = (int_val > 0xFFFF) ? 8 : ((int_val > 0xFF) ? 4 : 0);
			return (hexformat && (int_val > 0)) ? "0x" + QString("%1").arg(int_val, len, 16, QLatin1Char(48)).toUpper() : str;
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
		//Trace T("instruments::QVariantToString");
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
		//Trace T("instruments::variantListToString");
		QString ret_str;
		ret_str = "[";
		for(QVariantList::const_iterator itr(list.begin()), end(list.end()); itr < end; ++itr)
			ret_str += QString("%1,").arg(QVariantToString(*itr, hexformat).replace("\n", "\\n").replace("\f", "\\f"));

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
		//Trace T("instruments::MapToList");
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
		engine.setProcessEventsInterval(10);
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
			QTextCodec* codec = QTextCodec::codecForName("CP1251");
			MessageBoxA(0, codec->fromUnicode("Проверка синтаксиса невозможна. "\
					"Отсутствует файл проверки. Убедитесь в наличии папки JSLint в папке с клиентом"), codec->fromUnicode("Ошибка"), 
					MB_SERVICE_NOTIFICATION);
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

		if ((errors.first() != "Error:") && (flags & SEMANTIC))	//Если синтаксических ошибок нет, то можно проверять семантику операторов
			checkSemantic2(fileName, &engine, errors);

		errors.removeFirst();
		v_file.close();
		file.close();
		//if (flags & SEMANTIC)
			//QMetaObject::invokeMethod(&ITCObject::Instance(), "hideWaitingImage",
			//	Qt::ConnectionType::DirectConnection);
		
		return errors;
	}
	CATCH_EXCEPTION("instruments::checkFile()");

	//if (flags & SEMANTIC)
		QMetaObject::invokeMethod(&ITCObject::Instance(), "hideWaitingImage",
		Qt::ConnectionType::DirectConnection);
	return QStringList();
}

QStringList instruments::checkSemantic(const QString& fileName, QScriptEngine* eng, QStringList& errorList)
{
	QMetaObject::invokeMethod(&ITCObject::Instance(), "showWaitingImage",
		Qt::ConnectionType::DirectConnection, Q_ARG(QString, "Завершение проверки файла \n" + fileName));

	QList<ComDataForEval> tmp_arr = XMLReader::Instance().getCommands();
	QFile file(fileName);
	if (!file.open(QIODevice::ReadOnly))
		return errorList;

	QTextStream in(&file);
	in.setCodec("utf-8");

	//sparta_grammar<std::wstring::const_iterator> spar_gram;
	int CountRow = 0;
	std::vector<Var> SymbolTable;
	int ind;	
	localSymbolTable *lst, *tmp, *tmp1;
	lst = new localSymbolTable(NULL);
	QStringList ListLocalVars;		//локальные переменные из заголовка функции
	while(!in.atEnd())
	{
		++CountRow;
		qDebug() << CountRow;
		QString qComStr		= in.readLine();
		std::wstring wComStr = qComStr.toStdWString();
		Var var;
		auto wbegin	= wComStr.begin();
		auto wend	= wComStr.end();
		int iteratorVec = 0;
		std::vector<std::wstring> vec;
		bool err = false;
		
		bool r;// = phrase_parse(wbegin, wend, spar_gram, boost::spirit::ascii::space, vec);
		if ( r && wbegin == wend )
		{
			tmp1 = lst;
			if (  QString::fromStdWString(vec[0]) == "oblOp" )
			{
				lst->Next = new localSymbolTable(lst);
				lst = lst->Next;
				if ( !ListLocalVars.isEmpty() )
				{
					for (int i = 0; i < ListLocalVars.size(); i++)
					{
						lst->SymbolTable.push_back(ListLocalVars.at(i));
					}
					ListLocalVars.clear();
				}
			}
			ListLocalVars.clear();
			if (  QString::fromStdWString(vec[0]) == "oblEnd" )
			{
				lst = lst->Prev;
				tmp = lst->Next;
				delete tmp;
			}

			std::vector<Var>::iterator ItSymbolTable;
			if ( QString::fromStdWString(vec[0]) == "VAR" ) 			// ОПЕРАТОР(); проверить такой вариант, перед тем как "переменная =" т.к. возможен выход за пределы вектора vec
			{
				
				iteratorVec = iteratorVec + 2;		// Указываем на идентификатор
				var.name = noThis( QString::fromStdWString(vec[iteratorVec+1]) );	//имя переменной
				var.type = "";
				var.value.clear();
				if (  (iteratorVec+2) >= vec.size() )	//если просто объявление
				{
					ind = findVarInTable(lst->SymbolTable, var.name);
					if (ind == -1)
						lst->SymbolTable.push_back( var );		// В таблице символов имя без типа
					else
					{
						//err = true;
						//errorList.append(QString("%1 СТРОКА : ПЕРЕОПРЕДЕЛЕНИЕ ПЕРЕМЕННОЙ: %2.").arg(CountRow).arg(var.name));
					}
					continue;
				}
				tmp = lst;
				tmp1 = lst;	//запомнили последнюю таблицу
				if (QString::fromStdWString(vec[iteratorVec+2]) == "EQ")	// Если объявление с инициализацией
				{
					ind = findVarInTable(tmp->SymbolTable, var.name);
					if( ind != -1 )
					{
						//err = true;
						//errorList.append(QString("%1 СТРОКА : ПЕРЕОПРЕДЕЛЕНИЕ ПЕРЕМЕННОЙ: %2.").arg(CountRow).arg(var.name));
						lst = tmp1;
						continue;;
					}

					iteratorVec = iteratorVec + 4;	// Тип значения
					if ( QString::fromStdWString(vec[iteratorVec]) == "массив_откр" )		// TODO запись_целое и подобные в зависимости от типа 
						var.type = "массив";
					else
					{
						if ( QString::fromStdWString(vec[iteratorVec]) == "запись" )		// если присвоение одного идентификатора другому
						{
							bool global = false;
							while(TRUE)		// Поиск в локальных
							{
								ind = findVarInTable(tmp->SymbolTable, noThis( QString::fromStdWString(vec[iteratorVec+1]) ));
								if ( ind != -1 )
									break;
								tmp = tmp->Prev;
								if (!tmp)
									break;
							}
							if ( ind != -1 )		// Нашли локальную
							{
								lst = tmp;	//сдвинули на нужную таблицу символов
							}
							else
							{
								for ( int i = 0; i < globalVars.size(); i++)		// Поиск в глобальных
								{
									if ( globalVars[i].name == noThis( QString::fromStdWString(vec[iteratorVec+1]) ) )
									{
										global = true;
										ind = i;
										break;
									}
								}								
							}
							if (ind == -1)		// Если правый идентификатор всё-таки не известен
							{
								var.type = "";		// Объявляем пустой локальный
								var.value.clear();
								lst = tmp1;
								lst->SymbolTable.push_back( var );
								continue;
							}
							else				// Если известен, объявляем
							{
								if ( global )		// если правый - глобальный
								{
									var.type		= globalVars[ind].type;
									var.value	= globalVars[ind].value;
									lst = tmp1;
									lst->SymbolTable.push_back( var );
									continue;
								}
								var.type		= lst->SymbolTable[ind].type;
								var.value	= lst->SymbolTable[ind].value;
								lst = tmp1;
								lst->SymbolTable.push_back( var );
								continue;
							}
						}
						else
							var.type = QString::fromStdWString(vec[iteratorVec]);
					}
					if (  iteratorVec + 2 >= vec.size() )	//если значения закончились
					{
						if ( QString::fromStdWString(vec[iteratorVec]) == "запись" )
						{
							var.type.push_back("запись");
							var.value.push_back( lst->SymbolTable[ind].type.toStdWString() );			// Записали тип значения
							var.value = lst->SymbolTable[ind].value;	// и само значение
						}
						else
						{
							var.value.push_back( vec[iteratorVec] );			// Записали тип значения
							var.value.push_back( vec[iteratorVec + 1] );	// и само значение
						}
						//}
						lst = tmp1;
						lst->SymbolTable.push_back( var );
						continue;
					}
					// Если значений несколько, значит массив
					while( QString::fromStdWString(vec[iteratorVec]) != "массив_закр")
					{
						if ( QString::fromStdWString(vec[iteratorVec - 2]) != "массив_закр")	//первое вхождение. Если предыдущий закр => в массиве массивов
						{
						var.value.push_back( vec[iteratorVec] );		// Записали тип значения
						var.value.push_back( vec[iteratorVec + 1] );	// и само значение
						iteratorVec = iteratorVec + 2;
						}
						if ( QString::fromStdWString(vec[iteratorVec]) == "массив_откр" )		// массив массивов
						{
							var.value.push_back( vec[iteratorVec] );		// Записали тип значения
							var.value.push_back( vec[iteratorVec + 1] );	// и само значение
							iteratorVec = iteratorVec + 2;
							while( QString::fromStdWString(vec[iteratorVec]) != "массив_закр" )
							{
								var.value.push_back( vec[iteratorVec] );		// Записали тип значения
								var.value.push_back( vec[iteratorVec + 1] );	// и само значение
								iteratorVec = iteratorVec + 2;
							}
							var.value.push_back( vec[iteratorVec] );		// Записали тип значения
							var.value.push_back( vec[iteratorVec + 1] );	// и само значение
							iteratorVec = iteratorVec + 2;
						}
						else
						{
							while( QString::fromStdWString(vec[iteratorVec]) != "массив_закр" )
							{
								var.value.push_back( vec[iteratorVec] );		// Записали тип значения
								var.value.push_back( vec[iteratorVec + 1] );	// и само значение
								iteratorVec = iteratorVec + 2;
							}
						}
					}
					var.value.push_back( vec[iteratorVec] );		// Записали тип значения
					var.value.push_back( vec[iteratorVec + 1] );	// и само значение
					lst->SymbolTable.push_back( var );
					lst = tmp1;
					continue;
				}
				
			}		//if var

			//QScriptValue find_par = Evaluator::findVar(eng->currentContext(), "");
			//if(find_par.isValid())
			QString name	= noThis( QString::fromStdWString(vec[1]) );
				
			if ( iteratorVec + 2 < vec.size() )		
				if ( QString::fromStdWString(vec[2]) == "EQ" )	//Если присвоение идентификатору
				{
					
//					QScriptValue find_par = Evaluator::findVar(tmp_eng.currentContext(), name);
//					QVariant qvar =  QScriptValueToVariant(find_par, eng);
//					QString qstr = find_par.toString();
//					err = (find_par.isValid());
					int indlst;
					tmp = lst;
					tmp1 = lst;	//запомнили последнюю таблицу
					bool localL = false;		// левый - локальный
					while(TRUE)
					{
						ind = findVarInTable(tmp->SymbolTable, name);
						if ( ind != -1 )
						{
							localL = true;
							indlst = ind;
							break;
						}
						tmp = tmp->Prev;
						if (!tmp)
							break;
					}
					bool globalL = false;		// Глобальный левый
					if ( ind == -1 )
					{
						for ( int i = 0; i < globalVars.size(); i++)
						{
							if ( globalVars[i].name == name )
							{
								globalL = true;
								ind = i;
								indlst = i;
								break;
							}
						}
					}
					if (ind == -1)		//объявление глобальной
					{
						globalL = true;
						var.name = name;
						var.type = "";
						var.value.clear();
						globalVars.append(var);
						indlst = globalVars.size() - 1;
					}
					else 
					{
						lst = tmp;	//сдвинули на нужную таблицу символов
					}
					iteratorVec = iteratorVec + 4;	//
					if ( QString::fromStdWString(vec[iteratorVec]) == "запись" )	// Если справа идентификатор
					{
						QString name2 = noThis( QString::fromStdWString(vec[iteratorVec+1]) );
						tmp = tmp1;		// последняя таблица
						bool localR = false;
						while(TRUE)		// Поиск правого в локальных 
						{
							ind = findVarInTable(tmp->SymbolTable, name2);
							if ( ind != -1 )
							{
								localR = true;
								break;
							}
							tmp = tmp->Prev;
							if (!tmp)
								break;
						}
						if ( ind != -1 )		// Правый локальный
						{
							if ( localL )		// Если левый локальный
							{
								lst->SymbolTable[indlst].type		= tmp->SymbolTable[ind].type;
								lst->SymbolTable[indlst].value	= tmp->SymbolTable[ind].value;
								lst = tmp1;
								continue;
							}
							if ( globalL )		// Если левый глобальный
							{
								globalVars[indlst].type		= tmp->SymbolTable[ind].type;
								globalVars[indlst].value	= tmp->SymbolTable[ind].value;
								lst = tmp1;
								continue;
							}
						}
						bool globalR = false;	//Глобальный правый
						if ( ind == -1 )		// Если правого нет в локальных, поиск в глобальных
						{
							for ( int i = 0; i < globalVars.size(); i++)
							{
								if ( globalVars[i].name == name2 )
								{
									globalR = true;
									ind = i;
									break;
								}
							}
						}
						if (ind != -1)		// если правый глобальный
						{
							if ( localL )		// Если левый локальный
							{
								lst->SymbolTable[indlst].type		=  globalVars[ind].type;
								lst->SymbolTable[indlst].value	=  globalVars[ind].value;
								lst = tmp1;
								continue;
							}
							if ( globalL )		// Если левый глобальный
							{
								globalVars[indlst].type		= globalVars[ind].type;
								globalVars[indlst].value	= globalVars[ind].value;
								lst = tmp1;
								continue;
							}
						}
						if ( ind == -1 )		//Если правого нет и в глобальных
						{
							if (localL)		// если левый локальный
							{
								lst->SymbolTable[indlst].type	= "";
								lst->SymbolTable[indlst].value.clear();
								lst = tmp1;
								continue;
							}
							if (globalL)		// если левый глобальный
							{
								globalVars[indlst].type	= "";
								globalVars[indlst].value.clear();
								lst = tmp1;
								continue;
							}
						}
						lst = tmp1;		//восстановили последнюю таблицу
						continue;
					}
					var.name = name;
					var.type = QString::fromStdWString(vec[iteratorVec]);
					var.value.push_back( vec[iteratorVec] );
					var.value.push_back( vec[iteratorVec + 1] );
					if (globalL)
					{
						for ( int i = 0; i < globalVars.size(); i++)
						{
							if ( globalVars[i].name == var.name )
							{
								ind = i;
								break;
							}
						}
						globalVars[ind].type = var.type;
						globalVars[ind].value = var.value;
						globalL = false;
					}
					else
					{
						lst->SymbolTable[ind] = lst->SymbolTable.back();			// удалить старую запись 
						lst->SymbolTable.resize(lst->SymbolTable.size() - 1);	// 
						lst->SymbolTable.push_back(var);				// добавить новую
					}
					lst = tmp1;		//восстановили последнюю таблицу
					continue;
				}	// if присвоение идентификатору
				
			auto oper = DialogPage_ui::find_command(name,  XMLReader::Instance().getModules());
			if (name == "ВЫВЕСТИ")		// ВЫВЕСТИ - исключение, не проверяем.
				continue;;
			if (dynamic_cast<QString*>(&oper->name))	//если нашли оператор
			{
				if (oper->params.isEmpty())
				{
					if ( vec.size() > 2 )	// если в оператор без параментр передаётся что либо
					{
						err = true;
						errorList.append(QString("%1 СТРОКА : ОПЕРАТОР: %2 НЕ ПРИНИМАЕТ ПАРАМЕТРОВ").arg(CountRow).arg(name));
						continue;
					}
				}
				else
				{
					iteratorVec = 2; //указываем на третий элемент вектора(тип первого параметра)
					for (int i = 0, end = oper->params.count(); i < end; ++i)	//проверяем параметры оператора
					{
						err = false;
						if (oper->params.value(i)->param_type == "массив")
						{
							if (  iteratorVec >= vec.size() )
							{
								err = true;
								errorList.append(QString("%1 СТРОКА : ОПЕРАТОР: %2. %3-Й ПАРАМЕТР ОЖИДАЕТСЯ %5").arg(CountRow).arg(name).arg(iteratorVec / 2).arg(oper->params.value(i)->param_type));
								break;
							}
							if ( QString::fromStdWString(vec[iteratorVec]) == "массив_откр" )
							{
								iteratorVec = checkMas(vec, iteratorVec, lst, lst->SymbolTable,  errorList, err, CountRow, name, oper->params.value(i));
								if (err)
									break;
								//iteratorVec = iteratorVec + 2;
								continue;
							}
							if ( QString::fromStdWString(vec[iteratorVec]) == "запись" )
							{
// 								ind = findVarInTable(lst->SymbolTable, QString::fromStdWString(vec[iteratorVec + 1]));
// 								if (ind == -1)	// Если идентификатора нет в таблице символов
// 								{
// 									// то проверить глобальную таблицу
// 									err = true;
// 									errorList.append(QString("%1 СТРОКА : ИДЕНТИФИКАТОР %2 НЕ ОПРЕДЕЛЁН.").arg(CountRow).arg(var.name));
// 									break;
// 								}
								bool global = false;
								tmp = lst;
								tmp1 = lst;	//запомнили последнюю таблицу
								while( TRUE )
								{
									ind = findVarInTable(tmp->SymbolTable, noThis( QString::fromStdWString(vec[iteratorVec+1]) ) );
									if ( ind != -1 )
										break;
									tmp = tmp->Prev;
									if (!tmp)
										break;
								}
								if ( ind != -1 )		// Если нашли в локальных
								{
									lst = tmp;	//сдвинули на нужную таблицу символов
								}
								else			// Ищем в глобальных
								{
									for ( int i = 0; i < globalVars.size(); i++)
									{
										if ( globalVars[i].name == noThis( QString::fromStdWString(vec[iteratorVec+1]) ) )
										{
											global = true;
											ind = i;
											break;
										}
									}
								}
								if ( ind == -1 )		//		Если не нашли идентификатор и в глобальных, то пропускаем, тип всё норм
								{
									lst = tmp1;		// восстановили последнюю таблицу
								//	iteratorVec = iteratorVec + 2;
									continue;
								}
								if (global)
								{
									if ( globalVars[ind].type == "" )		// Если пусто
									{
									//	iteratorVec = iteratorVec + 2;	// типа норм
										lst = tmp1;
										continue;
									}
									if ( globalVars[ind].type != "массив" )		// Если не совпадают
									{
										err = true;
										errorList.append(QString("%1 СТРОКА : ОПЕРАТОР: %2. %3-Й ПАРАМЕТР %4. ОЖИДАЕТСЯ %5").arg(CountRow).arg(name).arg(iteratorVec / 2).arg( globalVars[ind].type ).arg(oper->params.value(i)->param_type));
										break;
									}
									checkGlobalMas(ind, errorList, err, CountRow, name, oper->params.value(i));
									if (err)
										break;
								}
									
								if ( lst->SymbolTable[ind].type != "массив" )
								{
									err = true;
									errorList.append(QString("%1 СТРОКА : ОПЕРАТОР: %2. %3-Й ПАРАМЕТР %4. ОЖИДАЕТСЯ %5").arg(CountRow).arg(name).arg(iteratorVec / 2).arg( lst->SymbolTable[ind].type ).arg(oper->params.value(i)->param_type));
									break;
								}
								checkMas(lst->SymbolTable[ind].value, 0, lst, lst->SymbolTable, errorList, err, CountRow, name, oper->params.value(i));
								if (err)
									break;
							}
							if ( QString::fromStdWString(vec[iteratorVec]) != "массив" && QString::fromStdWString(vec[iteratorVec]) != "запись" )
							{
								err = true;
								errorList.append(QString("%1 СТРОКА : ОПЕРАТОР: %2. %3-Й ПАРАМЕТР %4. ОЖИДАЕТСЯ %5").arg(CountRow).arg(name).arg(iteratorVec / 2).arg( QString::fromStdWString(vec[iteratorVec]) ).arg(oper->params.value(i)->param_type));
								break;
							}

						}
						else //if массив
						{
							if (err) 
								break;
							if  ( iteratorVec >= vec.size() ) //если токены закончились раньше, чем параметры оператора
							{
								if (oper->params.value(i)->default_value != "")	// если параметры по умолчанию - всё ок, заканчиваем
									break;
								errorList.append(QString("%1 СТРОКА : ОПЕРАТОР: %2. ОЖИДАЕТСЯ %3-Й ПАРАМЕТР: %4").arg(CountRow).arg(name).arg(i + 1).arg(oper->params.value(i)->param_type));
								break;
							}
							if ( QString::fromStdWString(vec[iteratorVec]) != oper->params.value(i)->param_type)
							{
								if ( QString::fromStdWString(vec[iteratorVec]) == "запись" )		//Если переменная
								{
									bool global = false;
									tmp = lst;
									tmp1 = lst;	//запомнили последнюю таблицу
									while( TRUE )
									{
										ind = findVarInTable(tmp->SymbolTable, noThis( QString::fromStdWString(vec[iteratorVec+1]) ) );
										if ( ind != -1 )
											break;
										tmp = tmp->Prev;
										if (!tmp)
											break;
									}
									if ( ind != -1 )		// Если нашли в локальных
									{
										lst = tmp;	//сдвинули на нужную таблицу символов
									}
									else			// Ищем в глобальных
									{
										for ( int i = 0; i < globalVars.size(); i++)
										{
											if ( globalVars[i].name == noThis( QString::fromStdWString(vec[iteratorVec+1]) ) )
											{
												global = true;
												ind = i;
												break;
											}
										}
									}
									if ( ind == -1 )		//		Если не нашли идентификатор и в глобальных, то пропускаем, тип всё норм
									{
										lst = tmp1;		// восстановили последнюю таблицу
										// Если пришла запись, вместо строки
										if ( oper->params.value(i)->param_type.section("_", 0, 0, QString::SectionIncludeTrailingSep) == "запись_")	//так же для остальных типов
										{
											errorList.append(QString("%1 СТРОКА : НЕСООТВЕТСТВИЕ ПАРАМЕТРОВ ОПЕРАТОРА: %2. %3-Й ПАРАМЕТР %4. ОЖИДАЕТСЯ %5").arg(CountRow).arg(name).arg(i + 1).arg(QString::fromStdWString(vec[iteratorVec])).arg(oper->params.value(i)->param_type));
											break;;
										}

										if  ( iteratorVec + 2 < vec.size() )	// если обращение к элементу массива
											if ( (QString::fromStdWString(vec[iteratorVec + 2]) == "эл_массив_откр") )
												iteratorVec = iteratorVec + 6;
										iteratorVec = iteratorVec + 2;
										continue;
									}
									if (global)
									{
										if ( globalVars[ind].type == "" )		// Елси пусто
										{
											iteratorVec = iteratorVec + 2;	// типа норм
											lst = tmp1;
											continue;
										}
										if ( globalVars[ind].type != oper->params.value(i)->param_type )		// Если не совпадают
										{
											if ( globalVars[ind].type == "целое" && oper->params.value(i)->param_type == "вещественное" )
											{
												if (!limitsValue(globalVars[ind].type,  QString::fromStdWString(globalVars[ind].value.at(1)), oper->params.value(i)))	//проверка на граничные значения
												{
													errorList.append(QString("%1 СТРОКА : ОПЕРАТОР: %2. %3-Й АРГУМЕНТ НЕ СООТВЕТСТВУЕТ ДОПУСТИМЫМ ЗНАЧЕНИЯМ").arg(CountRow).arg(name).arg(iteratorVec / 2));
													lst = tmp1;		// восстановили последнюю таблицу
													break;
												}
												lst = tmp1;
												iteratorVec = iteratorVec + 2;
												continue;
											}
											if  ( iteratorVec + 6 < vec.size() ) 
												if ( (globalVars[ind].type == "массив") && (QString::fromStdWString(vec[iteratorVec + 2]) == "эл_массив_откр") )
												{
													QString qstr = QString::fromStdWString(vec[iteratorVec + 5]); 
													int num		= qstr.toInt();
													num++;	// номер передоваемого элемента массива
													int numMas	= (globalVars[ind].value.size() - 4) / 2;	// Количество элементов массива
													if (num > numMas)		// Выход за пределы
													{
														errorList.append(QString("%1 СТРОКА : ОПЕРАТОР: %2. %3-Й ПАРАМЕТР. ВЫХОД ЗА ПРЕДЕЛЫ МАССИВА %4.").arg(CountRow).arg(name).arg(i + 1).arg(globalVars[ind].name));
														lst = tmp1;		// восстановили последнюю таблицу
														break;
													}

													if ( QString::fromStdWString(globalVars[ind].value.at(num * 2)) != oper->params.value(i)->param_type)	
													{
														if ( QString::fromStdWString(globalVars[ind].value.at(num * 2)) == "целое" && oper->params.value(i)->param_type == "вещественное")
														{
														}
														else
														{
															errorList.append(QString("%1 СТРОКА : НЕСООТВЕТСТВИЕ ПАРАМЕТРОВ ОПЕРАТОРА: %2. %3-Й ПАРАМЕТР %4. ОЖИДАЕТСЯ %5").arg(CountRow).arg(name).arg(i + 1).arg(QString::fromStdWString(globalVars[ind].value.at(num * 2))).arg(oper->params.value(i)->param_type));
															lst = tmp1;		// восстановили последнюю таблицу
															break;
														}
													}
													if (!limitsValue( QString::fromStdWString(globalVars[ind].value.at(num * 2)),  QString::fromStdWString(globalVars[ind].value.at(num * 2 + 1)), oper->params.value(i)))
													{
														errorList.append(QString("%1 СТРОКА : ОПЕРАТОР: %2. %3-Й АРГУМЕНТ НЕ СООТВЕТСТВУЕТ ДОПУСТИМЫМ ЗНАЧЕНИЯМ").arg(CountRow).arg(name).arg(iteratorVec / 2));
														lst = tmp1;		// восстановили последнюю таблицу
														break;
													}
													lst = tmp1;
													iteratorVec = iteratorVec + 8;
													continue;
												}
											errorList.append(QString("%1 СТРОКА : НЕСООТВЕТСТВИЕ ПАРАМЕТРОВ ОПЕРАТОРА: %2. %3-Й ПАРАМЕТР %4: ОЖИДАЕТСЯ %5").arg(CountRow).arg(name).arg(i + 1).arg(globalVars[ind].type).arg(oper->params.value(i)->param_type));
											lst = tmp1;		// восстановили последнюю таблицу
											break;
										}
										iteratorVec = iteratorVec + 2;
										lst = tmp1;
										continue;
									}
									if ( lst->SymbolTable[ind].type != oper->params.value(i)->param_type )
									{
										if (lst->SymbolTable[ind].type == "")	// Если типа нет, проверку пропускаем
										{
											lst = tmp1;		// восстановили последнюю таблицу
											iteratorVec = iteratorVec + 2;
											continue;
										}
										if ( lst->SymbolTable[ind].type == "массив" && oper->params.value(i)->param_type == "массив" )	
										{
											checkMas(lst->SymbolTable[ind].value, 0, lst, lst->SymbolTable, errorList, err, CountRow, name, oper->params.value(i));
											if (err)
											{
												lst = tmp1;		// восстановили последнюю таблицу
												break;
											}
										}

										if ( lst->SymbolTable[ind].type == "целое" && oper->params.value(i)->param_type == "вещественное" )
										{
											if (!limitsValue(lst->SymbolTable[ind].type,  QString::fromStdWString(lst->SymbolTable[ind].value.at(1)), oper->params.value(i)))	//проверка на граничные значения
											{
												errorList.append(QString("%1 СТРОКА : ОПЕРАТОР: %2. %3-Й АРГУМЕНТ НЕ СООТВЕТСТВУЕТ ДОПУСТИМЫМ ЗНАЧЕНИЯМ").arg(CountRow).arg(name).arg(iteratorVec / 2));
												lst = tmp1;		// восстановили последнюю таблицу
												break;
											}
											lst = tmp1;
											iteratorVec = iteratorVec + 2;
											continue;
										}
										if  ( iteratorVec + 6 < vec.size() ) 
											if ( (lst->SymbolTable[ind].type == "массив") && (QString::fromStdWString(vec[iteratorVec + 2]) == "эл_массив_откр") )
											{
												QString qstr = QString::fromStdWString(vec[iteratorVec + 5]); 
												int num		= qstr.toInt();
												num++;	// номер передоваемого элемента массива
												int numMas	= (lst->SymbolTable[ind].value.size() - 4) / 2;	// Количество элементов массива
												if (num > numMas)		// Выход за пределы
												{
													errorList.append(QString("%1 СТРОКА : ОПЕРАТОР: %2. %3-Й ПАРАМЕТР. ВЫХОД ЗА ПРЕДЕЛЫ МАССИВА %4.").arg(CountRow).arg(name).arg(i + 1).arg(lst->SymbolTable[ind].name));
													lst = tmp1;		// восстановили последнюю таблицу
													break;
												}
											
												if ( QString::fromStdWString(lst->SymbolTable[ind].value.at(num * 2)) != oper->params.value(i)->param_type)	
												{
													if ( QString::fromStdWString(lst->SymbolTable[ind].value.at(num * 2)) == "целое" && oper->params.value(i)->param_type == "вещественное")
													{
													}
													else
													{
														errorList.append(QString("%1 СТРОКА : НЕСООТВЕТСТВИЕ ПАРАМЕТРОВ ОПЕРАТОРА: %2. %3-Й ПАРАМЕТР %4. ОЖИДАЕТСЯ %5").arg(CountRow).arg(name).arg(i + 1).arg(QString::fromStdWString(lst->SymbolTable[ind].value.at(num * 2))).arg(oper->params.value(i)->param_type));
														lst = tmp1;		// восстановили последнюю таблицу
														break;
													}
												}
												if (!limitsValue( QString::fromStdWString(lst->SymbolTable[ind].value.at(num * 2)),  QString::fromStdWString(lst->SymbolTable[ind].value.at(num * 2 + 1)), oper->params.value(i)))
												{
													errorList.append(QString("%1 СТРОКА : ОПЕРАТОР: %2. %3-Й АРГУМЕНТ НЕ СООТВЕТСТВУЕТ ДОПУСТИМЫМ ЗНАЧЕНИЯМ").arg(CountRow).arg(name).arg(iteratorVec / 2));
													lst = tmp1;		// восстановили последнюю таблицу
													break;
												}
												lst = tmp1;
												iteratorVec = iteratorVec + 8;
												continue;
											}
										
										errorList.append(QString("%1 СТРОКА : НЕСООТВЕТСТВИЕ ПАРАМЕТРОВ ОПЕРАТОРА: %2. %3-Й ПАРАМЕТР %4. ОЖИДАЕТСЯ %5").arg(CountRow).arg(name).arg(i + 1).arg(lst->SymbolTable[ind].type).arg(oper->params.value(i)->param_type));
										lst = tmp1;		// восстановили последнюю таблицу
										break;
									}
									if (!limitsValue(lst->SymbolTable[ind].type,  QString::fromStdWString(lst->SymbolTable[ind].value.at(1)), oper->params.value(i)))	//проверка на граничные значения
									{
										errorList.append(QString("%1 СТРОКА : ОПЕРАТОР: %2. %3-Й АРГУМЕНТ НЕ СООТВЕТСТВУЕТ ДОПУСТИМЫМ ЗНАЧЕНИЯМ").arg(CountRow).arg(name).arg(iteratorVec / 2));
										lst = tmp1;		// восстановили последнюю таблицу
										break;
									}
									iteratorVec = iteratorVec + 2;
									lst = tmp1;		// восстановили последнюю таблицу
									continue;
								}		// if запись

								if ( QString::fromStdWString(vec[iteratorVec]) == "строка" &&  oper->params.value(i)->param_type.section("_", 0, 0, QString::SectionIncludeTrailingSep) == "запись_")	//так же для остальных типов
								{
									// Если пришла строка, а нужно запись_<тип>, то ок. В идеале надо проверить наличие идентификатора в пришедшей строке, но т.к. не могу знать обовсех идентификаторах, так что ОК.
									lst = tmp1;
									iteratorVec = iteratorVec + 2;
									continue;

								}

								if (QString::fromStdWString(vec[iteratorVec]) == "целое" && oper->params.value(i)->param_type == "вещественное" )
								{
									if (!limitsValue(QString::fromStdWString(vec[iteratorVec]), QString::fromStdWString(vec[iteratorVec+1]), oper->params.value(i)))	//проверка на граничные значения
									{
										errorList.append(QString("%1 СТРОКА : ОПЕРАТОР: %2. %3-Й АРГУМЕНТ НЕ СООТВЕТСТВУЕТ ДОПУСТИМЫМ ЗНАЧЕНИЯМ").arg(CountRow).arg(name).arg(iteratorVec / 2));
										break;
									}
									lst = tmp1;
									iteratorVec = iteratorVec + 2;
									continue;
								}
								errorList.append(QString("%1 СТРОКА : НЕСООТВЕТСТВИЕ ПАРАМЕТРОВ ОПЕРАТОРА: %2. %3-Й ПАРАМЕТР %4. ОЖИДАЕТСЯ %5").arg(CountRow).arg(name).arg(iteratorVec / 2).arg(QString::fromStdWString(vec[iteratorVec])).arg(oper->params.value(i)->param_type));
								lst = tmp1;
								iteratorVec = iteratorVec + 2;
								break;
							}


							if (!limitsValue(QString::fromStdWString(vec[iteratorVec]), QString::fromStdWString(vec[iteratorVec+1]), oper->params.value(i)))	//проверка на граничные значения
							{
								errorList.append(QString("%1 СТРОКА : ОПЕРАТОР: %2. %3-Й АРГУМЕНТ НЕ СООТВЕТСТВУЕТ ДОПУСТИМЫМ ЗНАЧЕНИЯМ").arg(CountRow).arg(name).arg(iteratorVec / 2));
								break;
							}
							lst = tmp1;
							iteratorVec = iteratorVec + 2;
							
						}//if массив else
					}//for params.count
				}// if !params.isEmpty()

			}// if нашли оператор

		}

		if (vec.size() > 5)
		{
			if ( QString::fromStdWString(vec[2]) == "function" )
			{
				iteratorVec = 5;
				while ( iteratorVec <= vec.size() )
				{
					ListLocalVars << QString::fromStdWString(vec[iteratorVec]);
					iteratorVec = iteratorVec + 2;
				}
			}
			else
				if ( QString::fromStdWString(vec[5]) == "function" )
				{
					iteratorVec = 7;
					while ( iteratorVec <= vec.size() )
					{
						ListLocalVars << QString::fromStdWString(vec[iteratorVec]);
						iteratorVec = iteratorVec + 2;
					}
				}
		}
		
	}
	delete lst;
	file.close();
	return errorList;
}

QStringList instruments::checkSemantic2(const QString& fileName, QScriptEngine* eng, QStringList& errorList)
{
	try
	{
		QMetaObject::invokeMethod(&ITCObject::Instance(), "showWaitingImage",
			Qt::ConnectionType::DirectConnection, Q_ARG(QString, "Завершение проверки файла \n" + fileName));

		QList<ComDataForEval> tmp_arr = XMLReader::Instance().getCommands();
		QFile file(fileName);
		if (!file.open(QIODevice::ReadOnly))
			return errorList;

		QTextStream in(&file);
		in.setCodec("utf-8");

		//sparta_grammar<std::wstring::const_iterator> spar_gram;
		//skip_grammar<std::wstring::const_iterator> skip;
		int CountRow = 0;
		std::vector<Var> SymbolTable;
		int ind;
		localSymbolTable *lst, *tmp, *tmp1;
		lst = new localSymbolTable(NULL);
		QStringList ListLocalVars;		//локальные переменные из заголовка функции
		bool comments = false;
		while (!in.atEnd())
		{
			++CountRow;
			qDebug() << CountRow;
			QString qComStr = in.readLine();
			qComStr.remove("«");
			qComStr.remove("»");
			std::wstring wComStr = qComStr.toStdWString();
			Var var;
			auto wbegin = wComStr.begin();
			auto wend = wComStr.end();
			int iteratorVec = 0;
			std::vector<std::wstring> vec;
			bool err = false;
			//qi::rule<decltype(wbegin)> Skipper = boost::spirit::qi::space | boost::spirit::repository::confix("/*", "*/")[*(qi::char_ - "*/")] | boost::spirit::repository::confix("//", qi::eol)[*(qi::char_ - qi::eol)];
			//sparta_grammar<decltype(wbegin), decltype(Skipper)> spar_gram;
			sparta_grammar<decltype(wbegin)> spar_gram;
			skip_grammar<decltype(wbegin)> Skipper;
			bool r = phrase_parse(wbegin, wend, spar_gram, Skipper, vec);
			if (r && wbegin == wend)
			{
				if (QString::fromStdWString(vec[0]) == "commOp")
				{
					comments = true;
					continue;
				}

				if (QString::fromStdWString(vec[0]) == "commClos")
				{
					comments = false;
					continue;
				}

				if (comments)	// если закомментированная строка
					continue;	// пропускаем

				tmp1 = lst;
				if (QString::fromStdWString(vec[0]) == "oblOp")
				{
				
				}
				ListLocalVars.clear();
				if (QString::fromStdWString(vec[0]) == "oblEnd")
				{
				
				}

				std::vector<Var>::iterator ItSymbolTable;
				if (QString::fromStdWString(vec[0]) == "VAR") 			// ОПЕРАТОР(); проверить такой вариант, перед тем как "переменная =" т.к. возможен выход за пределы вектора vec
				{

					iteratorVec = iteratorVec + 2;		// Указываем на идентификатор
					var.name = noThis(QString::fromStdWString(vec[iteratorVec + 1]));	//имя переменной
					var.type = "";
					var.value.clear();
					if ((iteratorVec + 2) >= vec.size())	//если просто объявление
					{
						ind = findVarInTable(lst->SymbolTable, var.name);
						if (ind == -1)
							lst->SymbolTable.push_back(var);		// В таблице символов имя без типа
						else
						{
							//err = true;
							//errorList.append(QString("%1 СТРОКА : ПЕРЕОПРЕДЕЛЕНИЕ ПЕРЕМЕННОЙ: %2.").arg(CountRow).arg(var.name));
						}
						continue;
					}
					tmp = lst;
					tmp1 = lst;	//запомнили последнюю таблицу
					if (QString::fromStdWString(vec[iteratorVec + 2]) == "EQ")	// Если объявление с инициализацией
					{
						ind = findVarInTable(tmp->SymbolTable, var.name);
						if (ind != -1)
						{
							//err = true;
							//errorList.append(QString("%1 СТРОКА : ПЕРЕОПРЕДЕЛЕНИЕ ПЕРЕМЕННОЙ: %2.").arg(CountRow).arg(var.name));
							lst = tmp1;
							continue;;
						}

						iteratorVec = iteratorVec + 4;	// Тип значения
						if (QString::fromStdWString(vec[iteratorVec]) == "массив_откр")		// TODO запись_целое и подобные в зависимости от типа 
							var.type = "массив";
						else
						{
							if (QString::fromStdWString(vec[iteratorVec]) == "запись")		// если присвоение одного идентификатора другому
							{
								bool global = false;
								while (TRUE)		// Поиск в локальных
								{
									ind = findVarInTable(tmp->SymbolTable, noThis(QString::fromStdWString(vec[iteratorVec + 1])));
									if (ind != -1)
										break;
									tmp = tmp->Prev;
									if (!tmp)
										break;
								}
								if (ind != -1)		// Нашли локальную
								{
									lst = tmp;	//сдвинули на нужную таблицу символов
								}
								else
								{
									for (int i = 0; i < globalVars.size(); i++)		// Поиск в глобальных
									{
										if (globalVars[i].name == noThis(QString::fromStdWString(vec[iteratorVec + 1])))
										{
											global = true;
											ind = i;
											break;
										}
									}
								}
								if (ind == -1)		// Если правый идентификатор всё-таки не известен
								{
									var.type = "";		// Объявляем пустой локальный
									var.value.clear();
									lst = tmp1;
									lst->SymbolTable.push_back(var);
									continue;
								}
								else				// Если известен, объявляем
								{
									if (global)		// если правый - глобальный
									{
										var.type = globalVars[ind].type;
										var.value = globalVars[ind].value;
										lst = tmp1;
										lst->SymbolTable.push_back(var);
										continue;
									}
									var.type = lst->SymbolTable[ind].type;
									var.value = lst->SymbolTable[ind].value;
									lst = tmp1;
									lst->SymbolTable.push_back(var);
									continue;
								}
							}
							else
								var.type = QString::fromStdWString(vec[iteratorVec]);
						}
						if (iteratorVec + 2 >= vec.size())	//если значения закончились
						{
							if (QString::fromStdWString(vec[iteratorVec]) == "запись")
							{
								var.type.push_back("запись");
								var.value.push_back(lst->SymbolTable[ind].type.toStdWString());			// Записали тип значения
								var.value = lst->SymbolTable[ind].value;	// и само значение
							}
							else
							{
								var.value.push_back(vec[iteratorVec]);			// Записали тип значения
								var.value.push_back(vec[iteratorVec + 1]);	// и само значение
							}
							//}
							lst = tmp1;
							lst->SymbolTable.push_back(var);
							continue;
						}
						// Если значений несколько, значит массив
						if (iteratorVec >= vec.size())
							continue;
						while (QString::fromStdWString(vec[iteratorVec]) != "массив_закр")
						{
							if (QString::fromStdWString(vec[iteratorVec - 2]) != "массив_закр")	//первое вхождение. Если предыдущий закр => в массиве массивов
							{
								var.value.push_back(vec[iteratorVec]);		// Записали тип значения
								var.value.push_back(vec[iteratorVec + 1]);	// и само значение
								iteratorVec = iteratorVec + 2;
								if (iteratorVec >= vec.size())
									err = true;
							}
							if (err)
								break;
							if (QString::fromStdWString(vec[iteratorVec]) == "массив_откр")		// массив массивов
							{
								var.value.push_back(vec[iteratorVec]);		// Записали тип значения
								var.value.push_back(vec[iteratorVec + 1]);	// и само значение
								iteratorVec = iteratorVec + 2;
								if (iteratorVec >= vec.size())
								{
									err = true;
									break;
								}
								while (QString::fromStdWString(vec[iteratorVec]) != "массив_закр")
								{
									var.value.push_back(vec[iteratorVec]);		// Записали тип значения
									var.value.push_back(vec[iteratorVec + 1]);	// и само значение
									iteratorVec = iteratorVec + 2;
									if (iteratorVec >= vec.size())
									{
										err = true;
										break;
									}
								}
								var.value.push_back(vec[iteratorVec]);		// Записали тип значения
								var.value.push_back(vec[iteratorVec + 1]);	// и само значение
								iteratorVec = iteratorVec + 2;
								if (iteratorVec >= vec.size())
								{
									err = true;
									break;
								}
							}
							else
							{
								while (QString::fromStdWString(vec[iteratorVec]) != "массив_закр")
								{
									var.value.push_back(vec[iteratorVec]);		// Записали тип значения
									var.value.push_back(vec[iteratorVec + 1]);	// и само значение
									iteratorVec = iteratorVec + 2;
									if (iteratorVec >= vec.size())
									{
										err = true;
										break;
									}
								}
							}
							if (iteratorVec >= vec.size())
							{
								err = true;
								break;
							}
						}
						if (err)
							continue;
						var.value.push_back(vec[iteratorVec]);		// Записали тип значения
						var.value.push_back(vec[iteratorVec + 1]);	// и само значение
						lst->SymbolTable.push_back(var);
						lst = tmp1;
						continue;
					}

				}		//if var

				//QScriptValue find_par = Evaluator::findVar(eng->currentContext(), "");
				//if(find_par.isValid())
				QString name = noThis(QString::fromStdWString(vec[1]));

				if (iteratorVec + 2 < vec.size())
				if (QString::fromStdWString(vec[2]) == "EQ")	//Если присвоение идентификатору
				{

					//					QScriptValue find_par = Evaluator::findVar(tmp_eng.currentContext(), name);
					//					QVariant qvar =  QScriptValueToVariant(find_par, eng);
					//					QString qstr = find_par.toString();
					//					err = (find_par.isValid());
					int indlst;
					tmp = lst;
					tmp1 = lst;	//запомнили последнюю таблицу
					bool localL = false;		// левый - локальный
					while (TRUE)
					{
						ind = findVarInTable(tmp->SymbolTable, name);
						if (ind != -1)
						{
							localL = true;
							indlst = ind;
							break;
						}
						tmp = tmp->Prev;
						if (!tmp)
							break;
					}
					bool globalL = false;		// Глобальный левый
					if (ind == -1)
					{
						for (int i = 0; i < globalVars.size(); i++)
						{
							if (globalVars[i].name == name)
							{
								globalL = true;
								ind = i;
								indlst = i;
								break;
							}
						}
					}
					if (ind == -1)		//объявление глобальной
					{
						globalL = true;
						var.name = name;
						var.type = "";
						var.value.clear();
						globalVars.append(var);
						indlst = globalVars.size() - 1;
					}
					else
					{
						lst = tmp;	//сдвинули на нужную таблицу символов
					}
					iteratorVec = iteratorVec + 4;	//
					if (QString::fromStdWString(vec[iteratorVec]) == "запись")	// Если справа идентификатор
					{
						QString name2 = noThis(QString::fromStdWString(vec[iteratorVec + 1]));
						tmp = tmp1;		// последняя таблица
						bool localR = false;
						while (TRUE)		// Поиск правого в локальных 
						{
							ind = findVarInTable(tmp->SymbolTable, name2);
							if (ind != -1)
							{
								localR = true;
								break;
							}
							tmp = tmp->Prev;
							if (!tmp)
								break;
						}
						if (ind != -1)		// Правый локальный
						{
							if (localL)		// Если левый локальный
							{
								lst->SymbolTable[indlst].type = tmp->SymbolTable[ind].type;
								lst->SymbolTable[indlst].value = tmp->SymbolTable[ind].value;
								lst = tmp1;
								continue;
							}
							if (globalL)		// Если левый глобальный
							{
								globalVars[indlst].type = tmp->SymbolTable[ind].type;
								globalVars[indlst].value = tmp->SymbolTable[ind].value;
								lst = tmp1;
								continue;
							}
						}
						bool globalR = false;	//Глобальный правый
						if (ind == -1)		// Если правого нет в локальных, поиск в глобальных
						{
							for (int i = 0; i < globalVars.size(); i++)
							{
								if (globalVars[i].name == name2)
								{
									globalR = true;
									ind = i;
									break;
								}
							}
						}
						if (ind != -1)		// если правый глобальный
						{
							if (localL)		// Если левый локальный
							{
								lst->SymbolTable[indlst].type = globalVars[ind].type;
								lst->SymbolTable[indlst].value = globalVars[ind].value;
								lst = tmp1;
								continue;
							}
							if (globalL)		// Если левый глобальный
							{
								globalVars[indlst].type = globalVars[ind].type;
								globalVars[indlst].value = globalVars[ind].value;
								lst = tmp1;
								continue;
							}
						}
						if (ind == -1)		//Если правого нет и в глобальных
						{
							if (localL)		// если левый локальный
							{
								lst->SymbolTable[indlst].type = "";
								lst->SymbolTable[indlst].value.clear();
								lst = tmp1;
								continue;
							}
							if (globalL)		// если левый глобальный
							{
								globalVars[indlst].type = "";
								globalVars[indlst].value.clear();
								lst = tmp1;
								continue;
							}
						}
						lst = tmp1;		//восстановили последнюю таблицу
						continue;
					}
					var.name = name;
					var.type = QString::fromStdWString(vec[iteratorVec]);
					var.value.push_back(vec[iteratorVec]);
					var.value.push_back(vec[iteratorVec + 1]);
					if (globalL)
					{
						for (int i = 0; i < globalVars.size(); i++)
						{
							if (globalVars[i].name == var.name)
							{
								ind = i;
								break;
							}
						}
						globalVars[ind].type = var.type;
						globalVars[ind].value = var.value;
						globalL = false;
					}
					else
					{
						lst->SymbolTable[ind] = lst->SymbolTable.back();			// удалить старую запись 
						lst->SymbolTable.resize(lst->SymbolTable.size() - 1);	// 
						lst->SymbolTable.push_back(var);				// добавить новую
					}
					lst = tmp1;		//восстановили последнюю таблицу
					continue;
				}	// if присвоение идентификатору

				auto oper = DialogPage_ui::find_command(name, XMLReader::Instance().getModules());
				if (name == "ВЫВЕСТИ")		// ВЫВЕСТИ - исключение, не проверяем.
					continue;;
				if (dynamic_cast<QString*>(&oper->name))	//если нашли оператор
				{
					if (oper->params.isEmpty())
					{
						if (vec.size() > 2)	// если в оператор без параментр передаётся что либо
						{
							err = true;
							errorList.append(QString("%1 СТРОКА : ОПЕРАТОР: %2 НЕ ПРИНИМАЕТ ПАРАМЕТРОВ").arg(CountRow).arg(name));
							continue;
						}
					}
					else
					{
						iteratorVec = 2; //указываем на третий элемент вектора(тип первого параметра)
						for (int i = 0, end = oper->params.count(); i < end; ++i)	//проверяем параметры оператора
						{
							err = false;
							if (oper->params.value(i)->param_type == "массив")
							{
								if (iteratorVec >= vec.size())
								{
									err = true;
									errorList.append(QString("%1 СТРОКА : ОПЕРАТОР: %2. %3-Й ПАРАМЕТР ОЖИДАЕТСЯ %5").arg(CountRow).arg(name).arg(iteratorVec / 2).arg(oper->params.value(i)->param_type));
									break;
								}
								if (QString::fromStdWString(vec[iteratorVec]) == "массив_откр")
								{
									iteratorVec = checkMas(vec, iteratorVec, lst, lst->SymbolTable, errorList, err, CountRow, name, oper->params.value(i));
									if (err)
										break;
									//iteratorVec = iteratorVec + 2;
									continue;
								}
								if (QString::fromStdWString(vec[iteratorVec]) == "запись")
								{
									// 								ind = findVarInTable(lst->SymbolTable, QString::fromStdWString(vec[iteratorVec + 1]));
									// 								if (ind == -1)	// Если идентификатора нет в таблице символов
									// 								{
									// 									// то проверить глобальную таблицу
									// 									err = true;
									// 									errorList.append(QString("%1 СТРОКА : ИДЕНТИФИКАТОР %2 НЕ ОПРЕДЕЛЁН.").arg(CountRow).arg(var.name));
									// 									break;
									// 								}
									//bool global = false;
									//tmp = lst;
									//tmp1 = lst;	//запомнили последнюю таблицу
									//while (TRUE)
									//{
									//	ind = findVarInTable(tmp->SymbolTable, noThis(QString::fromStdWString(vec[iteratorVec + 1])));
									//	if (ind != -1)
									//		break;
									//	tmp = tmp->Prev;
									//	if (!tmp)
									//		break;
									//}
									//if (ind != -1)		// Если нашли в локальных
									//{
									//	lst = tmp;	//сдвинули на нужную таблицу символов
									//}
									//else			// Ищем в глобальных
									//{
									//	for (int i = 0; i < globalVars.size(); i++)
									//	{
									//		if (globalVars[i].name == noThis(QString::fromStdWString(vec[iteratorVec + 1])))
									//		{
									//			global = true;
									//			ind = i;
									//			break;
									//		}
									//	}
									//}
									//if (ind == -1)		//		Если не нашли идентификатор и в глобальных, то пропускаем, тип всё норм
									//{
									//	lst = tmp1;		// восстановили последнюю таблицу
									//	//	iteratorVec = iteratorVec + 2;
									//	continue;
									//}
									//if (global)
									//{
									//	if (globalVars[ind].type == "")		// Если пусто
									//	{
									//		//	iteratorVec = iteratorVec + 2;	// типа норм
									//		lst = tmp1;
									//		continue;
									//	}
									//	if (globalVars[ind].type != "массив")		// Если не совпадают
									//	{
									//		err = true;
									//		errorList.append(QString("%1 СТРОКА : ОПЕРАТОР: %2. %3-Й ПАРАМЕТР %4. ОЖИДАЕТСЯ %5").arg(CountRow).arg(name).arg(iteratorVec / 2).arg(globalVars[ind].type).arg(oper->params.value(i)->param_type));
									//		break;
									//	}
									//	checkGlobalMas(ind, errorList, err, CountRow, name, oper->params.value(i));
									//	if (err)
									//		break;
									//}

									//if (lst->SymbolTable[ind].type != "массив")
									//{
									//	err = true;
									//	errorList.append(QString("%1 СТРОКА : ОПЕРАТОР: %2. %3-Й ПАРАМЕТР %4. ОЖИДАЕТСЯ %5").arg(CountRow).arg(name).arg(iteratorVec / 2).arg(lst->SymbolTable[ind].type).arg(oper->params.value(i)->param_type));
									//	break;
									//}
									//checkMas(lst->SymbolTable[ind].value, 0, lst, lst->SymbolTable, errorList, err, CountRow, name, oper->params.value(i));
									//if (err)
									//	break;
									iteratorVec += 2;
									continue;
								}
								if (QString::fromStdWString(vec[iteratorVec]) != "массив" && QString::fromStdWString(vec[iteratorVec]) != "запись")
								{
									err = true;
									errorList.append(QString("%1 СТРОКА : ОПЕРАТОР: %2. %3-Й ПАРАМЕТР %4. ОЖИДАЕТСЯ %5").arg(CountRow).arg(name).arg(iteratorVec / 2).arg(QString::fromStdWString(vec[iteratorVec])).arg(oper->params.value(i)->param_type));
									break;
								}

							}
							else //if массив
							{
								if (err)
									break;
								if (iteratorVec >= vec.size()) //если токены закончились раньше, чем параметры оператора
								{
									if (oper->params.value(i)->default_value != "")	// если параметры по умолчанию - всё ок, заканчиваем
										break;
									errorList.append(QString("%1 СТРОКА : ОПЕРАТОР: %2. ОЖИДАЕТСЯ %3-Й ПАРАМЕТР: %4").arg(CountRow).arg(name).arg(i + 1).arg(oper->params.value(i)->param_type));
									break;
								}
								if (QString::fromStdWString(vec[iteratorVec]) != oper->params.value(i)->param_type)
								{
									if (QString::fromStdWString(vec[iteratorVec]) == "запись")		//Если переменная
									{
										//bool global = false;
										//tmp = lst;
										//tmp1 = lst;	//запомнили последнюю таблицу
										//while (TRUE)
										//{
										//	ind = findVarInTable(tmp->SymbolTable, noThis(QString::fromStdWString(vec[iteratorVec + 1])));
										//	if (ind != -1)
										//		break;
										//	tmp = tmp->Prev;
										//	if (!tmp)
										//		break;
										//}
										//if (ind != -1)		// Если нашли в локальных
										//{
										//	lst = tmp;	//сдвинули на нужную таблицу символов
										//}
										//else			// Ищем в глобальных
										//{
										//	for (int i = 0; i < globalVars.size(); i++)
										//	{
										//		if (globalVars[i].name == noThis(QString::fromStdWString(vec[iteratorVec + 1])))
										//		{
										//			global = true;
										//			ind = i;
										//			break;
										//		}
										//	}
										//}
										//if (ind == -1)		//		Если не нашли идентификатор и в глобальных, то пропускаем, тип всё норм
										//{
										//	lst = tmp1;		// восстановили последнюю таблицу
										//	// Если пришла запись, вместо запись_<тип>
										//	if (oper->params.value(i)->param_type.section("_", 0, 0, QString::SectionIncludeTrailingSep) == "запись_")	//так же для остальных типов
										//	{
										//		//errorList.append(QString("%1 СТРОКА : НЕСООТВЕТСТВИЕ ПАРАМЕТРОВ ОПЕРАТОРА: %2. %3-Й ПАРАМЕТР %4. ОЖИДАЕТСЯ %5").arg(CountRow).arg(name).arg(i + 1).arg(QString::fromStdWString(vec[iteratorVec])).arg(oper->params.value(i)->param_type));
										//		//То ок
										//		iteratorVec = iteratorVec + 2;
										//		continue;
										//	}

										//	if (iteratorVec + 2 < vec.size())	// если обращение к элементу массива
										//		if ((QString::fromStdWString(vec[iteratorVec + 2]) == "эл_массив_откр"))
										//			iteratorVec = iteratorVec + 6;
										//	iteratorVec = iteratorVec + 2;
										//	continue;
										//}
										//if (global)
										//{
										//	if (globalVars[ind].type == "")		// Елси пусто
										//	{
										//		iteratorVec = iteratorVec + 2;	// типа норм
										//		lst = tmp1;
										//		continue;
										//	}
										//	if (globalVars[ind].type != oper->params.value(i)->param_type)		// Если не совпадают
										//	{
										//		if (globalVars[ind].type == "целое" && oper->params.value(i)->param_type == "вещественное")
										//		{
										//			if (!limitsValue(globalVars[ind].type, QString::fromStdWString(globalVars[ind].value.at(1)), oper->params.value(i)))	//проверка на граничные значения
										//			{
										//				errorList.append(QString("%1 СТРОКА : ОПЕРАТОР: %2. %3-Й АРГУМЕНТ НЕ СООТВЕТСТВУЕТ ДОПУСТИМЫМ ЗНАЧЕНИЯМ").arg(CountRow).arg(name).arg(iteratorVec / 2));
										//				lst = tmp1;		// восстановили последнюю таблицу
										//				break;
										//			}
										//			lst = tmp1;
										//			iteratorVec = iteratorVec + 2;
										//			continue;
										//		}
										//		if (iteratorVec + 6 < vec.size())
										//		if ((globalVars[ind].type == "массив") && (QString::fromStdWString(vec[iteratorVec + 2]) == "эл_массив_откр"))
										//		{
										//			QString qstr = QString::fromStdWString(vec[iteratorVec + 5]);
										//			int num = qstr.toInt();
										//			num++;	// номер передоваемого элемента массива
										//			int numMas = (globalVars[ind].value.size() - 4) / 2;	// Количество элементов массива
										//			if (num > numMas)		// Выход за пределы
										//			{
										//				errorList.append(QString("%1 СТРОКА : ОПЕРАТОР: %2. %3-Й ПАРАМЕТР. ВЫХОД ЗА ПРЕДЕЛЫ МАССИВА %4.").arg(CountRow).arg(name).arg(i + 1).arg(globalVars[ind].name));
										//				lst = tmp1;		// восстановили последнюю таблицу
										//				break;
										//			}

										//			if (QString::fromStdWString(globalVars[ind].value.at(num * 2)) != oper->params.value(i)->param_type)
										//			{
										//				if (QString::fromStdWString(globalVars[ind].value.at(num * 2)) == "целое" && oper->params.value(i)->param_type == "вещественное")
										//				{
										//				}
										//				else
										//				{
										//					errorList.append(QString("%1 СТРОКА : НЕСООТВЕТСТВИЕ ПАРАМЕТРОВ ОПЕРАТОРА: %2. %3-Й ПАРАМЕТР %4. ОЖИДАЕТСЯ %5").arg(CountRow).arg(name).arg(i + 1).arg(QString::fromStdWString(globalVars[ind].value.at(num * 2))).arg(oper->params.value(i)->param_type));
										//					lst = tmp1;		// восстановили последнюю таблицу
										//					break;
										//				}
										//			}
										//			if (!limitsValue(QString::fromStdWString(globalVars[ind].value.at(num * 2)), QString::fromStdWString(globalVars[ind].value.at(num * 2 + 1)), oper->params.value(i)))
										//			{
										//				errorList.append(QString("%1 СТРОКА : ОПЕРАТОР: %2. %3-Й АРГУМЕНТ НЕ СООТВЕТСТВУЕТ ДОПУСТИМЫМ ЗНАЧЕНИЯМ").arg(CountRow).arg(name).arg(iteratorVec / 2));
										//				lst = tmp1;		// восстановили последнюю таблицу
										//				break;
										//			}
										//			lst = tmp1;
										//			iteratorVec = iteratorVec + 8;
										//			continue;
										//		}
										//		errorList.append(QString("%1 СТРОКА : НЕСООТВЕТСТВИЕ ПАРАМЕТРОВ ОПЕРАТОРА: %2. %3-Й ПАРАМЕТР %4: ОЖИДАЕТСЯ %5").arg(CountRow).arg(name).arg(i + 1).arg(globalVars[ind].type).arg(oper->params.value(i)->param_type));
										//		lst = tmp1;		// восстановили последнюю таблицу
										//		break;
										//	}
										//	iteratorVec = iteratorVec + 2;
										//	lst = tmp1;
										//	continue;
										//}
										//if (lst->SymbolTable[ind].type != oper->params.value(i)->param_type)
										//{
										//	if (lst->SymbolTable[ind].type == "")	// Если типа нет, проверку пропускаем
										//	{
										//		lst = tmp1;		// восстановили последнюю таблицу
										//		iteratorVec = iteratorVec + 2;
										//		continue;
										//	}
										//	if (lst->SymbolTable[ind].type == "массив" && oper->params.value(i)->param_type == "массив")
										//	{
										//		checkMas(lst->SymbolTable[ind].value, 0, lst, lst->SymbolTable, errorList, err, CountRow, name, oper->params.value(i));
										//		if (err)
										//		{
										//			lst = tmp1;		// восстановили последнюю таблицу
										//			break;
										//		}
										//	}

										//	if (lst->SymbolTable[ind].type == "целое" && oper->params.value(i)->param_type == "вещественное")
										//	{
										//		if (!limitsValue(lst->SymbolTable[ind].type, QString::fromStdWString(lst->SymbolTable[ind].value.at(1)), oper->params.value(i)))	//проверка на граничные значения
										//		{
										//			errorList.append(QString("%1 СТРОКА : ОПЕРАТОР: %2. %3-Й АРГУМЕНТ НЕ СООТВЕТСТВУЕТ ДОПУСТИМЫМ ЗНАЧЕНИЯМ").arg(CountRow).arg(name).arg(iteratorVec / 2));
										//			lst = tmp1;		// восстановили последнюю таблицу
										//			break;
										//		}
										//		lst = tmp1;
										//		iteratorVec = iteratorVec + 2;
										//		continue;
										//	}
										//	if (iteratorVec + 6 < vec.size())
										//	if ((lst->SymbolTable[ind].type == "массив") && (QString::fromStdWString(vec[iteratorVec + 2]) == "эл_массив_откр"))
										//	{
										//		QString qstr = QString::fromStdWString(vec[iteratorVec + 5]);
										//		int num = qstr.toInt();
										//		num++;	// номер передоваемого элемента массива
										//		int numMas = (lst->SymbolTable[ind].value.size() - 4) / 2;	// Количество элементов массива
										//		if (num > numMas)		// Выход за пределы
										//		{
										//			errorList.append(QString("%1 СТРОКА : ОПЕРАТОР: %2. %3-Й ПАРАМЕТР. ВЫХОД ЗА ПРЕДЕЛЫ МАССИВА %4.").arg(CountRow).arg(name).arg(i + 1).arg(lst->SymbolTable[ind].name));
										//			lst = tmp1;		// восстановили последнюю таблицу
										//			break;
										//		}

										//		if (QString::fromStdWString(lst->SymbolTable[ind].value.at(num * 2)) != oper->params.value(i)->param_type)
										//		{
										//			if (QString::fromStdWString(lst->SymbolTable[ind].value.at(num * 2)) == "целое" && oper->params.value(i)->param_type == "вещественное")
										//			{
										//			}
										//			else
										//			{
										//				errorList.append(QString("%1 СТРОКА : НЕСООТВЕТСТВИЕ ПАРАМЕТРОВ ОПЕРАТОРА: %2. %3-Й ПАРАМЕТР %4. ОЖИДАЕТСЯ %5").arg(CountRow).arg(name).arg(i + 1).arg(QString::fromStdWString(lst->SymbolTable[ind].value.at(num * 2))).arg(oper->params.value(i)->param_type));
										//				lst = tmp1;		// восстановили последнюю таблицу
										//				break;
										//			}
										//		}
										//		if (!limitsValue(QString::fromStdWString(lst->SymbolTable[ind].value.at(num * 2)), QString::fromStdWString(lst->SymbolTable[ind].value.at(num * 2 + 1)), oper->params.value(i)))
										//		{
										//			errorList.append(QString("%1 СТРОКА : ОПЕРАТОР: %2. %3-Й АРГУМЕНТ НЕ СООТВЕТСТВУЕТ ДОПУСТИМЫМ ЗНАЧЕНИЯМ").arg(CountRow).arg(name).arg(iteratorVec / 2));
										//			lst = tmp1;		// восстановили последнюю таблицу
										//			break;
										//		}
										//		lst = tmp1;
										//		iteratorVec = iteratorVec + 8;
										//		continue;
										//	}

										//	errorList.append(QString("%1 СТРОКА : НЕСООТВЕТСТВИЕ ПАРАМЕТРОВ ОПЕРАТОРА: %2. %3-Й ПАРАМЕТР %4. ОЖИДАЕТСЯ %5").arg(CountRow).arg(name).arg(i + 1).arg(lst->SymbolTable[ind].type).arg(oper->params.value(i)->param_type));
										//	lst = tmp1;		// восстановили последнюю таблицу
										//	break;
										//}
										//if (!limitsValue(lst->SymbolTable[ind].type, QString::fromStdWString(lst->SymbolTable[ind].value.at(1)), oper->params.value(i)))	//проверка на граничные значения
										//{
										//	errorList.append(QString("%1 СТРОКА : ОПЕРАТОР: %2. %3-Й АРГУМЕНТ НЕ СООТВЕТСТВУЕТ ДОПУСТИМЫМ ЗНАЧЕНИЯМ").arg(CountRow).arg(name).arg(iteratorVec / 2));
										//	lst = tmp1;		// восстановили последнюю таблицу
										//	break;
										//}
										iteratorVec = iteratorVec + 2;
										lst = tmp1;		// восстановили последнюю таблицу
										continue;
									}		// if запись

									if (QString::fromStdWString(vec[iteratorVec]) == "строка" &&  oper->params.value(i)->param_type.section("_", 0, 0, QString::SectionIncludeTrailingSep) == "запись_")	//так же для остальных типов
									{
										// Если пришла строка, а нужно запись_<тип>, то ок. В идеале надо проверить наличие идентификатора в пришедшей строке, но т.к. не могу знать о всех идентификаторах, то ОК.
										lst = tmp1;
										iteratorVec = iteratorVec + 2;
										continue;

									}

									if (QString::fromStdWString(vec[iteratorVec]) == "целое" && oper->params.value(i)->param_type == "вещественное")
									{
										if (!limitsValue(QString::fromStdWString(vec[iteratorVec]), QString::fromStdWString(vec[iteratorVec + 1]), oper->params.value(i)))	//проверка на граничные значения
										{
											errorList.append(QString("%1 СТРОКА : ОПЕРАТОР: %2. %3-Й АРГУМЕНТ НЕ СООТВЕТСТВУЕТ ДОПУСТИМЫМ ЗНАЧЕНИЯМ").arg(CountRow).arg(name).arg(iteratorVec / 2));
											break;
										}
										lst = tmp1;
										iteratorVec = iteratorVec + 2;
										continue;
									}
									if (QString::fromStdWString(vec[iteratorVec]) == "массив_откр")	//Фикс вывода ошибки
										errorList.append(QString("%1 СТРОКА : НЕСООТВЕТСТВИЕ ПАРАМЕТРОВ ОПЕРАТОРА: %2. %3-Й ПАРАМЕТР %4. ОЖИДАЕТСЯ %5").arg(CountRow).arg(name).arg(iteratorVec / 2).arg("массив").arg(oper->params.value(i)->param_type));
									if (QString::fromStdWString(vec[iteratorVec]) != "массив_закр")	// Фикс масств_закр перед дефолтным значением
										errorList.append(QString("%1 СТРОКА : НЕСООТВЕТСТВИЕ ПАРАМЕТРОВ ОПЕРАТОРА: %2. %3-Й ПАРАМЕТР %4. ОЖИДАЕТСЯ %5").arg(CountRow).arg(name).arg(iteratorVec / 2).arg(QString::fromStdWString(vec[iteratorVec])).arg(oper->params.value(i)->param_type));
									lst = tmp1;
									iteratorVec = iteratorVec + 2;
									break;
								}


								if (!limitsValue(QString::fromStdWString(vec[iteratorVec]), QString::fromStdWString(vec[iteratorVec + 1]), oper->params.value(i)))	//проверка на граничные значения
								{
									errorList.append(QString("%1 СТРОКА : ОПЕРАТОР: %2. %3-Й АРГУМЕНТ НЕ СООТВЕТСТВУЕТ ДОПУСТИМЫМ ЗНАЧЕНИЯМ").arg(CountRow).arg(name).arg(iteratorVec / 2));
									break;
								}
								lst = tmp1;
								iteratorVec = iteratorVec + 2;

							}//if массив else
						}//for params.count
					}// if !params.isEmpty()

				}// if нашли оператор

			}

			if (vec.size() > 5)
			{
				if (QString::fromStdWString(vec[2]) == "function")
				{
					iteratorVec = 5;
					while (iteratorVec <= vec.size())
					{
						ListLocalVars << QString::fromStdWString(vec[iteratorVec]);
						iteratorVec = iteratorVec + 2;
					}
				}
				else
				if (QString::fromStdWString(vec[5]) == "function")
				{
					iteratorVec = 7;
					while (iteratorVec <= vec.size())
					{
						ListLocalVars << QString::fromStdWString(vec[iteratorVec]);
						iteratorVec = iteratorVec + 2;
					}
				}
			}

		}
		delete lst;
		file.close();
		return errorList;
	}
	CATCH_EXCEPTION("instruments::checkSemantic2()");
	QMetaObject::invokeMethod(&ITCObject::Instance(), "hideWaitingImage",
		Qt::ConnectionType::DirectConnection);
	return QStringList();
}

int instruments::checkMas(std::vector<std::wstring> vec, int iteratorVec, localSymbolTable* lst, std::vector<Var>& SymbolTable, QStringList& errorList, bool& err, int CountRow, QString name, com_param* etalon)
{
	localSymbolTable *tmp, *tmp1;
	tmp1 = lst;
	int ParamNum = 0;
	if ( QString::fromStdWString(vec[iteratorVec]) != "массив_откр" )
	{
		if  (  ( QString::fromStdWString(vec[iteratorVec]) == "массив_закр" ) )		// Массив массивов закрылся,
			iteratorVec = iteratorVec + 2;	// смещаем если дальше что-то есть
		else
		{
			err = true;
			errorList.append(QString("%1 СТРОКА :  НЕСООТВЕТСТВИЕ ПАРАМЕТРОВ МАССИВА В ОПЕРАТОРЕ: %2. ОЖИДАЕТСЯ: %3").arg(CountRow).arg(name).arg(etalon->param_type));
			return 0;
		}
	}
	iteratorVec = iteratorVec + 2; // переврыгиваем открытие массива
	if ( QString::fromStdWString(vec[iteratorVec]) == "массив_откр" )	//если массив массивов
	{
		iteratorVec = iteratorVec + 2;	// переврыгиваем открытие массива-аргумента
		while ( QString::fromStdWString(vec[iteratorVec]) != "массив_закр" )	//пока не закрылся массив массивов
		{
			if ( QString::fromStdWString(vec[iteratorVec]) == "массив_откр" )	// Если открытие массива-аргумента
				iteratorVec = iteratorVec + 2;	// перепрыгиваем

			iteratorVec = checkMasInMas(vec, iteratorVec, lst, SymbolTable, ParamNum, errorList, CountRow, name, etalon);		// проверка подмассива
			lst = tmp1;
			if ( iteratorVec == -1 )
			{
				err = true;
				break;
			}
			iteratorVec = iteratorVec + 2;	// Смещаем с закрытия массива-аргумента, либо на закрытие массива-массивов, либо на следующий массив-аргумент
		}
		if  ( iteratorVec + 2 < vec.size() )		// Массив массивов закрылся,
			iteratorVec = iteratorVec + 2;	// смещаем если дальше что-то есть
	}
	else	//если просто массив
	{
		iteratorVec = checkMasInMas(vec, iteratorVec, lst, SymbolTable, ParamNum, errorList, CountRow, name, etalon);		// проверка массива
		if ( iteratorVec == -1 )
			err = true;
		if  ( iteratorVec + 2 < vec.size() )		// Массив массивов закрылся,
			iteratorVec = iteratorVec + 2;	// смещаем если дальше что-то есть
	}
	lst = tmp1;
	return iteratorVec;
}

int instruments::checkMasInMas(std::vector<std::wstring>& vec, int iteratorVec, localSymbolTable* lst, std::vector<Var>& SymbolTable, int ParamNum, QStringList& errorList, int CountRow, QString name,  com_param* etalon)
{
	while ( QString::fromStdWString(vec[iteratorVec]) != "массив_закр" )	//	Пока не закрылся массив
	{
		++ParamNum;
		int ind;
		bool global = false;
		localSymbolTable *tmp;
		tmp = lst;
		for (int j = 0, jend = etalon->matrix_params.count(); j < jend; ++j)	//проверяем параметры массива
		{
			lst = tmp;
			if ( QString::fromStdWString(vec[iteratorVec]) != etalon->matrix_params.value(j)->param_type) // если параметры не совпадают
			{
				bool err = true;
				global = false;
				if ((QString::fromStdWString(vec[iteratorVec]) == "запись" )) // для переменных можно с любым типом
				{
				//	while(TRUE)		// Ищем в локальных
				//	{
				//		ind = findVarInTable(lst->SymbolTable, noThis( QString::fromStdWString(vec[iteratorVec + 1]) ) );
				//		if ( ind == -1 )
				//		{
				//			lst = lst->Prev;
				//			if(!lst)
				//			{
				//				break;
				//			}
				//		}
				//		else
				//			break;
				//	}
				//	
				//	if ( ind == -1 )		// Ищем в глобальных
				//	{
				//		for ( int i = 0; i < globalVars.size(); i++)
				//		{
				//			if ( globalVars[i].name == noThis( QString::fromStdWString(vec[iteratorVec + 1]) ) )
				//			{
				//				global = true;
				//				ind = i;
				//				break;
				//			}
				//		}
				//	}
				//	if ( ind != -1 )	// Если нашлось
				//	{
				//		if (global)		// В глобальных
				//		{
				//			if ( globalVars[ind].type != etalon->matrix_params.value(j)->param_type )	// Если не совпадают
				//			{
				//				if ( globalVars[ind].type != "" )		// Если не пустой
				//				{
				//					if ( globalVars[ind].type == "целое" && etalon->matrix_params.value(j)->param_type == "вещественное" )
				//					{
				//						if (!limitsValue(globalVars[ind].type, QString::fromStdWString(SymbolTable[ind].value[0]), etalon->matrix_params.value(j)))	//проверка на граничные значения
				//						{
				//							errorList.append(QString("%1 СТРОКА : ОПЕРАТОР: %2. %3 - НЕ СООТВЕТСТВУЕТ ДОПУСТИМЫМ ЗНАЧЕНИЯМ. %4-Й ПАРАМЕТР В МАССИВЕ").arg(CountRow).arg(name).arg(globalVars[ind].name).arg(j+1));
				//							return -1;
				//						}
				//					}
				//					else
				//					{
				//						errorList.append(QString("%1 СТРОКА : ОПЕРАТОР: %2. %3 %4 - НЕДОПУСТИМЫЙ %5-Й ЭЛЕМЕНТ МАССИВА. ОЖИДАЕТСЯ %6").arg(CountRow).arg(name).arg(globalVars[ind].name).arg(globalVars[ind].type).arg(j+1).arg(etalon->matrix_params.value(j)->param_type));
				//						return -1;
				//					}
				//				}
				//				iteratorVec = iteratorVec + 2;
				//				continue;
				//			}
				//			// Если совпадают, проверяем
				//			if (!limitsValue(globalVars[ind].type, QString::fromStdWString(SymbolTable[ind].value[0]), etalon->matrix_params.value(j)))	//проверка на граничные значения
				//			{
				//				errorList.append(QString("%1 СТРОКА : ОПЕРАТОР: %2. %3 - НЕ СООТВЕТСТВУЕТ ДОПУСТИМЫМ ЗНАЧЕНИЯМ. %4-Й ПАРАМЕТР В МАССИВЕ").arg(CountRow).arg(name).arg(globalVars[ind].name).arg(j+1));
				//				return -1;
				//			}
				//			iteratorVec = iteratorVec + 2;
				//			continue;
				//		}// if global
				//		// иначе в локальных
				//		if ( lst->SymbolTable[ind].type != etalon->matrix_params.value(j)->param_type )	// Если не совпадают
				//		{
				//			if ( lst->SymbolTable[ind].type != "" )		// Если не пустой
				//			{
				//				if ( lst->SymbolTable[ind].type == "целое" && etalon->matrix_params.value(j)->param_type == "вещественное" )
				//				{
				//					if (!limitsValue(lst->SymbolTable[ind].type, QString::fromStdWString(SymbolTable[ind].value[0]), etalon->matrix_params.value(j)))	//проверка на граничные значения
				//					{
				//						errorList.append(QString("%1 СТРОКА : ОПЕРАТОР: %2. %3 - НЕ СООТВЕТСТВУЕТ ДОПУСТИМЫМ ЗНАЧЕНИЯМ. %4-Й ПАРАМЕТР В МАССИВЕ").arg(CountRow).arg(name).arg(lst->SymbolTable[ind].name).arg(j+1));
				//						return -1;
				//					}
				//				}
				//				else
				//				{
				//					errorList.append(QString("%1 СТРОКА : ОПЕРАТОР: %2. %3 %4 - НЕДОПУСТИМЫЙ %5-Й ЭЛЕМЕНТ МАССИВА. ОЖИДАЕТСЯ %6").arg(CountRow).arg(name).arg(lst->SymbolTable[ind].name).arg(lst->SymbolTable[ind].type).arg(j+1).arg(etalon->matrix_params.value(j)->param_type));
				//					return -1;
				//				}
				//			}
				//			iteratorVec = iteratorVec + 2;
				//			continue;
				//		}
				//		// Если совпадают, проверяем
				//		if (!limitsValue(lst->SymbolTable[ind].type, QString::fromStdWString(SymbolTable[ind].value[0]), etalon->matrix_params.value(j)))	//проверка на граничные значения
				//		{
				//			errorList.append(QString("%1 СТРОКА : ОПЕРАТОР: %2. %3 - НЕ СООТВЕТСТВУЕТ ДОПУСТИМЫМ ЗНАЧЕНИЯМ. %4-Й ПАРАМЕТР В МАССИВЕ").arg(CountRow).arg(name).arg(lst->SymbolTable[ind].name).arg(j+1));
				//			return -1;
				//		}
				//		iteratorVec = iteratorVec + 2;
				//		continue;
				//	}
				//	else	//Если не нашлось, типа норм
				//	{
						iteratorVec = iteratorVec + 2;
						continue;
				//	}
						
				}//if запись
				if ( QString::fromStdWString(vec[iteratorVec]) == "целое" && etalon->matrix_params.value(j)->param_type == "вещественное" )	// для целых можно с вещественным
				{
					if (!limitsValue(QString::fromStdWString(vec[iteratorVec]), QString::fromStdWString(vec[iteratorVec + 1]), etalon->matrix_params.value(j)))	//проверка на граничные значения
					{
						errorList.append(QString("%1 СТРОКА : ОПЕРАТОР: %2. %3 - НЕ СООТВЕТСТВУЕТ ДОПУСТИМЫМ ЗНАЧЕНИЯМ. %4-Й ПАРАМЕТР В МАССИВЕ").arg(CountRow).arg(name).arg( QString::fromStdWString(vec[iteratorVec+1])).arg(j+1));
						return -1;
					}
					iteratorVec = iteratorVec + 2;
					continue;
				}
				errorList.append(QString("%1 СТРОКА : ОПЕРАТОР: %2. %3 %4 - НЕДОПУСТИМЫЙ %5-Й ЭЛЕМЕНТ МАССИВА. ОЖИДАЕТСЯ %6").arg(CountRow).arg(name).arg( QString::fromStdWString(vec[iteratorVec]) ).arg( QString::fromStdWString(vec[iteratorVec+1])).arg(ParamNum).arg(etalon->matrix_params.value(j)->param_type));
				return -1;
				
			}//if параметры не совпадают

			if (!limitsValue(QString::fromStdWString(vec[iteratorVec]), QString::fromStdWString(vec[iteratorVec+1]), etalon->matrix_params.value(j)))	//проверка на граничные значения
			{
				errorList.append(QString("%1 СТРОКА : ОПЕРАТОР: %2. %3 - НЕ СООТВЕТСТВУЕТ ДОПУСТИМЫМ ЗНАЧЕНИЯМ. %4-Й ЭЛЕМЕНТ МАССИВА").arg(CountRow).arg(name).arg( QString::fromStdWString(vec[iteratorVec+1])).arg(j+1));
				return -1;
			}
			iteratorVec = iteratorVec + 2;	//	На следующий токен
		}//	for matrix_params	
	}
	return iteratorVec;
}

int instruments::checkGlobalMas(int ind, QStringList& errorList, bool& err, int CountRow, QString name, com_param* etalon)
{
	localSymbolTable *lst = new localSymbolTable(NULL);
	lst->SymbolTable[0].name = globalVars[ind].name;
	lst->SymbolTable[0].type = globalVars[ind].type;
	lst->SymbolTable[0].value = globalVars[ind].value;
	return checkMas(globalVars[ind].value, 0, lst, lst->SymbolTable, errorList, err, CountRow, name, etalon);
}

int instruments::findVarInTable(std::vector<Var>& SymbolTable, QString name)
{
	int ind;
	std::vector<Var>::iterator ItSymbolTable;
	ItSymbolTable = std::find_if(SymbolTable.begin(), SymbolTable.end(), boost::lambda::bind(&Var::name, boost::lambda::_1) == name);	// Поиск в таблице символов такой идентификатора
	if (ItSymbolTable == SymbolTable.end())	// Если идентификатора нет в таблице символов
	{
		ind = -1;
		return ind;
	}
	ind = std::distance(SymbolTable.begin(), ItSymbolTable);
	return ind;
}

void instruments::clearGlobal()
{
	globalVars.clear();
	return;
}

bool instruments::limitsValue(QString ParamType, QString ParamVal, com_param* etalon)
{
	
	if ( ParamType == "целое" ) 
	{
		if (!etalon->fix_values.isEmpty())
		{
			bool ok;
			uint a = ParamVal.toUInt(&ok, 16);	//если "целое" == hex
			if (ok)										//
				ParamVal = QString::number(a);	//

			if (etalon->fix_values.indexOf(ParamVal) == -1)
				return false;
		}
		if ( ( etalon->leftlimit != "" ) && ( etalon->rightlimit!= "" ) )
		{
			int left = etalon->leftlimit.toInt();
			int right = etalon->rightlimit.toInt();
			int val = ParamVal.toInt();

			if ( etalon->left_include )
			{
				if ( val < left )
					return false;
			}

			if ( !etalon->left_include )
			{
				if ( val <= left )
					return false;
			}
			
			if ( etalon->right_include )
			{
				if ( val > right )
					return false;
			}

			if ( !etalon->right_include )
			{
				if ( val >= right )
					return false;
			}
		}
	}

	if ( ParamType == "вещественное" ) 
	{
		if (!etalon->fix_values.isEmpty())
		{
			if (etalon->fix_values.indexOf(ParamVal) == -1)
				return false;
		}
		if ( ( etalon->leftlimit != "" ) && ( etalon->rightlimit!= "" ) )
		{
			double left = etalon->leftlimit.toDouble();
			double right = etalon->rightlimit.toDouble();
			double val = ParamVal.toDouble();

			if ( etalon->left_include )
			{
				if ( val < left )
					return false;
			}

			if ( !etalon->left_include )
			{
				if ( val <= left )
					return false;
			}

			if ( etalon->right_include )
			{
				if ( val > right )
					return false;
			}

			if ( !etalon->right_include )
			{
				if ( val >= right )
					return false;
			}
		}
	}

	if ( ParamType == "строка" ) 
	{
		if (!etalon->fix_values.isEmpty())
		{
			if (etalon->fix_values.indexOf(ParamVal) == -1)
				return false;
		}
	}
	return true;
}

QString instruments::noThis(QString str)
{
	if (str.section(".", 0, 0, QString::SectionIncludeTrailingSep) == "this.")
	{
		str = str.section(".", 1);
	}
	return str;
}

void instruments::makeVar(Var* var, std::vector<std::wstring> vec)
{

}

void instruments::make_JSDescription()
{
	try
	{
		QScriptEngine engine;
		QString app_path = QCoreApplication::applicationDirPath();
		QString path = app_path + "/jsdoc/";
		QScriptValue arr = engine.newArray(4);
		arr.setProperty(0, "-a");
		arr.setProperty(1, QString("-t=%1templates/jsdoc").arg(path));
		arr.setProperty(2, QString("-d=%1/doc/out").arg(app_path));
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
	//Trace T("instruments::mainFont");
	QVariant val = LOGSMODEL::Instance().optionFromDB(ClientOptions::LN_MAIN_FONT_SIZE);
	
	QFont font;
    font.setPointSize(val.isNull() ? 11 : val.toInt());
    font.setBold(true);
    font.setFamily(QString::fromUtf8("Arial"));
	return font;
}
QFont instruments::journalFont()
{
	//Trace T("instruments::journalFont");
	
	QVariant val = LOGSMODEL::Instance().optionFromDB(ClientOptions::LN_JOURNAL_FONT_SIZE);
	
	QFont font;
    font.setPointSize(val.isNull() ? 13 : val.toInt());
    font.setBold(true);
    font.setFamily(QString::fromUtf8("Consolas"));
	return font;
}
QStandardItem* instruments::findTreeItem(QStandardItem* item, const QString& text, int role)
{
	try
	{
		//Trace T(QString("instruments::findTreeItem item %1 text %2 role %3").arg(item->text()).arg(text).arg(role).toStdString());
		if(item->data(role).toString() == text)
			return item;

		for(int i = 0, end = item->rowCount(); i < end; ++i)
		{
			QStandardItem* tmp_item = findTreeItem(item->child(i, 0), text, role);
			if(tmp_item != NULL)
				return tmp_item;
		}
	}
	CATCH_EXCEPTION("instruments::findTreeItem()");
	return NULL;
}
void instruments::makeProtocolMessage(QString log_str, QVariant res)
{
	QString msg("%1 %2");
	//LOGSMODEL::Instance().addProtocol(msg.arg(log_str).arg((res.isNull() ? "Нет доступа к серверу" : (res.toBool() ? "<font color=\"red\">НЕ НОРМА</font>" : "<font color=\"green\">НОРМА</font>"))));
	LOGSMODEL::Instance().addProtocol(msg.arg(log_str).arg((res.isNull() ? "Нет доступа к серверу" : (res.toBool() ? "НЕ НОРМА" : "НОРМА"))));
	
}

void instruments::makeConnectsToServer(QObject* signal_obj, QObject* slot_obj)
{
	//Trace T("instruments::makeConnectsToServer");
	QObject::connect(signal_obj, SIGNAL(changeStatus(QString, QString, QString)), slot_obj, SLOT(changeDeviceStatus(QString,QString,QString)));
	QObject::connect(signal_obj, SIGNAL(SelfTestComplete(QString)),				  slot_obj, SIGNAL(testRes(QString)), Qt::DirectConnection);
	QObject::connect(signal_obj, SIGNAL(SelfTestStart(QString)),				  slot_obj, SIGNAL(testStart(QString)), Qt::DirectConnection);

	QObject::connect(signal_obj, SIGNAL(toProtocols(QString)),		&LOGSMODEL::Instance(), SLOT(addProtocol(QString)), Qt::DirectConnection);
	QObject::connect(signal_obj, SIGNAL(toLogs(QString, int)),		&LOGSMODEL::Instance(), SLOT(addLog(QString, int)), Qt::DirectConnection);
}

void instruments::changeModeMsg(const QString& text)
{
	MyMsg(text).exec();
}
QString instruments::readFile(const QString& fileName)
{
	try
	{
		//Trace T(QString("instruments::readFile fileName %1").arg(fileName).toStdString());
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
		//Trace T("instruments::checkCommandParams");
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
	//Trace T("instruments::makeParamInputCriticalMsg");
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
		//Trace T(QString("instruments::setFilterItemIcon item %1 state %2").arg(item->text(0)).arg(state).toStdString());
		state ? item->setIcon(0, QIcon(":images/include.png")) : item->setIcon(0, QIcon(":images/exclude.png"));	
		item->setData(0, Qt::UserRole, state);
	}
	CATCH_EXCEPTION("instruments::setFilterItemIcon()");
}

bool instruments::showSimpleMsg(QString title, QString text)
{
	//Trace T(QString("instruments::setFilterItemIcon title %1 text %2").arg(title).arg(text).toStdString());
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
		//Trace T("instruments::showAdvanceMsg");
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
		//Trace T("instruments::QVariantToScriptValue");
		QScriptValue result;
		
		if(val.canConvert<QVariantList>())
		{
			QVariantList tmp_list = val.toList();
			result = eng->newArray(tmp_list.count());
			for(int i = 0, end = tmp_list.count(); i < end; ++i)
				result.setProperty(i, QVariantToScriptValue(tmp_list[i], eng));
			
			return result;
		}

		if(val.canConvert<QVariantMap>())
		{
			result = eng->newObject();
			QVariantMap v_map = val.toMap();
			for(QVariantMap::const_iterator itr = v_map.begin(), end = v_map.end(); itr != end; ++itr)
				result.setProperty( itr.key(), instruments::QVariantToScriptValue(itr.value(), eng));

			return result;
		}
		if(val.type() == QVariant::DateTime)
			return eng->newDate(val.toDateTime());
		
		bool isValid = false;
		
		QString str_val = val.toString();
		if(QRegExp("^[0][x][0-9a-fA-F]+$").exactMatch(str_val) || QRegExp("^\\d+\\.\\d+$").exactMatch(str_val) 
		  || QRegExp("^\\d+\\.\\d+e-?\\d+$").exactMatch(str_val) || QRegExp("^\\d+$").exactMatch(str_val))

		{
			result = str_val.toDouble(&isValid);
			if(!isValid)
			{
				result = str_val.toInt();
				if(!isValid)
					return (val.type() == QVariant::String) ? str_val : eng->newVariant(val);
			}
		}
		else
			return (val.type() == QVariant::String) ? str_val : eng->newVariant(val);

		return result;
	}
	CATCH_EXCEPTION("instruments::QVariantToScriptValue()");
	return QScriptValue();
}


QVariant instruments::QScriptValueToVariant(QScriptValue val, QScriptEngine* /*eng*/)
{
	//Trace T("instruments::QScriptValueToVariant");
	if(val.isString())
		return val.toString();

	if(val.isNumber())
		return val.toNumber();

	if(val.isUndefined() || val.isNull() || !val.isValid())
		return "";

	return val.toVariant();
}

QGraphicsDropShadowEffect * instruments::getTextShadowEffect(const QColor& color)
{
	try
	{
		//Trace T("instruments::getTextShadowEffect");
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
	//Trace T("instruments::getCurDT");
	return QDateTime::currentDateTime().toString("yyyy.MM.dd_HH.mm.ss");
}

QString instruments::fullPath(const QString& path)
{
	return path.contains(':') ? path : QString("%1/%2").arg(QCoreApplication::applicationDirPath()).arg(path);
}

void instruments::showWaitMsg(QWidget* widg, QString text)
{
	//Trace T(QString("instruments::showWaitMsg text %1").arg(text).toStdString());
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

QFont instruments::editorFont()
{
	//Trace T("instruments::editorFont");

	QVariant val = LOGSMODEL::Instance().optionFromDB(ClientOptions::LN_EDITOR_FONT_SIZE);
	
	QFont font;
    font.setPointSize(val.isNull() ? 10 : val.toInt());
    font.setBold(true);
	font.setFamily(LOGSMODEL::Instance().optionFromDB(ClientOptions::LN_EDITOR_FONT).toString());
	return font;
}

int instruments::simpleMsgWithButtons(const QString& title, const QString& text, const QStringList& btns)
{
	QMessageBox msg;
	msg.setIcon(QMessageBox::Information);
	msg.setWindowTitle(title); 
	msg.setText(text);
	msg.setFont(instruments::mainFont());
	QList<QPushButton> btn_list;
	foreach(QString btn_text, btns)
		msg.addButton(new QPushButton(btn_text), QMessageBox::NoRole);

	msg.exec();

	return btns.indexOf(msg.clickedButton()->text());
}

bool instruments::fullFileCheck(const QString& fname, const QString& cur_dir, 
					QStringList& files, QMap<QString, QStringList>& errors_map, QScriptEngine* eng, 
					int flags)
{
	QString fistFile = fname;
	bool ret_val = true, is_main_file = files.isEmpty();
	try
	{
		QRegExp rx("@include[\\t\\s]+(\"?[а-яА-ЯЁёa-zA-Z0-9\\+\\=\\-_(\\s)/\\(\\.\\.)]+\\."\
					"[a-zA-Z]{1,5}\"?)\\W");

		if(!QFile::exists(fname))
		{
			LOGSMODEL::Instance().addProtocol(QString("Ошибка проверки файла %1."\
																	" Файл не найден")
																	.arg(fname));
			return false;
		}
		QFile cur_file(fname);
		QString program = "";
		if(cur_file.open(QFile::ReadOnly | QFile::Text))
			program = cur_file.readAll();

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
				{
					LOGSMODEL::Instance().addProtocol(QString("Ошибка добавления описаний из файла %1."\
																	" Файл не найден")
																	.arg(tmp_fname));
					ret_val = false;
				}
				if(!files.contains(fileName))
				{
					files.push_back(fileName);
					ret_val &= fullFileCheck(fileName, fileName.left(fileName.lastIndexOf('/')), files, errors_map, eng, flags);
				}
			}
			else
			{
				LOGSMODEL::Instance().addProtocol(QString("Ошибка добавления описаний из файла %1. "\
							"Неправильный формат добавления. Ожидается @include \"имя файла\"")
						.arg(format)); 
				ret_val = false;
			}
			pos += rx.matchedLength();
		}

		QStringList err_list = instruments::checkFile(fname, flags);
		if(err_list.count()!= 0)
		{
			LOGSMODEL::Instance().addProtocol(QString("Невозможно выполнение файла %1"\
												"\nСинтаксические ошибки:").arg(fname));
			
			errors_map.insert(fname, err_list);
			ret_val = false;
		}
		else if(eng)
		{
			if(is_main_file)
				program = QString("try{\n%1\n}\ncatch(e)\n{\n if(e!=='exit')\n  throw e;\n}").arg(program);

			eng->evaluate(program, fname);
		}
	}
	catch(...)
	{
		LOGSMODEL::Instance().addProtocol("Отладочная информация: неизвестное в "\
													"instruments::fullFileCheck");
		ret_val = false;
		QMetaObject::invokeMethod(&ITCObject::Instance(), "hideWaitingImage",
			Qt::ConnectionType::DirectConnection);
	}
//	if (ret_val)
// checkThisFile(firstFile);	// Семантическая проверка файла
	return ret_val;
}
