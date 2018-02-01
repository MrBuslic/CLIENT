#include <QtCore>
#include "additional_thread/itc_object.h"
//ИОК - программа \"Информационное обеспечение контроля (испытаний) БКУПИ\"

/**
 *!\class CommandExecutor
 *	\brief Исполнитель команд в консольном режиме исполнения тестов
 *	На выходе формируется папка с датой и временем запуска в которой лежат результаты выполнения ИОКов,
 *	а также файл с общим отчетом о запуске
 */
class CommandExecutor : public QObject
{
	Q_OBJECT
public:
	/**
	 *	\brief Конструктор класса CommandExecutor
	 *	\param parent - родительский графический элемент
	 */
	CommandExecutor()
	{
		connect(&LOGSMODEL::Instance(), SIGNAL(protocolsLineAdded(QString)), this, SLOT(addLine(QString)));			
		connect(ITCObject::Instance().getAutoExecThread().getEvaluator(),	SIGNAL(execFinishAM(bool)), this, SLOT(writeToFile()));
	}
	/**
	 *	\brief Запуск тестового исполнения ИОКа в консольном режиме
	 *	\param fileName - имя файла ИОКа
	 *	\param out_dir - выходная директория
	 */
	void start(QString fileName, QString out_dir)
	{
		try
		{	
			finishExec = false;
			prot_list.clear();
			isNormal = true;
			f_name = (fileName.contains(":")) ? fileName : QString("%1/%2").arg(QCoreApplication::applicationDirPath()).arg(fileName); 
		
			path = out_dir;
			start_dt = ITCObject::Instance().getServerTime();

			QMap<QString, QStringList> errors_map;
			instruments::fullFileCheck(f_name, QFileInfo(f_name).absolutePath(), QStringList(), errors_map, 0, instruments::SEMANTIC);
			QMetaObject::invokeMethod(&ITCObject::Instance(), "hideWaitingImage",
				Qt::ConnectionType::DirectConnection);
			if(errors_map.count()!= 0)
			{
				LOGSMODEL::Instance().addProtocol(QString("Невозможно выполнение файла %1\nСинтаксические ошибки:").arg(f_name));
				for(auto itr(errors_map.begin()), end(errors_map.end()); itr != end; ++itr)
				{
					foreach(const QString& err, itr.value())
						LOGSMODEL::Instance().addProtocol(QString("%1 %2").arg(itr.key()).arg(err));
				}
					
				isNormal = false;	
				writeToFile();
			}
			else
			{
				ITCObject::Instance().setEvalParam(Evaluator::DEBUG, false);
				ITCObject::Instance().evalFile(f_name);
			}
		}
		CATCH_EXCEPTION("CommandExecutor::start()");
	}
	/**
	 *	\brief Возвращает флаг окончания выполнения ИОКа
	 *	\return Флаг окончания выполнения ИОКа
	 */
	bool isFinishExec()
	{
		return finishExec;
	}
public slots:
	/**
	 *	\brief Добавление к имени файла конечного результата выполнения ИОКа
	 *	\param line - строка с протоколом выполнения ИОКа
	 */
	void addLine(QString line)
	{
		try
		{
			prot_list.push_back(line);
			if(line.contains("Ошибка") || line.contains("НЕ НОРМА") || line.contains("Нет доступа к серверу"))
				isNormal = false;
		}
		CATCH_EXCEPTION("CommandExecutor::addLine()");
	}
	/**
	 *	\brief Запись результатов выполнения в файл и в общий отчет запуска
	 */
	void writeToFile()
	{
		try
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
		CATCH_EXCEPTION("CommandExecutor::writeToFile()");
	}
private:
	///Выходная директория
	QString path;
	///Время и дата начала запуска
	QString start_dt;
	///Имя текущего исполняемого файла
	QString f_name;
	///Флаг наличия ошибок при исолнении
	bool isNormal;
	///Список сообщений ротокола текущего исполняемого файла ИОК
	QStringList prot_list;
	///Флаг завершения исполнения ИОКа
	bool finishExec;
	
};
