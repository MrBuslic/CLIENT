#include "myxmlreader.h"
#include "../logs/logs_model.h"
#include <atlbase.h> // Includes CComVariant and CComBSTR.
#include <msxml6.h>
#include <QtWidgets>
#include "../tmp/modcompar.h"

MyXMLReader::MyXMLReader()
{

}
bool MyXMLReader::openFile(QString fileName, QString& err_str)
{
	try
	{
		//Trace T(QString("MyXMLReader::openFile fileName %1 err_str %2").arg(fileName).arg(err_str).toStdString());
		if (fileName.isEmpty())
			throw std::exception("Имя файла незадано!");

		QFile file(fileName);
		if (!file.open(QFile::ReadOnly | QFile::Text))
			 throw std::exception(QString("Невозможно открыть файл %1:\\n%2.")
								  .arg(fileName).arg(file.errorString()).toStdString().c_str()
								 );

		err_str="";
		if(!xmlValidate(fileName, err_str))
			throw std::exception(err_str.toStdString().c_str());

		if (!read(&file))
			 throw std::exception(QString("Ошибка при чтении файла %1:\n\n%2")
									.arg(fileName).arg(errorString()).toStdString().c_str()
								 );
		return true;
	}
	CATCH_EXCEPTION("MyXMLReader::openFile()");
    return false;
}

bool MyXMLReader::xmlValidate(QString fileName, QString& err_str)
{
	try
	{
		//Trace T(QString("MyXMLReader::xmlValidate fileName %1 err_str %2").arg(fileName).arg(err_str).toStdString());
		err_str = "";
		::CoInitialize(NULL);

		CComPtr<IXMLDOMDocument> spXMLDom;
		IXMLDOMParseError *spXMLErr = NULL;

		HRESULT hr = spXMLDom.CoCreateInstance(__uuidof(DOMDocument));

		if ( FAILED(hr) || spXMLDom.p == NULL)
			throw std::exception("Ошибка запуска процесса проверки XML");

		QTextCodec* codec = QTextCodec::codecForName("UTF-8");
		QString tmp_str = codec->toUnicode(fileName.toUtf8());
		VARIANT_BOOL bSuccess = false;
		spXMLDom->load(CComVariant(tmp_str.toStdWString().c_str()), &bSuccess);

		if (FAILED(hr) || bSuccess != VARIANT_TRUE)
		{
			spXMLDom->get_parseError(&spXMLErr);

			long line = 0, line_pos = 0;
			spXMLErr->get_line(&line);
			spXMLErr->get_linepos(&line_pos);

			BSTR bstrErr = L"", bstrSrcText = L"";
			spXMLErr->get_srcText(&bstrSrcText);
			spXMLErr->get_reason(&bstrErr);

			QString tmp_str = QString("Ошибка синтаксического анализа XML:\n%1Адрес: %2\nСтрока: %3, символ: %4\n%5")
									.arg(QString((QChar*)bstrErr, ::SysStringLen(bstrErr)))
									.arg(fileName)
									.arg(line)
									.arg(line_pos)
									.arg(QString((QChar*)bstrSrcText, ::SysStringLen(bstrSrcText)));
			throw std::exception(tmp_str.toStdString().c_str());
		}
		::CoUninitialize();
		return true;
	}
	CATCH_EXCEPTION("MyXMLReader::xmlValidate()");
	return false;
}

bool MyXMLReader::read(QIODevice *device)
{
	try
	{
		//Trace T("MyXMLReader::read");
		xml.setDevice(device);
		if (xml.readNextStartElement())
			readXML();
		else
			xml.raiseError("Ошибка при чтении элемента!");
		return !xml.error();
	}
	CATCH_EXCEPTION("MyXMLReader::read()");
	return false;
}

QList<Module*> MyXMLReader::getModules()
{
	//Trace T("MyXMLReader::getModules");
    return modules;
}

QString MyXMLReader::errorString() const
{
	//Trace T("MyXMLReader::errorString");
    return QString("%1\nLine %2, column %3")
            .arg(xml.errorString())
            .arg(xml.lineNumber())
            .arg(xml.columnNumber());
}

void MyXMLReader::readXML()
{
	try
	{
		modules.clear();
		com_list.clear();
		//Trace T("MyXMLReader::readXML");
		Q_ASSERT(xml.isStartElement());
		while (!xml.atEnd())
		{
			xml.readNext();
			if (xml.name() == "module" && xml.isStartElement())
			{
				Module* moduleFromRoot = new Module();
				moduleFromRoot->name = xml.attributes().value("name").toString();
				moduleFromRoot->path = moduleFromRoot->name;
				readModule(moduleFromRoot);
				modules.push_back(moduleFromRoot);

			}
		}
	}
	CATCH_EXCEPTION("MyXMLReader::readXML()");
}

void MyXMLReader::readModule(Module* module)
{
	try
	{
		//Trace T(QString("MyXMLReader::readModule module %1").arg(module->name).toStdString());
		while(!(xml.name()=="module" && xml.isEndElement()))
		{
			xml.readNext();
			if(xml.name()=="module" && xml.isStartElement())
			{
				Module* tmp_module = new Module();
				tmp_module->parent = module;
				tmp_module->name = xml.attributes().value("name").toString();
				tmp_module->path = QString(module->path+"/"+xml.attributes().value("name").toString());
				readModule(tmp_module);
				module->children.push_back(tmp_module);
			}
			else if(xml.name() == "command" && xml.isStartElement())
			{
				Command* command = new Command();
				readCommand(command);
				module->commands.push_back(command);
			}
		}
	}
	CATCH_EXCEPTION("MyXMLReader::readModule()");
}

void MyXMLReader::readCommand(Command* command)
{
	try
	{
		//Trace T(QString("MyXMLReader::readCommand command %1").arg(command->name).toStdString());
		command->name = xml.attributes().value("name").toString();
		command->header = xml.attributes().value("header").toString();
		QMap<int, QString> def_list;
		int ind = 0;
		while(!(xml.name()=="command" && xml.isEndElement()))
		{
			xml.readNext();
			if(xml.name() == "param" && xml.isStartElement())
			{
				com_param* param = new com_param;
				readParam(param,"param");
				command->params.push_back(param);
				
				if(!param->default_value.isEmpty())
					def_list.insert(ind, param->default_value);
				++ind;
			}
		}
		com_list.push_back(ComDataForEval(command->name,command->header, def_list));
	}
	CATCH_EXCEPTION("MyXMLReader::readCommand()");
}
void MyXMLReader::readParamMask(com_param* param, QString _name)
{
	try
	{
		//Trace T(QString("MyXMLReader::readParamMask param %1 _name %2").arg(param->name).arg(_name).toStdString());
		QString key = xml.attributes().value("key").toString();
		param->dependence = xml.attributes().value("dependence").toString().toInt();
		QList<ParamMask*> mask_param_list;
		while(!(xml.name()==_name && xml.isEndElement()))
		{
			xml.readNext();
			if(xml.name() == "row" && xml.isStartElement())
			{
				QString inp_mask = xml.attributes().value("inputmask").toString();
				QString valid = xml.attributes().value("validator").toString();
				QString desc = xml.attributes().value("description").toString();
				mask_param_list.push_back(new ParamMask(inp_mask,valid,desc,xml.readElementText()));
			}
		}
		param->mask.insert(key, mask_param_list);
	}
	CATCH_EXCEPTION("MyXMLReader::readParamMask()");
}

void MyXMLReader::readParamData(com_param* param, QString _name)
{
	try
	{
		//Trace T(QString("MyXMLReader::readParamData param %1 _name %2").arg(param->name).arg(_name).toStdString());
		while(!(xml.name()==_name && xml.isEndElement()))
		{
			xml.readNext();
			if(xml.name() == "value" && xml.isStartElement())
				param->fix_values.push_back(xml.readElementText());
			if(xml.name() == "default" && xml.isStartElement())
			{
				param->default_value=xml.readElementText();
				if(param->param_type == "вещественное")
					param->default_value.replace(',', '.');
			}
			if(xml.name() == "limit" && xml.isStartElement())
			{
				param->left_include = !xml.attributes().hasAttribute("l_except");
				param->right_include = !xml.attributes().hasAttribute("r_except");
			
				param->leftlimit = xml.attributes().value("left").toString();
				param->rightlimit = xml.attributes().value("right").toString();
				param->step = xml.attributes().value("step").toString();
			}
			if(xml.name() == "param_mask" && xml.isStartElement())
				readParamMask(param,"param_mask");
			if(xml.name() == "matrix_param" && xml.isStartElement())
			{
				com_param* matrix_param = new com_param;
				readParam(matrix_param,"matrix_param");
				param->matrix_params.push_back(matrix_param);
			}
		}
	}
	CATCH_EXCEPTION("MyXMLReader::readParamData()");
}
void MyXMLReader::readParam(com_param* param, QString typeName)
{
	try
	{
		//Trace T(QString("MyXMLReader::readParamData param %1 typeName %2").arg(param->name).arg(typeName).toStdString());
		param->name = xml.attributes().value("name").toString();
		param->param_type = xml.attributes().value("type").toString();
		param->description = xml.attributes().value("description").toString();
		if(typeName == "matrix_param")
			param->key = xml.attributes().hasAttribute("key");
		readParamData(param,typeName);
	}
	CATCH_EXCEPTION("MyXMLReader::readParam()");
}

const QList<ComDataForEval>& MyXMLReader::getCommands() const
{
	return com_list;
}

DeviceMsgReader::DeviceMsgReader()
{

}

bool DeviceMsgReader::read(QString fileName)
{
	try
	{
		//Trace T(QString("DeviceMsgReader::read fileName %1").arg(fileName).toStdString());
		QFile file(fileName);
		if (!fileName.isEmpty() && file.open(QFile::ReadOnly | QFile::Text))
		{
			xml.setDevice(&file);
			while (!xml.atEnd())
			{
				xml.readNext();

				if(xml.name() == "device" && xml.isStartElement())//Цикл по устройствам
				{
					QString device_name = xml.attributes().value("name").toString();
					int adr = 0;//адрес устройства
					quint32 ind = 0;//текущий индекс в списке описаний ОКов
					int cur_word_num = 1, cur_sub_adr = -1;
					QVector<BitStrVal> word_bits;//массив описаний бит слова
					QString cur_dev_name = xml.attributes().value("name").toString();
					while(!(xml.name() == "device" && xml.isEndElement()))//Цикл по ОКам устройства
					{
						xml.readNext();

						if ((xml.name() == "ok") && xml.isStartElement())
						{	
							if(!devices_names_map.contains(adr))
								devices_names_map.insert(adr, device_name);

							adr =				xml.attributes().value("mkoAddr").toString().toInt();
							int sub_adr =		xml.attributes().value("mkoSAddr").toString().toInt();
							int word =			xml.attributes().value("mkoWord").toString().toInt();
							int bit_start =		xml.attributes().value("mkoBitStart").toString().toInt();
							int bit_count =		xml.attributes().value("mkoBitCount").toString().toInt();
							QString ok_name =	xml.attributes().value("name").toString();
							QString desc =		xml.attributes().value("descr").toString();

							BitStrVal bs_val(bit_start, bit_count, ok_name, desc);
							while(!(xml.name() == "ok" && xml.isEndElement()))//Цикл по константным знаечниям ОКа
							{
								xml.readNext();
								if ((xml.name() == "state") && xml.isStartElement())
									bs_val.setVal(xml.attributes().value("value").toString().toInt(), xml.attributes().value("descr").toString());
							}
							if(cur_sub_adr == -1)
								cur_sub_adr = sub_adr;
							if((cur_word_num != word) || (cur_sub_adr != sub_adr))//если слово изменилось
							{
								devices_msg.insert(ind, word_bits);
								word_bits.clear();
								cur_word_num = word;
							}

							ind = convertToIndex(adr, sub_adr, word);//преобразуем полученные данные в индекс в списка
							word_bits.push_back(bs_val);

							
						}
					}

					if(!word_bits.isEmpty())//если слов больше нет, добавляем последней массив описаний
					{
						devices_msg.insert(ind, word_bits);
						word_bits.clear();
					}

					devices_names_map.insert(adr, cur_dev_name);
				}
			}
			return !xml.error();
		}
	}
	CATCH_EXCEPTION("DeviceMsgReader::read()");
	return false;
}

