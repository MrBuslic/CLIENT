#include "ProtocolDialog.h"
#include "../common_functions/instruments.h"
CompareDialog::CompareDialog(QWidget *parent):QDialog(parent)
{
	setFont(instruments::firstFont());
	QVBoxLayout* v_layout = new QVBoxLayout(this);
	model = new QStandardItemModel();
	
	view = new QListView();
	view->setModel(model);
	view->setFont(instruments::firstFont());

	start_comp_btn = new QPushButton("Сравнить");
	canсel_btn = new QPushButton("Отмена");
	QHBoxLayout* h_layout = new QHBoxLayout;
	h_layout->addWidget(start_comp_btn);
	h_layout->addWidget(canсel_btn);
	v_layout->addWidget(view);
	v_layout->addLayout(h_layout);

	connect(canсel_btn,SIGNAL(clicked()),this,SLOT(accept()));
	connect(start_comp_btn,SIGNAL(clicked()),this,SLOT(startCompare()));
}
void CompareDialog::setDataList(QStringList protList)
{	
	model->clear();
	protList.removeOne(fileName);
	foreach(QString str,protList)
	{
		str.chop(4);
		str.remove(common_name+"_");
		QStandardItem* item = new QStandardItem(str);
		item->setFlags(Qt::ItemIsEnabled|Qt::ItemIsSelectable);
		model->appendRow(item);
	}
}
void CompareDialog::startCompare()
{
	QString str = view->currentIndex().data().toString();
	if(str=="")
		return (void)QMessageBox::critical(0,"Ошибка сравнения","Выберите протокол из списка.");
	QProcess *proc = new QProcess;
	QString dir_path = QCoreApplication::applicationDirPath()+"/"+instruments::protocolsPath();
	QString r_file = dir_path+"/"+common_name+"_"+str+".log";
	proc->start("WinMergeU /e /x /m /u /wl /wr \""+dir_path+"/"+fileName+"\" \""+r_file+"\"");
	accept();
}
void CompareDialog::setFileName(QString _fileName)
{
	fileName = _fileName;
	common_name = fileName.split("_").at(0);
}
ProtocolDialog::ProtocolDialog(QWidget* parent):QDialog(parent)
{
	QHBoxLayout* h_layout = new QHBoxLayout(this);

	setFont(instruments::firstFont());
	status = new Status_Group(this);
	status->getTestButton()->hide();
	status_model = new QStandardItemModel();
	status->setDefaultModel(status_model);
	
	list_model = new QStandardItemModel;

	sfp_model = new QSortFilterProxyModel();
    sfp_model->setFilterRegExp(".*");
    sfp_model->setSourceModel(list_model);

	list = new QListView;
	list->setModel(sfp_model);
	list->setMinimumSize(500,300);
	list->setFont(instruments::firstFont());

	QGroupBox* grb = new QGroupBox("Управление протоколом");
	QGridLayout* grid_layout = new QGridLayout(grb);
	
	QPushButton* compare_btn = new QPushButton("Сравнить с...");
	
	search_field = new QLineEdit();
	grid_layout->addItem(new QSpacerItem(40,20,QSizePolicy::Expanding,QSizePolicy::Expanding),0,0);
	grid_layout->addWidget(compare_btn,0,1);
	grid_layout->addWidget(new QLabel("Содержит"),1,0);
	grid_layout->addWidget(search_field,1,1);

	QVBoxLayout* v_layout = new QVBoxLayout;

	v_layout->addWidget(status);
	v_layout->addWidget(grb);

	h_layout->addWidget(list);
	h_layout->addLayout(v_layout);
	setTableHeader();
	compare_dialog = new CompareDialog();
	connect(compare_btn,	SIGNAL(clicked()),				this,SLOT(makeCompareDialog()));
	connect(list,			SIGNAL(clicked(QModelIndex)),	this,SLOT(changeStatus(QModelIndex)));
	connect(search_field,	SIGNAL(textChanged(QString)),	this,SLOT(renewList(QString)));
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
void ProtocolDialog::loadData(const QString& procPath,const QString& fileName)
{
	compare_dialog->setFileName(fileName);
	prot_common_name = fileName.split("_").at(0);
	list_model->clear();
	QFile file(procPath+"/"+fileName);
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
		QStandardItem* device_item = new QStandardItem(values.at(j).toString());
		device_item->setFlags(Qt::ItemIsEnabled|Qt::ItemIsSelectable);
		QStandardItem* status_item = new QStandardItem(values.at(j+1).toString());
		status_item->setFlags(Qt::ItemIsEnabled|Qt::ItemIsSelectable);
		std_list.append(device_item);
		std_list.append(status_item);
		status_model->appendRow(std_list);
	}
}

void ProtocolDialog::makeCompareDialog()
{
	QStringList log_filters;
	QDir dir(QCoreApplication::applicationDirPath()+"/"+instruments::protocolsPath());
	log_filters.append(prot_common_name+"_*.log");
	compare_dialog->setDataList(dir.entryList(log_filters,QDir::NoDotAndDotDot|QDir::Files));
	compare_dialog->exec();
}
void ProtocolDialog::renewList(QString str)
{
	sfp_model->setFilterRegExp(str);
	sfp_model->sort(0);
}