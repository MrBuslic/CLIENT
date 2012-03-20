#include "ProtocolDialog.h"
#include "../common_functions/instruments.h"
#include "../delegates/html_delegate.h"
#include "logs_model.h"
	
CompareDialog::CompareDialog(DBFileInfo fileInfo, QString com_name, QWidget *parent)
							: QDialog(parent), f_info(fileInfo), common_name(com_name), advCompDial(NULL)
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

	connect(canсel_btn, SIGNAL(clicked()), this, SLOT(accept()));
	connect(start_comp_btn,SIGNAL(clicked()), this, SLOT(startCompare()));
}
void CompareDialog::setDataList(QStringList protList)
{	
	QString tmp_str =f_info.fileName;
	protList.removeOne(tmp_str.remove(QRegExp(QString("(^.*%1_|\\.log)").arg(common_name))));

	foreach(QString str,protList)
	{
		QStandardItem* item = new QStandardItem(str);
		item->setFlags(Qt::ItemIsEnabled|Qt::ItemIsSelectable);
		model->appendRow(item);
	}
}

void CompareDialog::startCompare()
{
	QString text = view->currentIndex().data().toString();
	if(text.isEmpty())
		QMessageBox::critical(0,"Ошибка", "Файл не выбран");
	else
	{
		DBFileInfo r_info  = ProtocolDialog::makeFilePaths(QString("%1_%2.log").arg(common_name).arg(text));
		
		if(advCompDial != NULL)
			delete advCompDial;

		advCompDial = new AdvancedCompareProtDialog(f_info, r_info,this);
		advCompDial->showMaximized();
	}
}

ProtocolDialog::ProtocolDialog(QString fileName, QStringList prot_list, QWidget* parent):QDialog(parent),f_name(fileName)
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
	setTreeHeader();

	QString internalPath="";
	f_info = makeFilePaths(fileName);

	QString startTime = "", endTime = "";
	
	QList<QStandardItem*> tmp_list = loadProtocolData(f_info.fileName,startTime,endTime);
	foreach(QStandardItem* item, tmp_list)
		list_model->appendRow(item);

	m_data  = makeTimeMap(f_info.dvFile,startTime,endTime);

	setWindowTitle(fileName);
	QString com_name = fileName.left(QRegExp("_\\d+\\.\\d+\\.\\d+\\_\\d+\\.\\d+\\.\\d+\\_").lastIndexIn(fileName));
	compare_dialog = new CompareDialog(f_info, com_name);
	compare_dialog->setDataList(prot_list);

	connect(compare_btn,	SIGNAL(clicked()),				compare_dialog,SLOT(exec()));
	connect(list,			SIGNAL(clicked(QModelIndex)),	this,SLOT(changeStatus(QModelIndex)));
	connect(search_field,	SIGNAL(textChanged(QString)),	this,SLOT(renewList(QString)));
}

DBFileInfo ProtocolDialog::makeFilePaths(QString f_name)
{
	QString app_dir = QCoreApplication::applicationDirPath(); 

	DBFileInfo fileInfo = LOGSMODEL::Instance().getFileInfo(f_name);
	
	QString in_path = fileInfo.internalPath;
	QString log = QString("%1/%2/%3").arg(app_dir).arg(instruments::logsPath()).arg(fileInfo.logFile);
	QString dv = QString("%1/%2/%3").arg(app_dir).arg(instruments::getStatusLogDir()).arg(fileInfo.dvFile);
	QString name = QString("%1/%2%3").arg(instruments::protocolsFullPath()).arg(in_path.isEmpty() ? "" : in_path + "/").arg(fileInfo.fileName);

	return DBFileInfo(name, in_path, log, dv);
}
QMap<QString,QStringList> ProtocolDialog::makeTimeMap(QString fileName, QString start_time, QString end_time)
{
	QMap<QString,QStringList> ret_map;

	QFile file(fileName);

	if(file.open(QIODevice::ReadOnly | QIODevice::Text))
	{
		QTextStream in(&file);
		QString prev_time = "";
		QString prev_values = "";
		int prev_pos =0;
		QRegExp rx("^.*Время: ");

		if(!start_time.isEmpty())
		{
			while(!in.atEnd())
			{
				QString str = in.readLine(); 
				if(str.contains(QString("Время")))
				{
					QString cur_time = str.remove(rx);
					if(cur_time >= start_time)
						break;
					prev_time = cur_time;
					prev_values = in.readLine();
					prev_pos = in.pos();
				}
			}
			in.seek(prev_pos);
		}
		if(!prev_time.isEmpty())
		{
			QStringList values;
			foreach(QString val, prev_values.split("|"))
				values.append(val.split("="));
				
			ret_map.insert(prev_time,values);
		}
		while(!in.atEnd())
		{
			QString str = in.readLine(); 

			if(str.contains(QString("Время")))
			{
				QStringList values;
				QString cur_time = str.remove(rx);
				
				if(cur_time <= end_time)
				{
					foreach(QString val, in.readLine().split("|"))
						values.append(val.split("="));

					ret_map.insert(cur_time,values);
				}
				else
					break;
			}
		}

		file.close();
	}
	return ret_map;
}

QList<QStandardItem*> ProtocolDialog::loadProtocolData(QString fileName, QString& start_time, QString& end_time)
{
	QList<QStandardItem*>  ret_list;

	QFile file(fileName);

	if(file.open(QIODevice::ReadOnly | QIODevice::Text))
	{
		QTextStream in(&file);

		QRegExp time_rx("\\d+\\:\\d+\\:\\d+\\.\\d+");//Регулярное выражение метки даты и времени
		
		int pos = -1;
		while(!in.atEnd() && (pos == -1))
			pos = time_rx.indexIn(in.readLine());

		start_time = (pos != -1) ? time_rx.cap(0) : "";
		
		in.seek(0);
		QString cur_time = start_time;
		while(!in.atEnd())
		{ 
			QString str = in.readLine(); 
			pos = time_rx.indexIn(str);

			if (pos > -1) //Проверяем есть ли метка времени в строке
				cur_time = time_rx.cap(0);
				
			QStandardItem* item = new QStandardItem(str);
			item->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
			item->setData(cur_time,Qt::UserRole);
			ret_list.push_back(item);
		}
		file.close();

		end_time = cur_time;
	}
	return ret_list;
}

void ProtocolDialog::setTreeHeader()
{
	QStringList header;
	header.append("Устройство");
	header.append("Состояние");
	status_model->setHorizontalHeaderLabels(header);
}
void ProtocolDialog::changeStatus(const QModelIndex &index)
{
	if(m_data.isEmpty())
		return;

	QRegExp rx("^\\d+\\:\\d+\\:\\d+\\.\\d+");
	status_model->clear();
	setTreeHeader();
	
	QStringList keys = m_data.keys();
	int i=1;
	while(i<keys.count() && QString::compare(rx.cap(),keys.at(i))>=0)
	{i++;}
	QStringList values = m_data.value(keys.at(i-1));
	QString h = QString::number(values.count());
	for(int j=2; j<values.count(); j+=2)
		createStatusItem(status_model->invisibleRootItem(), values[j-2].split("/") ,values[j-1]);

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

void ProtocolDialog::renewList(QString str)
{
	sfp_model->setFilterRegExp(QString("%1.*").arg(str));
	//sfp_model->sort(0);
}

ComparePartWidget::ComparePartWidget(QWidget* parent) : QWidget(parent)
{
	setFont(instruments::firstFont());

	QVBoxLayout* v_layout = new QVBoxLayout(this);
	tab_w = new QTabWidget();

	log_model = new QStandardItemModel();
	log_view = new QListView(this);
	log_view->setModel(log_model);
	log_view->setItemDelegate(new HtmlDelegate);

	prot_model = new QStandardItemModel();
	prot_view = new QListView(this);
	prot_view->setModel(prot_model);
	prot_view->setItemDelegate(new HtmlDelegate);

	tab_w->addTab(log_view,"Журнал");
	tab_w->addTab(prot_view,"Протокол");

	tab_w->setCurrentIndex(1);

	status = new Status_Group(this);
	status->getTestButton()->hide();
	status_model = new QStandardItemModel();
	status->setDefaultModel(status_model);

	
	v_layout->addWidget(status);
	v_layout->addWidget(tab_w);

	QObject::connect(log_view,  SIGNAL(clicked(QModelIndex)), parent, SLOT(changeStatus(QModelIndex)));
	QObject::connect(prot_view, SIGNAL(clicked(QModelIndex)), parent, SLOT(changeStatus(QModelIndex)));
	QObject::connect(tab_w, SIGNAL(currentChanged(int)), parent, SLOT(changeTab(int)));
}

QMap<QString, QString> ComparePartWidget::getStatusValues(QString cur_time)
{
	status_model->clear();
	QStringList header;
	header.append("Устройство");
	header.append("Состояние");
	status_model->setHorizontalHeaderLabels(header);

	QMap<QString,QString> ret_map;

	QStringList keys = status_map.keys();
	if(keys.count() > 0)
	{
		int i = 0;
		while(cur_time.compare(keys[i]) >= 0)
		{
			++i;
			if(i == keys.count())
				break;
		}
		if(i == 0)
			++i;

		QStringList vals = status_map.value(keys[i-1]);
		for(int i = 1; i<vals.count(); i+=2)
			ret_map.insert(vals[i-1],vals[i]);
	}
	return ret_map;
}

void ComparePartWidget::createDeviceStatus(QStandardItem *parent, QStringList keys_list, QString status_str, bool st_flag, bool dev_flag)
{
    QString tmp_str = keys_list.takeFirst();
    QStandardItem* tmp_item = instruments::findTreeItem(parent,tmp_str);
    int rows = parent->rowCount();
	if((keys_list.count() == 0) && (tmp_item != NULL))
	{
		QStandardItem* status_item = parent->child(tmp_item->row(),1);
		if(st_flag)
			status_item->setBackground(QBrush(QColor(248,34,18)));
		if(dev_flag)
			tmp_item->setBackground(QBrush(QColor(248,34,18)));
		status->expandAll();
		return status_item->setText(status_str);
	}
    if(tmp_item == NULL)
    {
        tmp_item = new QStandardItem(tmp_str);
        tmp_item->setFlags(Qt::ItemIsEnabled|Qt::ItemIsSelectable);
        parent->setChild(rows,0,tmp_item);
    }
    if(keys_list.count() == 0)
    {
        QStandardItem* status_item = new QStandardItem(status_str);
        status_item->setFlags(Qt::ItemIsEnabled|Qt::ItemIsSelectable);
		if(st_flag)
			status_item->setBackground(QBrush(QColor(248,34,18)));
		if(dev_flag)
			tmp_item->setBackground(QBrush(QColor(248,34,18)));
        parent->setChild(rows,1,status_item);
    }
    else
       createDeviceStatus(tmp_item,keys_list,status_str, st_flag, dev_flag);
	status->expandAll();
}


void ComparePartWidget::setModelData(log_type l_type, QList<QStandardItem*> data_list)
{
	QStandardItemModel*  model = (l_type == LOGS) ? log_model : prot_model;
	for(int i=0; i<data_list.count(); ++i)
		model->appendRow(data_list[i]);
}

void ComparePartWidget::setVScrollBar(log_type l_type, QScrollBar* scroll_bar, bool visible)
{
	QListView* lw = (l_type == LOGS) ? log_view : prot_view;
	if(!visible)
		lw->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	lw->setVerticalScrollBar(scroll_bar);
}

void ComparePartWidget::setRow(int row)
{
	QListView* lw = static_cast<QListView*>(tab_w->currentWidget());
	if(lw->currentIndex().row() != row)
		lw->setCurrentIndex(lw->model()->index(row,0));
}
void ComparePartWidget::setTab(int tab_num)
{
	if(tab_num != tab_w->currentIndex())
		tab_w->setCurrentIndex(tab_num);
}

AdvancedCompareProtDialog::AdvancedCompareProtDialog(DBFileInfo l_info, DBFileInfo r_info, QWidget* parent): QDialog(parent),prev_tb_num(-1)
{
	h_layout = new QHBoxLayout(this);
	
	left_side = new ComparePartWidget(this);
	right_side = new ComparePartWidget(this);

	v_log_sb = new QScrollBar(Qt::Vertical);
	v_prot_sb = new QScrollBar(Qt::Vertical);

	h_layout->addWidget(left_side);
	h_layout->addWidget(right_side);
	QString l_st_time = "";
	QString l_end_time = "";

	QString r_st_time = "";
	QString r_end_time = "";

	QList<QStandardItem*> l_prot_list = ProtocolDialog::loadProtocolData(l_info.fileName, l_st_time, l_end_time);
	QList<QStandardItem*> r_prot_list = ProtocolDialog::loadProtocolData(r_info.fileName, r_st_time, r_end_time);
	compareData(l_prot_list, r_prot_list);
	
	left_side->setModelData(ComparePartWidget::PROTOCOLS, l_prot_list);
	right_side->setModelData(ComparePartWidget::PROTOCOLS, r_prot_list);
	left_side->setVScrollBar(ComparePartWidget::PROTOCOLS, v_prot_sb, false);
	right_side->setVScrollBar(ComparePartWidget::PROTOCOLS, v_prot_sb);

	QList<QStandardItem*> l_log_list = loadLogData(l_info.logFile, l_st_time, l_end_time);
	QList<QStandardItem*> r_log_list = loadLogData(r_info.logFile, r_st_time, r_end_time);
	compareData(l_log_list, r_log_list);

	left_side->setModelData(ComparePartWidget::LOGS, l_log_list);
	right_side->setModelData(ComparePartWidget::LOGS, r_log_list);
	
	left_side->setVScrollBar(ComparePartWidget::LOGS, v_log_sb, false);
	right_side->setVScrollBar(ComparePartWidget::LOGS, v_log_sb);

	left_side->setStatusMap(ProtocolDialog::makeTimeMap(l_info.dvFile, l_st_time, l_end_time));
	right_side->setStatusMap(ProtocolDialog::makeTimeMap(l_info.dvFile, r_st_time, r_end_time));

	v_log_sb->hide();
}
void AdvancedCompareProtDialog::changeTab(int tab_num)
{
	if(prev_tb_num != tab_num)
	{
		left_side->setTab(tab_num);
		right_side->setTab(tab_num);
		if(tab_num == 1)
		{
			v_log_sb->hide();
			v_prot_sb->show();
		}
		else
		{
			v_prot_sb->hide();
			v_log_sb->show();
		}
		prev_tb_num = tab_num;
	}
}

QList<QStandardItem*> AdvancedCompareProtDialog::loadLogData(QString fileName, QString start_time, QString end_time)
{

	QList<QStandardItem*>  ret_list;

	QFile file(fileName);

	if(file.open(QIODevice::ReadOnly | QIODevice::Text))
	{
		QTextStream in(&file);

		QRegExp time_rx("\\d+\\:\\d+\\:\\d+\\.\\d+");//Регулярное выражение метки даты и времени//Регулярное выражение метки времени
		QString cur_time = "";

		while(!in.atEnd())
		{
			QString str = in.readLine(); 
			int pos = time_rx.indexIn(str);

			if (pos > -1) //Проверяем есть ли метка времени в строке
				cur_time = time_rx.cap(0).remove('_');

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

/*void AdvancedCompareProtDialog::setData(QString l_log, QString l_prot, QString l_status, QString r_log, QString r_prot, QString r_status)
{
	
	QString l_st_time = "";
	QString l_end_time = "";

	QString r_st_time = "";
	QString r_end_time = "";


	QList<QStandardItem*> l_prot_list = ProtocolDialog::loadProtocolData(l_prot, l_st_time, l_end_time);
	QList<QStandardItem*> r_prot_list = ProtocolDialog::loadProtocolData(r_prot, r_st_time, r_end_time);
	compareData(l_prot_list, r_prot_list);
	
	left_side->setModelData(ComparePartWidget::PROTOCOLS, l_prot_list);
	right_side->setModelData(ComparePartWidget::PROTOCOLS, r_prot_list);
	left_side->setVScrollBar(ComparePartWidget::PROTOCOLS, v_prot_sb, false);
	right_side->setVScrollBar(ComparePartWidget::PROTOCOLS, v_prot_sb);

	QList<QStandardItem*> l_log_list = loadLogData(l_log, l_st_time, l_end_time);
	QList<QStandardItem*> r_log_list = loadLogData(r_log, r_st_time, r_end_time);
	compareData(l_log_list, r_log_list);

	left_side->setModelData(ComparePartWidget::LOGS, l_log_list);
	right_side->setModelData(ComparePartWidget::LOGS, r_log_list);
	
	left_side->setVScrollBar(ComparePartWidget::LOGS, v_log_sb, false);
	right_side->setVScrollBar(ComparePartWidget::LOGS, v_log_sb);

	left_side->setStatusMap(ProtocolDialog::makeTimeMap(l_status, l_st_time, l_end_time));
	right_side->setStatusMap(ProtocolDialog::makeTimeMap(r_status, r_st_time, r_end_time));

	v_log_sb->hide();

}*/

void AdvancedCompareProtDialog::compareData(QList<QStandardItem*>& l_data, QList<QStandardItem*>& r_data)
{
	QString l_end_time = l_data.isEmpty() ? "" : l_data.last()->data(Qt::UserRole).toString();
	QString r_end_time = r_data.isEmpty() ? "" : r_data.last()->data(Qt::UserRole).toString();
	while(l_data.count() < r_data.count())
	{
		QStandardItem* empty_item = new QStandardItem();
		empty_item->setData(l_end_time,Qt::UserRole);
		empty_item->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
		l_data.push_back(empty_item);
	}
	while(l_data.count() > r_data.count())
	{
		QStandardItem* empty_item = new QStandardItem();
		empty_item->setData(r_end_time,Qt::UserRole);
		empty_item->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
		r_data.push_back(empty_item);
	}
	QString l_str;
	QString r_str;

	for(int i=0; i< l_data.count(); ++i)
	{
		l_str = l_data[i]->text();
		r_str = r_data[i]->text();
		
		compareStrings(l_str, r_str);
		
		l_data[i]->setText(l_str);
		r_data[i]->setText(r_str);
	}
}

void AdvancedCompareProtDialog::compareStrings(QString& l_str, QString& r_str)
{
   int l_len = l_str.count();
   int r_len = r_str.count();
   int ind = l_len;
   QString st_tag = "<span style=\"background-color:#f83418\">";
   QString end_tag = "</span>";

   if(l_len < r_len)
   {
       r_str.insert(l_len,st_tag);
       r_str += end_tag;
   }
   if(l_len > r_len)
   {
       l_str.insert(r_len,st_tag);
       l_str += end_tag;
       ind = r_len;
   }

   while(ind > 0)
   {
       --ind;

       if(l_str[ind] != r_str[ind])
       {
           l_str.insert(ind+1, end_tag);
           r_str.insert(ind+1, end_tag);

           while( (ind >= 0) && (l_str[ind] != r_str[ind]) )
               --ind;

           l_str.insert(ind+1, st_tag);
           r_str.insert(ind+1, st_tag);
       }
   }
}

void AdvancedCompareProtDialog::changeStatus(const QModelIndex& index)
{
	int row = index.row();

	right_side->setRow(row);
	left_side->setRow(row);

	QMap<QString, QString> l_map = left_side->getStatusValues(left_side->getCurrentIndex().data(Qt::UserRole).toString());
	QMap<QString, QString> r_map = right_side->getStatusValues(right_side->getCurrentIndex().data(Qt::UserRole).toString());
		
	QStringList all_keys = l_map.keys();
	all_keys.append(r_map.keys());
	all_keys.removeDuplicates();

	for(int i=0; i<all_keys.count(); ++i)
	{
		QString dev = all_keys[i];
		bool l_has = l_map.contains(dev);
		bool r_has = r_map.contains(dev);
			
		QString l_val = l_has ? l_map.value(dev) : "";
		QString r_val = r_has ? r_map.value(dev) : "";
			
		if(l_has && r_has)
		{
			bool comp_res = (l_val != r_val);
			left_side->createDeviceStatus(left_side->getStatusRootItem(),dev.split("/"), l_val, comp_res);
			right_side->createDeviceStatus(right_side->getStatusRootItem(),dev.split("/"), r_val, comp_res);
		}
		else
		{
			if(l_has && !r_has)
				left_side->createDeviceStatus(left_side->getStatusRootItem(),dev.split("/"), l_val, true, true);
			else
				right_side->createDeviceStatus(right_side->getStatusRootItem(),dev.split("/"), r_val, true, true);
		}
	}
}
