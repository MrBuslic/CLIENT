#include "ProtocolDialog.h"
#include "../common_functions/instruments.h"

ProtocolDialog::ProtocolDialog(QWidget* parent):QDialog(parent)
{
	setFont(instruments::firstFont());
	status = new Status_Group(this);
	status->getTestButton()->hide();
	status_model = new QStandardItemModel();
	status->setDefaultModel(status_model);
	list = new QListView;
	list_model = new QStandardItemModel;
	list->setModel(list_model);
	list->setMinimumSize(500,400);
	QVBoxLayout* v_layout = new QVBoxLayout;
	QHBoxLayout* h_layout = new QHBoxLayout(this);
	
	h_layout->addWidget(list);
	h_layout->addLayout(v_layout);
	v_layout->addWidget(status);
	setTableHeader();
	connect(list,SIGNAL(clicked(QModelIndex)),this,SLOT(changeStatus(QModelIndex)));	
}
void ProtocolDialog::setDate(const QString& date)
{
	makeTimeMap(date);
}
void ProtocolDialog::loadData(const QString& fileName)
{
	list_model->clear();
	QFile file(fileName);
	if(!file.open(QIODevice::ReadOnly | QIODevice::Text))
		return;
	QTextStream in(&file);
	while(!in.atEnd())
	{
		QStandardItem* item = new QStandardItem(in.readLine());
		item->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
		list_model->appendRow(item);
	}
	file.close();
}
void ProtocolDialog::setTableHeader()
{
	QStringList header;
	header.append("Устройство");
	header.append("Состояние");
	status_model->setHorizontalHeaderLabels(header);
}
void ProtocolDialog::changeStatus(const QModelIndex &index)
{
	QString str = index.data(Qt::DisplayRole).toString();
	QRegExp rx("\\d+\\:\\d+\\:\\d+\\.\\d+\\s.*");
	status_model->clear();
	setTableHeader();
	if(!rx.exactMatch(str))
		return;
	str = str.left(str.indexOf(' '));
	QStringList keys = m_data.keys();
	int i=1;
	while(i<keys.count()&&QString::compare(str,keys.at(i))>=0)
	{i++;}
	QVariantList values = m_data.value(keys.at(i-1)).toList();
	for(int j=0;j<values.count();j+=2)
	{
		QList<QStandardItem*> std_list;
		std_list.append(new QStandardItem(values.at(j).toString()));
		std_list.append(new QStandardItem(values.at(j+1).toString()));
		status_model->appendRow(std_list);
	}
}
void ProtocolDialog::makeTimeMap(QString date)
{
	QFile file(QCoreApplication::applicationDirPath()+"/StatusLogs/"+QDate::fromString(date,"yyyy.MM.dd").toString("dd.MM.yyyy")+"_statusLog.txt");
	if(!file.open(QIODevice::ReadOnly | QIODevice::Text))
		return ;
	QTextStream in(&file);
	while(!in.atEnd())
	{
		QString str = in.readLine(); 
		if(str.contains(QString("Время")))
		{
			QStringList values;
			foreach(QString val,in.readLine().split("|"))
				values.append(val.split("="));
			m_data.insert(str.split("Время: ").at(1),values);
		}
		
	}
	file.close();
}