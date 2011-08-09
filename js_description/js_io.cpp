#include "js_io.h"


void IO::saveFile(const QString& outDir,const QString& fileName, const QString& content)
{
	QFile file(outDir+"/"+fileName);
	file.open(QIODevice::WriteOnly);
	QTextStream out(&file);
	out.setCodec("UTF-8");
	out<<content;
	file.close();
}
QString IO::readFile(const QString& path)
{
	QFile file(path);
	if(!file.open(QIODevice::ReadOnly))
		return "";
	QTextStream in(&file);
	in.setCodec("UTF-8");
	return in.readAll();
}
void IO::mkPath(QString path)
{
	QDir new_dir(path);
	if(!new_dir.exists(path))
		new_dir.root().mkpath(path);
}
QStringList IO::ls(const QString& dir, int recurse,QStringList _allFiles,QString _path)
{
	if(_path =="")
		_path = dir;
	if(dir=="")
		return _allFiles;
	if(recurse==0) 
		recurse++;
	if(!QFile::exists(dir))
		return QStringList();
	QStringList files;
	if(dir.right(3)==".js")
	{
		files.append(dir);
		return files;
	}
	QDir cur_dir(dir);
	files = cur_dir.entryList(QDir::Files);
	for(int i =0;i<files.count();i++)
		_allFiles.append(cur_dir.path()+"/"+files.at(i));
	QStringList dirs = cur_dir.entryList(QDir::AllDirs);
	if(dirs.count()>0&&recurse-1!=0)
	{
		for(int i =0;i<dirs.count();i++)
			_allFiles.append(ls(cur_dir.path()+"/"+dirs.at(i),recurse,_allFiles, _path));
	}
	return _allFiles;

}