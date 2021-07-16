#include "ProtocolDialog.h"
#include "../common_functions/instruments.h"
#include "../delegates/html_delegate.h"
#include "logs_model.h"
#include "../logs/logwidget_ui.h"
	
CompareDialog::CompareDialog(QString fileName, QString com_name, const ClientOptions* options, QWidget *parent)
							: QDialog(parent), common_name(com_name)
{
	prot_path = instruments::fullPath(options->get(ClientOptions::PROTOCOLS).toString());
	log_path = instruments::fullPath(options->get(ClientOptions::LOGS).toString());
	dv_path = instruments::fullPath(options->get(ClientOptions::DV_STATUS).toString());

	f_info = makeFilePaths(fileName);
	setFont(instruments::mainFont());
	QVBoxLayout* v_layout = new QVBoxLayout(this);
	model = new QStandardItemModel();
	
	view = new QListView();
	view->setModel(model);
	view->setFont(instruments::mainFont());

	start_comp_btn = new QPushButton("Сравнить");
	cancel_btn = new QPushButton("Отмена");
	QHBoxLayout* h_layout = new QHBoxLayout;
	h_layout->addWidget(start_comp_btn);
	h_layout->addWidget(cancel_btn);
	v_layout->addWidget(view);
	v_layout->addLayout(h_layout);

	connect(cancel_btn,		SIGNAL(clicked()), this, SLOT(accept()));
	connect(start_comp_btn, SIGNAL(clicked()), this, SLOT(startCompare()));
	connect(view, SIGNAL(doubleClicked(QModelIndex)), this, SLOT(startCompare()));
	
}
void CompareDialog::setDataList(QStringList protList)
{	
	try
	{
		//Trace T(QString("CompareDialog::setDataList protList %1").arg(protList.join(", ")).toStdString());
		QString tmp_str =f_info.fileName;
		protList.removeOne(tmp_str.remove(QRegExp(QString("(^.*%1_|\\.log)").arg(common_name))));

		foreach(QString str,protList)
		{
			QStandardItem* item = new QStandardItem(str);
			item->setFlags(Qt::ItemIsEnabled|Qt::ItemIsSelectable);
			model->appendRow(item);
		}
	}
	CATCH_EXCEPTION("CompareDialog::setDataList()");
}

void CompareDialog::startCompare()
{
	try
	{
		//Trace T("CompareDialog::startCompare");
		QString text = view->currentIndex().data().toString();
		if(text.isEmpty())
			QMessageBox::critical(0, "Ошибка", "Файл не выбран");
		else
		{
			DBFileInfo r_info = makeFilePaths(QString("%1_%2.log").arg(common_name).arg(text));

			AdvancedCompareProtDialog advCompDial(f_info, r_info,this);
			advCompDial.setMinimumSize(800, 800);
			//advCompDial.showMaximized();
			advCompDial.exec();
		}
	}
	CATCH_EXCEPTION("CompareDialog::startCompare()");
}
DBFileInfo CompareDialog::makeFilePaths(QString f_name)
{
	try
	{
		//Trace T(QString("CompareDialog::makeFilePaths f_name %1").arg(f_name).toStdString());
		QString app_dir = QCoreApplication::applicationDirPath(); 

		DBFileInfo fileInfo = LOGSMODEL::Instance().getFileInfo(f_name);
	
		QString in_path = fileInfo.internalPath;
		QString log = QString("%1/%2").arg(log_path).arg(fileInfo.logFile);
		QString dv = QString("%1/%2").arg(dv_path).arg(fileInfo.dvFile);
		QString name = QString("%1/%2%3").arg(prot_path).arg(in_path.isEmpty() ? "" : in_path + "/").arg(fileInfo.fileName);

		return DBFileInfo(name, in_path, log, dv);
	}
	CATCH_EXCEPTION("CompareDialog::makeFilePaths()");
	return DBFileInfo();
}

ProtocolDialog::ProtocolDialog(QString fileName, QStringList prot_list, const ClientOptions* options, QWidget* parent):QDialog(parent)
{
	QWidget widg;
	instruments::showWaitMsg(&widg, "Идет загрузка протокола...");

	QVBoxLayout* main_layout = new QVBoxLayout(this);

	setFont(instruments::mainFont());

	QGroupBox* grb = new QGroupBox("Управление протоколом");
	QVBoxLayout* grb_lay = new QVBoxLayout(grb);
	
	QPushButton* compare_btn = new QPushButton("Сравнить с...");
	
	/*QHBoxLayout* h1_grb_lay = new QHBoxLayout;
	search_field = new QLineEdit();
	h1_grb_lay->addItem(new QSpacerItem(40, 1, QSizePolicy::Expanding, QSizePolicy::Minimum));
	h1_grb_lay->addWidget(compare_btn);*/

	/*QHBoxLayout* h2_grb_lay = new QHBoxLayout;
	h2_grb_lay->addWidget(new QLabel("Содержит"));
	h2_grb_lay->addWidget(search_field);*/

	grb_lay->addWidget(compare_btn);
	//grb_lay->addLayout(h2_grb_lay);
	grb_lay->addItem(new QSpacerItem(10, 40, QSizePolicy::Expanding, QSizePolicy::Expanding));

	QString com_name = fileName.left(QRegExp("_\\d+\\.\\d+\\.\\d+\\_\\d+\\.\\d+\\.\\d+\\_").lastIndexIn(fileName));
	compare_dialog = new CompareDialog(fileName, com_name, options);

	f_info = compare_dialog->getCurFileInfo();

	QString startTime = "", endTime = "";

	main_widg = new ComparePartWidget(this);

	main_widg->setModelData(ComparePartWidget::PROTOCOLS, loadProtocolData(f_info.fileName/*, startTime, endTime*/));
	//main_widg->setModelData(ComparePartWidget::LOGS, loadLogData(f_info.logFile, startTime, endTime));
	//main_widg->setStatusMap(ProtocolDialog::makeTimeMap(f_info.dvFile, startTime, endTime));
	
	QWidget* right_panel_widg = new QWidget;
	Log_Widget* l_widget = new Log_Widget();

	QVBoxLayout* v_layout = new QVBoxLayout(right_panel_widg);
	//v_layout->addWidget(main_widg->getStatusWidg());
	v_layout->addWidget(l_widget);
	v_layout->addWidget(grb);

	QMainWindow* mw = new QMainWindow;
	mw->setCentralWidget(main_widg->getMainWidg());
	QDockWidget* dw = new QDockWidget;
	dw->setFeatures(QDockWidget::NoDockWidgetFeatures);
	dw->setWidget(right_panel_widg);
	dw->setTitleBarWidget(new QWidget());
	dw->titleBarWidget()->hide();
	mw->addDockWidget(Qt::RightDockWidgetArea, dw);

	main_layout->addWidget(mw);

	setWindowTitle(fileName);
	setWindowFlags(windowFlags() | Qt::WindowMinMaxButtonsHint);
	compare_dialog->setDataList(prot_list);

	connect(compare_btn,	SIGNAL(clicked()),				compare_dialog, SLOT(exec()));
	//connect(search_field,	SIGNAL(textChanged(QString)),	this,			SLOT(renewList()));
	connect(l_widget, SIGNAL(addFilter(QString, bool)),		this,  SLOT(addFilter(QString, bool)));
	connect(l_widget, SIGNAL(removeFilter(QString, bool)),	this,  SLOT(removeFilter(QString, bool)));
	l_widget->makeFilterTree();
	main_widg->renewList();
}

QString ProtocolDialog::findDT(const QString& start, const QString& end, const QString& str, int& pos, QStringList& data)
{
	class 
	{
		public:
			QStringList operator()(int start_pos, int& end_pos, const QString& str)
			{
				QStringList data;
				end_pos = str.indexOf("\n", start_pos);
			
				if(end_pos == -1)
					end_pos = str.count() - 1;

				foreach(QString val, str.mid(start_pos, end_pos - start_pos).split("|"))
					data.append(val.split("="));

				return data;
			}
	} makeDevicesDataByStr;

	data.clear();

	int end_pos = 0, prev_start_pos = -1;

	QRegExp rx("\\d+\\.\\d+\\.\\d+_\\d+\\:\\d+\\:\\d+");
	QString cur_dt = "", prev_dt = "";
	while((pos = rx.indexIn(str, pos)) != -1)
	{
		cur_dt = rx.cap(0);
		int start_dev_pos = pos + rx.matchedLength() + 1;

		if(cur_dt >= start)
		{
			if(data.isEmpty() && (prev_start_pos != -1))
			{
				int prev_end_pos = -1;
				data.append(makeDevicesDataByStr(prev_start_pos, prev_end_pos, str));
				
				return prev_dt;
			}
			if((cur_dt <= end) || (start == end))
			{
				data.append(makeDevicesDataByStr(start_dev_pos, end_pos, str));

				pos = (start == end) ? str.count() : end_pos;

				return cur_dt;
			}
		}

		prev_start_pos = start_dev_pos;
		pos = start_dev_pos;
		prev_dt = cur_dt;
	}

	if(data.isEmpty() && (prev_start_pos != -1))
	{
		int prev_end_pos = -1;
		data.append(makeDevicesDataByStr(prev_start_pos, prev_end_pos, str));
		return cur_dt;
	}

	return "";
}
QMap<QString,QStringList> ProtocolDialog::makeTimeMap(QString fileName, QString start_dt, QString end_dt)
{
	try
	{
		class 
		{
			public:
				QStringList operator()(int start_pos, int end_pos, const QString& str)
				{
					QStringList data;
					bool has_bkupi_dev = (end_pos != -1);
					
					if(!has_bkupi_dev)
						end_pos += str.count();

					QStringList tmp_list = str.mid(start_pos, end_pos - start_pos).split("|");
					foreach(QString val, tmp_list)
						data.append(val.split("="));
					
					if(has_bkupi_dev)
					{
						QStringList bkupi_dev_str_list = str.mid(end_pos+1).split("|");
						foreach(QString val, bkupi_dev_str_list)
						{
							QStringList num_list = val.split("_");
							if(num_list.count() >= 4)
							{
								QStringList params;
								int addr = num_list[0].toInt(), sub_addr = num_list[1].toInt();
								QString dev_name = LOGSMODEL::Instance().getDevName(addr, sub_addr);
								params = LOGSMODEL::Instance().getWordParams(addr, sub_addr, num_list[2].toInt(), num_list[3].toInt());
								for(QStringList::const_iterator itr(params.begin()), end(params.end()); itr != end; ++itr)
								{
									QString full_name = QString("%1/%2").arg(dev_name).arg(*itr);
									QString status = *(++itr);
									data.append(QStringList() << full_name << status);
								}
							}
						}
					}
					return data;
				}
		} makeDevicesDataByStr;

		QMap<QString,QStringList> ret_map;

		QFile file(fileName);

		if(file.open(QIODevice::ReadOnly | QIODevice::Text))
		{
			QRegExp rx("\\d+\\.\\d+\\.\\d+_\\d+\\:\\d+\\:\\d+");//Регулярное выражение метки даты и времени
			int pos = -1;
			QTextStream in(&file);
			
			in.seek(0);
			QString cur_dt = "", prev_line = "";
			int dev_pos = 0;
			while(!in.atEnd())
			{
				QString line = in.readLine();
				pos = rx.indexIn(line);
				if(pos !=-1)
				{
					dev_pos = rx.matchedLength() + 1;
					cur_dt = rx.cap(0);
					if(cur_dt >= start_dt)
					{
						ret_map.insert(cur_dt, makeDevicesDataByStr(dev_pos, line.indexOf("+"), line));
						if(cur_dt >= end_dt)
							break;
					}
					prev_line = line;
				}
			}
			if((ret_map.count() == 0) && (!prev_line.isEmpty()))
				ret_map.insert(cur_dt, makeDevicesDataByStr(dev_pos, prev_line.indexOf("+"), prev_line));

			file.close();
		}
		/*QFile file(fileName);

		if(file.open(QIODevice::ReadOnly | QIODevice::Text))
		{
			QTextStream in(&file);
			QString prev_time = "";
			QStringList values;
			int pos = 0;
			QString str = in.readAll(); 

			bool cont = true;
			do
			{
				start_dt = findDT(start_dt, end_dt, str, pos, values);
				cont = !start_dt.isEmpty();
				if(cont)
					ret_map.insert(start_dt, values);
			}
			while(cont);

			file.close();
		}*/
		return ret_map;
	}
	CATCH_EXCEPTION("ProtocolDialog::makeTimeMap()");

	return QMap<QString,QStringList>();
}

QList<QStandardItem*> ProtocolDialog::makeItemWithDT(QTextStream& in, QString start_dt, QString& end_dt)
{
	try
	{
		//Trace T(QString("ProtocolDialog::makeItemWithDT start_dt %1 end_dt %2").arg(start_dt).arg(end_dt).toStdString());
		QList<QStandardItem*> ret_list;
		QString str = "";
		int pos = -1;
		QRegExp time_rx("\\d+\\:\\d+\\:\\d+");//Регулярное выражение метки времени
		time_rx.indexIn(start_dt);
		QString cur_time = time_rx.cap(0);
		QString cur_date = start_dt.left(11);

		QDate date = QDate::fromString(cur_date, "yyyy.MM.dd_");

		in.seek(0);
		while(!in.atEnd())
		{ 
			str = in.readLine(); 
			pos = time_rx.indexIn(str);
				
			if (pos > -1) //Проверяем есть ли метка времени в строке
			{
				QString tmp_str = time_rx.cap(0);
				if(tmp_str < cur_time)//определяем не сменился ли день
				{
					date.addDays(1);
					cur_date = date.toString("yyyy.MM.dd_");
				}
				cur_time = tmp_str;

				if(!end_dt.isEmpty() && (cur_date + cur_time) > end_dt)
					break;
			}
			QStandardItem* item = new QStandardItem(str);
			item->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
			item->setData(cur_date + cur_time, Qt::UserRole);
			ret_list.push_back(item);
		}
		end_dt = cur_date + cur_time;
		return ret_list;
	}
	CATCH_EXCEPTION("ProtocolDialog::makeItemWithDT()");
	return QList<QStandardItem*>();
}

QList<QStandardItem*> ProtocolDialog::loadProtocolData(QString fileName/*, QString& start_dt, QString& end_dt*/)
{
	try
	{
		QList<QStandardItem*>  ret_list;

		QFile file(fileName);
		if(file.open(QIODevice::ReadOnly | QIODevice::Text))
		{
			QTextStream in(&file);
			while(!in.atEnd())
			{
				QStandardItem* item = new QStandardItem(in.readLine());
				item->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
				ret_list.push_back(item);
			}

			file.close();
		}
		return ret_list;
	}
	CATCH_EXCEPTION("ProtocolDialog::loadProtocolData()");
	return QList<QStandardItem*>();
}



QList<QStandardItem*> ProtocolDialog::loadLogData(QString fileName, QString start_dt, QString end_dt)
{
	try
	{
		QList<QStandardItem*>  ret_list;

		QFile file(fileName);

		if(file.open(QIODevice::ReadOnly | QIODevice::Text))
		{
			QTextStream in(&file);

			ret_list = makeItemWithDT(in, start_dt, end_dt);

			file.close();
		}
		return ret_list;
	}
	CATCH_EXCEPTION("ProtocolDialog::loadLogData()");
	return QList<QStandardItem*>();
}

void ProtocolDialog::changeStatus(const QModelIndex &index)
{
	try
	{
		//Trace T(QString("ProtocolDialog::changeStatus index %1 ").arg(index.row()).toStdString());
		main_widg->setRow(index.row());
		QMap<QString, QString> tmp_map = main_widg->getStatusValues(index.data(Qt::UserRole).toString());
		for(auto itr = tmp_map.begin(); itr != tmp_map.end(); ++itr)
			main_widg->createDeviceStatus(main_widg->getStatusRootItem(),itr.key().split("/"),itr.value());
	}
	CATCH_EXCEPTION("ProtocolDialog::changeStatus()");
}

void ProtocolDialog::addFilter(QString str, bool flag)
{
	main_widg->addFilter(str, flag);
}

void ProtocolDialog::removeFilter(QString str, bool flag)
{
	main_widg->removeFilter(str, flag);
}


ComparePartWidget::ComparePartWidget(QWidget* parent) : QWidget(parent)
{
	setFont(instruments::mainFont());

	/*log_model = new QStandardItemModel();
	log_sfp_model = new QSortFilterProxyModel();
    log_sfp_model->setFilterKeyColumn(0);
    log_sfp_model->setFilterRegExp(".*");
    log_sfp_model->setSourceModel(log_model);

	log_view = new QListView(this);
	log_view->setModel(log_sfp_model);
	log_view->setItemDelegate(new HtmlDelegate);*/

	prot_model = new QStandardItemModel();
	visible_prot_model = new QStandardItemModel();
	/*prot_sfp_model = new QSortFilterProxyModel();
    prot_sfp_model->setFilterKeyColumn(0);
    prot_sfp_model->setFilterRegExp(".*");
    prot_sfp_model->setSourceModel(prot_model);*/
	
	prot_view = new QListView(this);
	prot_view->setModel(visible_prot_model);
	prot_view->setItemDelegate(new HtmlDelegate);

	tab_w = new QTabWidget(this);
	//tab_w->insertTab(LOGS, log_view, "Журнал");
	tab_w->insertTab(PROTOCOLS, prot_view, "Протокол");

	tab_w->setCurrentIndex(0);

	/*status = new Status_Group(this);
	status->getTestButton()->hide();
	status->getReconfigButton()->hide();
	status_model = new QStandardItemModel();
	status->setDefaultModel(status_model);*/

	/*QObject::connect(log_view,  SIGNAL(clicked(QModelIndex)), parent, SLOT(changeStatus(QModelIndex)));
	QObject::connect(prot_view, SIGNAL(clicked(QModelIndex)), parent, SLOT(changeStatus(QModelIndex)));
	QObject::connect(tab_w,		SIGNAL(currentChanged(int)),  parent, SLOT(changeTab(int)));*/
}


QMap<QString, QString> ComparePartWidget::getStatusValues(QString cur_time)
{
	try
	{
		//Trace T(QString("ComparePartWidget::getStatusValues cur_time %1").arg(cur_time).toStdString());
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
			for(int i = 1, end = vals.count(); i < end; i+=2)
				ret_map.insert(vals[i-1], vals[i]);
		}
		return ret_map;
	}
	CATCH_EXCEPTION("ComparePartWidget::getStatusValues()");
	return QMap<QString, QString>();
}

void ComparePartWidget::createDeviceStatus(QStandardItem *parent, QStringList keys_list, QString status_str, bool st_flag, bool dev_flag)
{
	try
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
			//status->expandAll();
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
		//status->expandAll();
	}
	CATCH_EXCEPTION("ComparePartWidget::createDeviceStatus()");
}


void ComparePartWidget::setModelData(log_type /*l_type*/, QList<QStandardItem*> data_list)
{
	try
	{
		//Trace T("ComparePartWidget::setModelData");
		QStandardItemModel*  model = /*(l_type == LOGS) ? log_model : */prot_model;
		for(int i = 0, end = data_list.count(); i < end; ++i)
			model->appendRow(data_list[i]);

		renewList();
	}
	CATCH_EXCEPTION("ComparePartWidget::setModelData()");
}

void ComparePartWidget::setVScrollBar(log_type l_type, QScrollBar* scroll_bar, bool visible)
{
	try
	{
		//Trace T("ComparePartWidget::setVScrollBar");
		QListView* lw = /*(l_type == LOGS) ? log_view : */prot_view;
		if(!visible)
			lw->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
		lw->setVerticalScrollBar(scroll_bar);
	}
	CATCH_EXCEPTION("ComparePartWidget::setVScrollBar()");
}

void ComparePartWidget::setRow(int row)
{
	try
	{
		//Trace T(QString("ComparePartWidget::setVScrollBar row %1").arg(row).toStdString());
		QListView* lw = static_cast<QListView*>(tab_w->currentWidget());
		if(lw->currentIndex().row() != row)
			lw->setCurrentIndex(lw->model()->index(row,0));

		QListView* tmp_view = /*(tab_w->currentIndex() == PROTOCOLS) ? log_view : */prot_view;
		QAbstractItemModel* tmp_model = tmp_view->model();
		QString cur_time = lw->model()->index(row,0).data(Qt::UserRole).toString();

		int i = 0;
		for(int end = tmp_model->rowCount(); i < end; ++i)
			if(cur_time <= tmp_model->index(i, 0).data(Qt::UserRole).toString())
				break;

		tmp_view->setCurrentIndex(tmp_model->index((i > 0) ? --i : i, 0));
	}
	CATCH_EXCEPTION("ComparePartWidget::setRow()");
}

void ComparePartWidget::setTab(int tab_num)
{
	try
	{
		//Trace T(QString("ComparePartWidget::setTab tab_num %1").arg(tab_num).toStdString());
		if(tab_num != tab_w->currentIndex())
			tab_w->setCurrentIndex(tab_num);
	}
	CATCH_EXCEPTION("ComparePartWidget::setTab()");
}
/*
void ComparePartWidget::setFilter(QString str)
{
	try
	{
		//Trace T(QString("ComparePartWidget::setFilter str %1").arg(str).toStdString());
		prot_sfp_model->setFilterRegExp(QString("%1.*").arg(str));
		log_sfp_model->setFilterRegExp(QString("%1.*").arg(str));
	}
	CATCH_EXCEPTION("ComparePartWidget::setFilter()");
}
*/

void ComparePartWidget::addFilter(QString str, bool flag)
{
	filter_obj.addFilter(str, flag);
	renewList();
}

void ComparePartWidget::removeFilter(QString str, bool flag)
{
	filter_obj.removeFilter(str, flag);
	renewList();
}

void ComparePartWidget::renewList()
{
	visible_prot_model->clear();
	for(int i = 0; i < prot_model->rowCount(); ++i)
	{
		QStandardItem* item = prot_model->item(i);
		if(filter_obj.checkText(item->text()))
			visible_prot_model->appendRow(new QStandardItem(item->text()));
	}
}

AdvancedCompareProtDialog::AdvancedCompareProtDialog(DBFileInfo l_info, DBFileInfo r_info, QWidget* parent): QDialog(parent),prev_tb_num(-1)
{
	QHBoxLayout* h_layout = new QHBoxLayout(this);
	
	left_side = new ComparePartWidget(this);
	right_side = new ComparePartWidget(this);

	v_log_sb = new QScrollBar(Qt::Vertical);
	v_prot_sb = new QScrollBar(Qt::Vertical);

	QVBoxLayout* l_v_layout = new QVBoxLayout;
	//l_v_layout->addWidget(left_side->getStatusWidg());
	l_v_layout->addWidget(left_side->getMainWidg());

	QVBoxLayout* r_v_layout = new QVBoxLayout;
	//r_v_layout->addWidget(right_side->getStatusWidg());
	r_v_layout->addWidget(right_side->getMainWidg());

	h_layout->addLayout(l_v_layout);
	h_layout->addLayout(r_v_layout);
	QString l_st_time = "";
	QString l_end_time = "";

	QString r_st_time = "";
	QString r_end_time = "";

	QList<QStandardItem*> l_prot_list = ProtocolDialog::loadProtocolData(l_info.fileName/*, l_st_time, l_end_time*/);
	QList<QStandardItem*> r_prot_list = ProtocolDialog::loadProtocolData(r_info.fileName/*, r_st_time, r_end_time*/);
	compareData(l_prot_list, r_prot_list);
	
	left_side->setModelData(ComparePartWidget::PROTOCOLS, l_prot_list);
	right_side->setModelData(ComparePartWidget::PROTOCOLS, r_prot_list);
	left_side->setVScrollBar(ComparePartWidget::PROTOCOLS, v_prot_sb, false);
	right_side->setVScrollBar(ComparePartWidget::PROTOCOLS, v_prot_sb);

	/*QList<QStandardItem*> l_log_list = ProtocolDialog::loadLogData(l_info.logFile, l_st_time, l_end_time);
	QList<QStandardItem*> r_log_list = ProtocolDialog::loadLogData(r_info.logFile, r_st_time, r_end_time);
	compareData(l_log_list, r_log_list);

	left_side->setModelData(ComparePartWidget::LOGS, l_log_list);
	right_side->setModelData(ComparePartWidget::LOGS, r_log_list);
	
	left_side->setVScrollBar(ComparePartWidget::LOGS, v_log_sb, false);
	right_side->setVScrollBar(ComparePartWidget::LOGS, v_log_sb);

	left_side->setStatusMap(ProtocolDialog::makeTimeMap(l_info.dvFile, l_st_time, l_end_time));
	right_side->setStatusMap(ProtocolDialog::makeTimeMap(l_info.dvFile, r_st_time, r_end_time));*/

	v_log_sb->hide();
	setWindowTitle("Сравнение");

	setWindowFlags(windowFlags() | Qt::WindowMinMaxButtonsHint);
	//changeStatus(left_side->getCurrentIndex());
}
void AdvancedCompareProtDialog::changeTab(int tab_num)
{
	try
	{
		//Trace T(QString("AdvancedCompareProtDialog::changeTab tab_num %1").arg(tab_num).toStdString());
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
	CATCH_EXCEPTION("AdvancedCompareProtDialog::changeTab()");
}

void AdvancedCompareProtDialog::compareData(QList<QStandardItem*>& l_data, QList<QStandardItem*>& r_data)
{
	try
	{
		//Trace T("AdvancedCompareProtDialog::compareData");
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

		for(int i = 0, end = l_data.count(); i < end; ++i)
		{
			l_str = l_data[i]->text();
			r_str = r_data[i]->text();
		
			compareStrings(l_str, r_str);
		
			l_data[i]->setText(l_str);
			r_data[i]->setText(r_str);
		}
	}
	CATCH_EXCEPTION("AdvancedCompareProtDialog::compareData()");
}

void AdvancedCompareProtDialog::compareStrings(QString& l_str, QString& r_str)
{
	try
	{
		//Trace T(QString("AdvancedCompareProtDialog::compareStrings l_str %1 r_str %2").arg(l_str).arg(r_str).toStdString());
		int l_len = l_str.count();
		int r_len = r_str.count();
		int ind = l_len;
		QString st_tag = "<span style=\"background-color:#f83418\">";
		QString end_tag = "</span>";

		if(l_len < r_len)
		{
			r_str.insert(l_len, st_tag);
			r_str += end_tag;
		}
		if(l_len > r_len)
		{
			l_str.insert(r_len, st_tag);
			l_str += end_tag;
			ind = r_len;
		}

		while(ind > 0)
		{
			--ind;

			if(l_str[ind] != r_str[ind])
			{
				l_str.insert(ind + 1, end_tag);
				r_str.insert(ind + 1, end_tag);

				while( (ind >= 0) && (l_str[ind] != r_str[ind]) )
					--ind;

				l_str.insert(ind + 1, st_tag);
				r_str.insert(ind + 1, st_tag);
			}
		}
	}
	CATCH_EXCEPTION("AdvancedCompareProtDialog::compareStrings()");
}

void AdvancedCompareProtDialog::changeStatus(const QModelIndex& index)
{
	try
	{
		int row = index.row();
		//Trace T(QString("AdvancedCompareProtDialog::changeStatus index %1").arg(row).toStdString());

		right_side->setRow(row);
		left_side->setRow(row);

		QMap<QString, QString> l_map = left_side->getStatusValues(left_side->getCurrentIndex().data(Qt::UserRole).toString());
		QMap<QString, QString> r_map = right_side->getStatusValues(right_side->getCurrentIndex().data(Qt::UserRole).toString());
		
		QStringList all_keys = l_map.keys();
		all_keys.append(r_map.keys());
		all_keys.removeDuplicates();

		for(int i = 0, end = all_keys.count(); i < end; ++i)
		{
			QString dev = all_keys[i];
			bool l_has = l_map.contains(dev);
			bool r_has = r_map.contains(dev);
			
			QString l_val = l_has ? l_map.value(dev) : "";
			QString r_val = r_has ? r_map.value(dev) : "";
			
			if(l_has && r_has)
			{
				bool comp_res = (l_val != r_val);
				left_side->createDeviceStatus(left_side->getStatusRootItem(), dev.split("/"), l_val, comp_res);
				right_side->createDeviceStatus(right_side->getStatusRootItem(), dev.split("/"), r_val, comp_res);
			}
			else
			{
				if(l_has && !r_has)
					left_side->createDeviceStatus(left_side->getStatusRootItem(), dev.split("/"), l_val, true, true);
				else
					right_side->createDeviceStatus(right_side->getStatusRootItem(), dev.split("/"), r_val, true, true);
			}
		}
	}
	CATCH_EXCEPTION("AdvancedCompareProtDialog::changeStatus()");
}

