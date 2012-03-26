#include <QtCore>
#include "additional_thread/execThread.h"

class CommandExecutor : public QObject
{
	Q_OBJECT
public:
	CommandExecutor()
	{
		connect(&LOGSMODEL::Instance(), SIGNAL(protocolsLineAdded(QString)), this, SLOT(addLine(QString)));			
		connect(&ITCObject::Instance().getAutoExecThread(),	SIGNAL(execFinishAM(bool)), this, SLOT(writeToFile()));
	}
	void start(QString fileName, QString out_dir)
	{
		finishExec = false;
		prot_list.clear();
		isNormal = true;
		f_name = (fileName.contains(":")) ? fileName : QString("%1/%2").arg(QCoreApplication::applicationDirPath()).arg(fileName); 
		
		path = out_dir;
		start_dt = instruments::getCurDT();

		QStringList err_list = instruments::checkFile(f_name);
		if(err_list.count()!= 0)
		{
			LOGSMODEL::Instance().addProtocol(QString("Невозможно выполнение файла %1\nСинтаксические ошибки:").arg(f_name));
			for(int j = 0; j < err_list.count(); j++)
				LOGSMODEL::Instance().addProtocol(QString("%1 %2").arg(f_name).arg(err_list[j]));
			isNormal = false;	
			writeToFile();
		}
		else
		{
			ITCObject::Instance().setFilePath(f_name);
			ITCObject::Instance().getAutoExecThread().setDebug(false);
			SetEvent(ITCObject::Instance().autoThreadExec);
		}
	}
	bool isFinishExec()
	{
		return finishExec;
	}
public slots:
	void addLine(QString line)
	{
		prot_list.push_back(line);
		if(line.contains("Ошибка") || line.contains("НЕ НОРМА") || line.contains("Нет доступа к серверу"))
			isNormal = false;
	}
	void writeToFile()
	{
		QRegExp rx("(/|\\\\).*$");
		rx.lastIndexIn(f_name);

		QString log_file = QString("%1/%2_%3_%4.log").arg(path).arg(rx.cap().remove(QRegExp("/|\\\\|\\.js"))).arg(start_dt).arg(isNormal ? "Успешно": "Ошибка");
		QFile file(log_file);
		file.open(QIODevice::WriteOnly | QIODevice::Text);

		while(prot_list.count() > 0)
			file.write(prot_list.takeFirst().toUtf8()+"\n");

		file.close();
		finishExec = true;
	}
private:
	QString path;
	QString start_dt;
	QString f_name;
	bool isNormal;
	QStringList prot_list;
	bool finishExec;
	
};
