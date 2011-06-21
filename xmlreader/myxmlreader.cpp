#include "myxmlreader.h"

#include <QtGui>



MyXMLReader::MyXMLReader()
{

}
QString MyXMLReader::openFile(QString fileName)
{
    if (fileName.isEmpty())
        return "Имя файла незадано!";
    QFile file(fileName);
    if (!file.open(QFile::ReadOnly | QFile::Text))
        return QString("Невозможно открыть файл %1:\n%2.")
                .arg(fileName)
                .arg(file.errorString());
    if (!read(&file))
        return QString("Ошибка при чтении файла %1:\n\n%2")
        .arg(fileName)
        .arg(errorString());
    return "SUCCESS!";
}

bool MyXMLReader::read(QIODevice *device)
{
    xml.setDevice(device);
    if (xml.readNextStartElement())
        readXML();
    else
        xml.raiseError(QObject::tr("Ошибка при чтении элемента!"));
    return !xml.error();
}

QVector<Module*> MyXMLReader::getModules()
{
    return modules;
}

QString MyXMLReader::errorString() const
{
    return QObject::tr("%1\nLine %2, column %3")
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
    while(!(xml.name()=="command" && xml.isEndElement()))
    {
            xml.readNext();
            if(xml.name() == "param" && xml.isStartElement())
            {
                com_param* param = new com_param;
                readParam(param);
                command->params.push_back(param);
            }
    }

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
			param->leftlimit = xml.attributes().value("left").toString();
			param->rightlimit = xml.attributes().value("right").toString();
			param->step = xml.attributes().value("step").toString();
		}
		if(xml.name() == "matrix_param" && xml.isStartElement())
		{
			com_param* matrix_param = new com_param;
			readMatrixParam(matrix_param);
			param->matrix_params.push_back(matrix_param);
		}
		if(xml.name() == "key" && xml.isStartElement())
		{
			com_param* key = new com_param;
			readKey(key);
			param->key = key;
		}
    }
}
void MyXMLReader::readParam(com_param* param)
{
    param->name = xml.attributes().value("name").toString();
    param->param_type = xml.attributes().value("type").toString();
	param->description = xml.attributes().value("description").toString();
    readParamData(param,"param");
}

void MyXMLReader::readMatrixParam(com_param* param)
{
    param->param_type = xml.attributes().value("type").toString();
	if(xml.attributes().hasAttribute("description"))
		param->description = xml.attributes().value("description").toString();
    readParamData(param,"matrix_param");
}
void MyXMLReader::readKey(com_param* param)
{
    param->param_type = xml.attributes().value("type").toString();
    readParamData(param,"key");
}