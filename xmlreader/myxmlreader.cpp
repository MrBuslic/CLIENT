#include "myxmlreader.h"
#include <msxml6.h>
#include <QtGui>
#include <atlbase.h> // Includes CComVariant and CComBSTR.

QString BitStrVal::getStrVal(int bit_val)
{
	QString str = vals.value(bit_val);
	if(str.isEmpty())
		return "Значение не известно!";
	return str;
}
void BitStrVal::setVal(int bit_val, QString str)
{
	int tmp_size = QString::number(bit_val,2).count();
	if(count<tmp_size)
		count = tmp_size;
	vals.insert(bit_val,str);
}


MyXMLReader::MyXMLReader()
{

}
bool MyXMLReader::openFile(QString fileName, QString& err_str)
{
	try
	{
    if (fileName.isEmpty())
        throw QString("Имя файла незадано!");

    QFile file(fileName);
    if (!file.open(QFile::ReadOnly | QFile::Text))
         throw QString("Невозможно открыть файл %1:\n%2.").arg(fileName).arg(file.errorString());

	QString err_str="";
	if(!xmlValidate(fileName, err_str))
		 throw err_str;

    if (!read(&file))
         throw QString("Ошибка при чтении файла %1:\n\n%2").arg(fileName).arg(errorString());
	}
	catch(QString& err)
	{
		err_str = err;
		return false;
	}
    return true;
}

bool MyXMLReader::xmlValidate(QString fileName, QString& err_str)
{
	try
	{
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

			long line =0, line_pos =0;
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
	}
	catch(std::exception& exp)
	{
		err_str = exp.what();
		return false;
	}
	return true;
}

bool MyXMLReader::read(QIODevice *device)
{
    xml.setDevice(device);
    if (xml.readNextStartElement())
        readXML();
    else
        xml.raiseError("Ошибка при чтении элемента!");
    return !xml.error();
}

QList<Module*> MyXMLReader::getModules()
{
    return modules;
}

QString MyXMLReader::errorString() const
{
    return QString("%1\nLine %2, column %3")
            .arg(xml.errorString())
            .arg(xml.lineNumber())
            .arg(xml.columnNumber());
}

void MyXMLReader::readXML()
{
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

void MyXMLReader::readModule(Module* module)
{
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

void MyXMLReader::readCommand(Command* command)
{
    command->name = xml.attributes().value("name").toString();
	command->header = xml.attributes().value("header").toString();
	com_map.insert(command->name,command->header);
    while(!(xml.name()=="command" && xml.isEndElement()))
    {
        xml.readNext();
        if(xml.name() == "param" && xml.isStartElement())
        {
            com_param* param = new com_param;
            readParam(param,"param");
            command->params.push_back(param);
        }
    }

}
void MyXMLReader::readParamMask(com_param* param, QString _name)
{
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
	param->mask.insert(key,mask_param_list);
}

void MyXMLReader::readParamData(com_param* param, QString _name)
{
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
void MyXMLReader::readParam(com_param* param,QString typeName)
{
    param->name = xml.attributes().value("name").toString();
    param->param_type = xml.attributes().value("type").toString();
	param->description = xml.attributes().value("description").toString();
	if(typeName == "matrix_param")
		param->key = xml.attributes().hasAttribute("key");
    readParamData(param,typeName);
}

QMap<QString,QString> MyXMLReader::getCommands()
{
	return com_map;
}
bool IndicatorsReader::read(QString fileName)
{
	QFile file(fileName);
	if (!fileName.isEmpty()&&file.open(QFile::ReadOnly | QFile::Text))
	{
		xml.setDevice(&file);
		while (!xml.atEnd())
		{
			xml.readNext();
			if (xml.name() == "indicator" && xml.isStartElement())
			{
				QStringList functions;
				QString name = xml.attributes().value("name").toString();	
				functions.push_back(xml.attributes().value("head").toString());
				QString set_func_head = xml.readElementText();
				if(set_func_head!="")
					functions.push_back(set_func_head);
				indicators.insert(name,functions);
			}
		}
		return !xml.error();
	}
	return false;
}
DeviceMsgReader::DeviceMsgReader() : indexes_count(3)
{
	indexes = new int[indexes_count];
	tag_names = new QString[indexes_count+2];

	tag_names[0] = "addr";
	tag_names[1] = "sub_addr";
	tag_names[2] = "word";
	tag_names[3] = "bit";
	tag_names[4] = "str";
	createEmptyDevicesMsg();
}
bool DeviceMsgReader::read(QString fileName)
{
	QFile file(fileName);
	if (!fileName.isEmpty()&&file.open(QFile::ReadOnly | QFile::Text))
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
	return false;
}

void DeviceMsgReader::createEmptyDevicesMsg()
{
	for(int i=0;i<32;i++)
	{
		QVector<QVector<QVector<BitStrVal> > > sub_addr_vect;
		for(int j=0;j<32;j++)
		{
			QVector<QVector<BitStrVal> > empty_vect;
			for(int j=0;j<32;j++)
			{
				QVector<BitStrVal> bit_vect;
				empty_vect.push_back(bit_vect);
			}
			sub_addr_vect.push_back(empty_vect);
		}
		devices_msg.push_back(sub_addr_vect);
	}
}
void DeviceMsgReader::readTag(int parent_ind)
{
	int tmp_num = xml.attributes().value("num").toString().toInt();
	if(parent_ind<indexes_count)
		indexes[parent_ind] = tmp_num;
	if(parent_ind==indexes_count)
	{
		BitStrVal bsv;
		bsv.setStartBitNum(tmp_num);
		devices_msg[indexes[0]][indexes[1]][indexes[2]].push_back(bsv);
	}	
	while(!(xml.name() == tag_names[parent_ind] && xml.isEndElement()))//Цикл по сообщениям внутри блока
	{
		xml.readNext();
		if ((xml.name() == tag_names[parent_ind+1]) && xml.isStartElement())
		{					
			if(parent_ind==indexes_count)
			{
				if (xml.name() == tag_names[parent_ind+1] && xml.isStartElement())
				{
					int bit_num = xml.attributes().value("val").toString().toInt(0,16);
					devices_msg[indexes[0]][indexes[1]][indexes[2]].last().setVal(bit_num,xml.readElementText());
				}
			}
			else
				readTag(parent_ind+1);
		}

	}
}


