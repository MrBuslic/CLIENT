#include "js_io.h"
#include "../logs/logs_model.h"

void IO::saveFile(const QString& outDir, const QString& fileName, const QString& content)
{
	try
	{
		QFile file(QString("%1/%2").arg(outDir).arg(fileName));
		file.open(QIODevice::WriteOnly);
		QTextStream out(&file);
		out.setCodec("UTF-8");
		out << content;
		file.close();
	}
	CATCH_EXCEPTION("IO::saveFile()");
}
QString IO::readFile(const QString& path)
{
	try
	{
		QFile file(path);
		if(!file.open(QIODevice::ReadOnly))
			return "";

		QTextStream in(&file);
		in.setCodec("UTF-8");
		return in.readAll();
	}
	CATCH_EXCEPTION("IO::readFile()");
	return "";
}
void IO::mkPath(QString path)
{
	try
	{
		QDir new_dir(path);
		if(!new_dir.exists(path))
			new_dir.root().mkpath(path);
	}
	CATCH_EXCEPTION("IO::mkPath()");
}
QStringList IO::ls(const QString& dir, int recurse, QStringList _allFiles, QString _path)
{
	try
	{
		if(_path.isEmpty())
			_path = dir;

		if(dir.isEmpty())
			return _allFiles;

		if(!recurse) 
			++recurse;

		if(!QFile::exists(dir))
			return QStringList();

		QStringList files;
		if(dir.right(3) ==".js")
		{
			files.append(dir);
			return files;
		}
		QDir cur_dir(dir);
		files = cur_dir.entryList(QDir::Files);
	
		for(int i = 0, end = files.count(); i < end; ++i)
			_allFiles.append(QString("%1/%2").arg(cur_dir.path()).arg(files.at(i)));

		QStringList dirs = cur_dir.entryList(QDir::AllDirs);
		if((dirs.count() > 0) && (recurse - 1))
		{
			for(int i = 0, end = dirs.count(); i < end; ++i)
				_allFiles.append(ls(QString("%1/%2").arg(cur_dir.path()).arg(dirs.at(i)), recurse, _allFiles, _path));
		}
		return _allFiles;
	}
	CATCH_EXCEPTION("IO::ls()");
	return QStringList();
}