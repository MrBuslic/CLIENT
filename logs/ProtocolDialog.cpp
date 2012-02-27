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
	QString dir_path = instruments::protocolsFullPath();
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
	QFile file(QString("%1/%2/%3_statusLog.txt").arg(QCoreApplication::applicationDirPath()).arg(instruments::getStatusLogDir()).arg(date));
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
		createStatusItem(status_model->invisibleRootItem(),values.at(j).toString().split("/"),values.at(j+1).toString());
	status->expandAll();
}
QStandardItem* ProtocolDialog::findTreeItemChild(QStandardItem *parent, QString text)
{
    for(int i=0;i<parent->rowCount();i++)
    {
        if(parent->child(i,0)->text() == text)
            return parent->child(i,0);
    }
    return NULL;
}
void ProtocolDialog::createStatusItem(QStandardItem *parent, QStringList keys_list, QString status)
{
    QString tmp_str = keys_list.takeFirst();
    QStandardItem* tmp_item = findTreeItemChild(parent,tmp_str);
    int rows = parent->rowCount();
	if((keys_list.count() == 0) && (tmp_item != NULL))
		return parent->child(tmp_item->row(),1)->setText(status);
    if(tmp_item == NULL)
    {
        tmp_item = new QStandardItem(tmp_str);
        tmp_item->setFlags(Qt::ItemIsEnabled|Qt::ItemIsSelectable);
        parent->setChild(rows,0,tmp_item);
    }
    if(keys_list.count() == 0)
    {
        QStandardItem* status_item = new QStandardItem(status);
        status_item->setFlags(Qt::ItemIsEnabled|Qt::ItemIsSelectable);
        parent->setChild(rows,1,status_item);
    }
    else
       createStatusItem(tmp_item,keys_list,status);
}
void ProtocolDialog::makeCompareDialog()
{
	QStringList log_filters;
	QDir dir(instruments::protocolsFullPath());
	log_filters.append(prot_common_name+"_*.log");
	compare_dialog->setDataList(dir.entryList(log_filters,QDir::NoDotAndDotDot|QDir::Files));
	compare_dialog->exec();
}
void ProtocolDialog::renewList(QString str)
{
	sfp_model->setFilterRegExp(str);
	sfp_model->sort(0);
}

ComparePartWidget::ComparePartWidget(QWidget* parent) : QWidget(parent), previous_time("")
{
	QVBoxLayout* v_layout = new QVBoxLayout(this);
	tab_w = new QTabWidget();

	log_model = new QStandardItemModel();
	log_view = new QListView();
	log_view->setModel(log_model);

	prot_model = new QStandardItemModel();
	prot_view = new QListView();
	prot_view->setModel(prot_model);

	tab_w->addTab(log_view,"Журнал");
	tab_w->addTab(prot_view,"Протокол");

	tab_w->setCurrentIndex(1);

	status_model = new QStandardItemModel();
	status_table = new QTableView();
	
	v_layout->addWidget(status_table);
	v_layout->addWidget(tab_w);

	connect(log_view,  SIGNAL(clicked(QModelIndex)), this, SLOT(changeStatus(QModelIndex)));
	connect(log_view,  SIGNAL(clicked(QModelIndex)), this, SIGNAL(changeRow(QModelIndex)));
	connect(prot_view, SIGNAL(clicked(QModelIndex)), this, SLOT(changeStatus(QModelIndex)));
	connect(prot_view, SIGNAL(clicked(QModelIndex)), this, SIGNAL(changeRow(QModelIndex)));
}

void ComparePartWidget::changeStatus(const QModelIndex &index)
{
	QString cur_time = index.data(Qt::UserRole).toString();

	if(previous_time == cur_time)
		return;

	previous_time = cur_time;

	status_model->clear();
	
	QStringList keys = status_map.keys();
	int i = 0;
	while((i < keys.count())&& (cur_time.compare(keys[i]) >= 0))
	{++i;}

	QStringList values = status_map.value(keys[i-1]);

	for(int j = 0; j<values.count(); j+=2)
	{
		QList<QStandardItem*> std_list;
		QStandardItem* device_item = new QStandardItem(values[j]);
		device_item->setFlags(Qt::ItemIsEnabled|Qt::ItemIsSelectable);

		QStandardItem* status_item = new QStandardItem(values[j+1]);
		status_item->setFlags(Qt::ItemIsEnabled|Qt::ItemIsSelectable);

		std_list.append(device_item);
		std_list.append(status_item);
		status_model->appendRow(std_list);
	}
}
void ComparePartWidget::setModelData(log_type l_type, QList<QStandardItem*> data_list)
{
	QStandardItemModel*  model = (l_type == LOGS) ? log_model : prot_model;
	for(int i=0; i<data_list.count(); ++i)
		model->appendRow(data_list[i]);
}
void ComparePartWidget::setIndex(const QModelIndex& index)
{
	static_cast<QListView*>(tab_w->currentWidget())->setCurrentIndex(index);
	changeStatus(index);
}

AdvancedProtocolDialog::AdvancedProtocolDialog(QWidget* parent)
{
	QHBoxLayout* h_layout = new QHBoxLayout(this);
	
	left_side = new ComparePartWidget();
	right_side = new ComparePartWidget();

	h_layout->addWidget(left_side);
	h_layout->addWidget(right_side);

	connect(left_side,  SIGNAL(changeStatus(QModelIndex)), right_side, SLOT(setIndex(QModelIndex)));
	connect(right_side, SIGNAL(changeStatus(QModelIndex)), left_side,  SLOT(setIndex(QModelIndex)));
}


QMap<QString,QStringList> AdvancedProtocolDialog::makeTimeMap(QString fileName, QString start_time, QString end_time)
{
	QMap<QString,QStringList> ret_map;

	QFile file(fileName);

	if(file.open(QIODevice::ReadOnly | QIODevice::Text))
	{
		QTextStream in(&file);

		while(!in.atEnd())
		{
			QString str = in.readLine(); 

			if(str.contains(QString("Время")))
			{
				QStringList values;
				QString cur_time = str.remove(QRegExp("^.*Время: "));
				
				if((cur_time >= start_time) && (cur_time <= end_time))
				{
					foreach(QString val, in.readLine().split("|"))
						values.append(val.split("="));

					ret_map.insert(cur_time,values);
				}
			}
		}

		file.close();
	}
	return ret_map;
}

QList<QStandardItem*> AdvancedProtocolDialog::loadProtocolData(QString fileName, QString& start_time, QString& end_time)
{
	QList<QStandardItem*>  ret_list;

	QFile file(fileName);

	if(file.open(QIODevice::ReadOnly | QIODevice::Text))
	{
		QTextStream in(&file);

		QRegExp rx("\\d\\d\\.\\d\\d\\.\\d\\d");//Регулярное выражение метки даты и времени
		QString cur_time = "";
		QRegExp time_rx("\\d+\\:\\d+\\:\\d+");
		int pos = rx.lastIndexIn(fileName);

		if (pos > -1) //Из имени файла протокола ИОК берем время начала
			start_time = rx.cap(0).replace('.',':');
		
		while(!in.atEnd())
		{ 
			QString str = in.readLine(); 
			pos = time_rx.indexIn(str);

			if (pos > -1) //Проверяем есть ли метка времени в строке
				cur_time = time_rx.cap(0);

			//if((cur_time > start_time) && (cur_time > end_time))
			if(cur_time >= start_time)
			{
				QStandardItem* item = new QStandardItem(str);
				item->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
				item->setData(cur_time,Qt::UserRole);
				
				ret_list.push_back(item);
			}

		}
		file.close();

		end_time = cur_time;
	}
	return ret_list;
}
QList<QStandardItem*> AdvancedProtocolDialog::loadLogData(QString fileName, QString start_time, QString end_time)
{

	QList<QStandardItem*>  ret_list;

	QFile file(fileName);
	
	if(!file.open(QIODevice::ReadOnly | QIODevice::Text))
	{
		QTextStream in(&file);

		QRegExp rx("_\\d+\\.\\d+\\.\\d+_");//Регулярное выражение метки времени
		QString cur_time = "";

		while(!in.atEnd())
		{
			QString str = in.readLine(); 

			int pos = rx.indexIn(str);
			if (pos > -1) //Проверяем есть ли метка времени в строке
				cur_time = rx.cap(0).remove('_');

			if((cur_time >= start_time) && (cur_time <= end_time))
			{
				QStandardItem* item = new QStandardItem(str);
				item->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
				item->setData(cur_time,Qt::UserRole);
				
				ret_list.push_back(item);
			}

		}
		file.close();
	}
	return ret_list;
}
void AdvancedProtocolDialog::setDataToSide(QString log_fname, QString prot_fname, QString status_file, sides side)
{
	
	QString start_time = "";
	QString end_time = "";

	QList<QStandardItem*> prot_data = loadProtocolData(prot_fname, start_time, end_time);

	ComparePartWidget* part_widget = (side == LEFT) ? left_side : right_side;

	part_widget->setStatusMap(makeTimeMap(status_file, start_time, end_time));
	
	QList<QStandardItem*> log_data = loadLogData(log_fname, start_time, end_time);
	
	int logs_count = log_data.count();
	int prot_count = prot_data.count();

	//Делаем массивы данных однаковой длинны (запуститься либо 1 цикл, если один больше другого, либо ни одного при равенстве)
	/*while(prot_data.count() < logs_count)
	{
		QStandardItem* item = new QStandardItem("");
		item->setData(prot_data.last()->data(Qt::UserRole),Qt::UserRole);

		prot_data.push_back(item);
	}

	while(log_data.count() < prot_count)
	{
		QStandardItem* item = new QStandardItem("");
		item->setData(prot_data.last()->data(Qt::UserRole),Qt::UserRole);
		log_data.push_back(item);
		
	}*/


	part_widget->setModelData(ComparePartWidget::LOGS, log_data);
	part_widget->setModelData(ComparePartWidget::PROTOCOLS, prot_data);
}