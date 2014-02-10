#include "myxmlreader.h"
#include "../logs/logs_model.h"
#include <atlbase.h> // Includes CComVariant and CComBSTR.
#include <msxml6.h>
#include <QtGui>

MyXMLReader::MyXMLReader()
{

}
bool MyXMLReader::openFile(QString fileName, QString& err_str)
{
	try
	{
		Trace T(QString("MyXMLReader::openFile fileName %1 err_str %2").arg(fileName).arg(err_str).toStdString());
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
		Trace T(QString("MyXMLReader::xmlValidate fileName %1 err_str %2").arg(fileName).arg(err_str).toStdString());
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
		Trace T("MyXMLReader::read");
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
	Trace T("MyXMLReader::getModules");
    return modules;
}

QString MyXMLReader::errorString() const
{
	Trace T("MyXMLReader::errorString");
    return QString("%1\nLine %2, column %3")
            .arg(xml.errorString())
            .arg(xml.lineNumber())
            .arg(xml.columnNumber());
}

void MyXMLReader::readXML()
{
	try
	{
		Trace T("MyXMLReader::readXML");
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
		Trace T(QString("MyXMLReader::readModule module %1").arg(module->name).toStdString());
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
		Trace T(QString("MyXMLReader::readCommand command %1").arg(command->name).toStdString());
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
		Trace T(QString("MyXMLReader::readParamMask param %1 _name %2").arg(param->name).arg(_name).toStdString());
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
		Trace T(QString("MyXMLReader::readParamData param %1 _name %2").arg(param->name).arg(_name).toStdString());
		while(!(xml.name()==_name && xml.isEndElement()))
		{
			xml.readNext();
			if(xml.name() == "value" && xml.isStartElement())
				param->fix_values.push_back(xml.readElementText());
			if(xml.name() == "default" && xml.isStartElement())
				param->default_value=xml.readElementText();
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
		Trace T(QString("MyXMLReader::readParamData param %1 typeName %2").arg(param->name).arg(typeName).toStdString());
		param->name = xml.attributes().value("name").toString();
		param->param_type = xml.attributes().value("type").toString();
		param->description = xml.attributes().value("description").toString();
		if(typeName == "matrix_param")
			param->key = xml.attributes().hasAttribute("key");
		readParamData(param,typeName);
	}
	CATCH_EXCEPTION("MyXMLReader::readParam()");
}

QList<ComDataForEval>& MyXMLReader::getCommands()
{
	return com_list;
}

DeviceMsgReader::DeviceMsgReader() : indexes_count(3)
{
	Trace T("DeviceMsgReader::DeviceMsgReader");
	indexes = QVector<int>(indexes_count);
	tag_names << "addr" << "sub_addr" << "word" << "bit" << "str";
	devices_msg.fill(QVector<QVector<QVector<BitStrVal> > >().fill(QVector<QVector<BitStrVal> >().fill(QVector<BitStrVal>(), 64), 64), 64);
}

bool DeviceMsgReader::read(QString fileName)
{
	try
	{
		Trace T(QString("DeviceMsgReader::read fileName %1").arg(fileName).toStdString());
		QFile file(fileName);
		if (!fileName.isEmpty() && file.open(QFile::ReadOnly | QFile::Text))
		{
			xml.setDevice(&file);
			while (!xml.atEnd())
			{
				xml.readNext();
				if (xml.name() == tag_names[0] && xml.isStartElement())//Цикл по устройствам
					readTag(0);
			}
			return !xml.error();
		}
	}
	CATCH_EXCEPTION("DeviceMsgReader::read()");
	return false;
}


void DeviceMsgReader::readTag(int parent_ind)
{
	try
	{
		Trace T(QString("DeviceMsgReader::readTag parent_ind %1").arg(parent_ind).toStdString());
		int tmp_num = xml.attributes().value("num").toString().toInt();
		if(parent_ind < indexes_count)
			indexes[parent_ind] = tmp_num;

		if(parent_ind == indexes_count)
		{
			auto tmp_arr_tmp = devices_msg[indexes[0]][indexes[1]][indexes[2]];
			auto f_itr = std::find_if(tmp_arr_tmp.begin(), tmp_arr_tmp.end(), [tmp_num](BitStrVal& val){return (val.getStartBitNum() == tmp_num);});
			if(f_itr == tmp_arr_tmp.end())
				devices_msg[indexes[0]][indexes[1]][indexes[2]].push_back(BitStrVal(tmp_num, xml.attributes().value("name").toString(), xml.attributes().value("descr").toString()));
		}
		while(!(xml.name() == tag_names[parent_ind] && xml.isEndElement()))//Цикл по сообщениям внутри блока
		{
			xml.readNext();
			if ((xml.name() == tag_names[parent_ind + 1]) && xml.isStartElement())
			{					
				if(parent_ind==indexes_count)
				{
					if (xml.name() == tag_names[parent_ind + 1] && xml.isStartElement())
					{
						int bit_num = xml.attributes().value("val").toString().toInt(0, 16);
						devices_msg[indexes[0]][indexes[1]][indexes[2]].last().setVal(bit_num, xml.readElementText());
					}
				}
				else
					readTag(parent_ind + 1);
			}

		}
	}
	CATCH_EXCEPTION("DeviceMsgReader::readTag()");
}


