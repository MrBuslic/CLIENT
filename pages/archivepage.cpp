#include "archivepage.h"
#include "../logs/ProtocolDialog.h"
DateTimeFilterPanel::DateTimeFilterPanel(QWidget *_parent): QGroupBox(_parent)
{
	setTitle("Фильтрация");
	setFixedHeight(120);
	setFont(instruments::firstFont());
	QGridLayout * g_layout = new QGridLayout(this);

	from_box	= new QCheckBox("с",this);
	from_edit	= new QDateTimeEdit(this);
	
	from_edit->setDisplayFormat("yyyy.MM.dd HH.mm.ss");

	until_box	= new QCheckBox("по",this);
	until_edit	= new QDateTimeEdit(this);

	until_edit->setDisplayFormat("yyyy.MM.dd HH.mm.ss");
	until_edit->setDate(QDate::currentDate());

	include_box	 = new QCheckBox("содержит",this);
	search_field = new QLineEdit(this);
	
	g_layout->addWidget(from_box,	  0, 0);
	g_layout->addWidget(from_edit,	  0, 1);
	g_layout->addWidget(until_box,	  1, 0);
	g_layout->addWidget(until_edit,	  1, 1);
	g_layout->addWidget(include_box,  2, 0);
	g_layout->addWidget(search_field, 2, 1);

	///Обработка изменений чекбоксов
	connect(from_box,SIGNAL(stateChanged(int)),this,SLOT(makeRetStr()));
	connect(until_box,SIGNAL(stateChanged(int)),this,SLOT(makeRetStr()));
	
	//connect(include_box,SIGNAL(stateChanged(int state )),this,SLOT(makeRetStr()));
	
	///Обработка изменений содержимых полей
	connect(from_edit,SIGNAL(editingFinished()),this,SLOT(makeRetStr()));
	connect(until_edit,SIGNAL(editingFinished()),this,SLOT(makeRetStr()));
	connect(this,SIGNAL(updated(QString)),_parent,SLOT(setQuery(QString)));
	//connect(search_field,SIGNAL(stateChanged(int state )),this,SLOT(makeRetStr())); // Здесь уже 2-ая ступень отсева будет
}
void DateTimeFilterPanel::makeRetStr()
{
	QString ret_str = "";

	
	//Формирование строки запроса фильтрации протоколов(в JSON формате) для выполнения в СУБД
	/////////////////////////////////////////////////////////////////////////////////////////////////
	if(until_box->isChecked() && from_box->isChecked())//Если выставлен интервал времени "с" и "до"
		ret_str += QString("datetime:{$gte:\"%1\",$lte:\"%2\"}").arg(from_edit->text()).arg(until_edit->text());
	else
	{
		if(from_box->isChecked())
			ret_str+=QString("datetime:{$gte:\"%1\"}").arg(from_edit->text());
		else if(until_box->isChecked())
			ret_str+=QString("datetime:{$lte:\"%1\"}").arg(until_edit->text());
	}
	/////////////////////////////////////////////////////////////////////////////////////////////////

	emit updated(ret_str);
}	


ArchivePage::ArchivePage(QWidget *parent) : base_page(parent), ui(this)
{
	ui.setUpDialog();
	
	connect(&LOGSMODEL::Instance(),	   SIGNAL(updateFilesList(QString,QString)),	this, SLOT(appendFileToList(QString,QString)));
	connect(parent,					   SIGNAL(updateArchiveList()),					this, SLOT(updateList()));
	
	w_list.push_back(WIDGETS_POS());
	Loki::Field<0>(w_list.back()) = new DateTimeFilterPanel(this);
	Loki::Field<1>(w_list.back()) = 1;
}

void ArchivePage::updateList()
{
	//ui.updateFilesList();
	ui.updateFilesTree();
}
void ArchivePage::setQuery(QString query)
{
	ui.setQuery(query);
	//ui.updateFilesList();
}
void ArchivePage::appendFileToList(QString path,QString fileName)
{
	LOGSMODEL::Instance().logFileIsDownLoaded(path+"\\"+fileName);
	ui.appendFileToList(fileName);
}
void ArchivePage::list_item_clicked(const QModelIndex &index)
{
	if(index.data(Qt::UserRole) != "log")
		return;
	QModelIndex ind = ui.getCurrentTreeMI();

	QString in_path = index.data(ArchivePage_ui::InPathRole).toString();
	QString f_name = QString("%1%2\\%3_%4.log")
										.arg(instruments::protocolsFullPath())
										.arg(in_path.isEmpty() ? in_path : "\\"+in_path)
										.arg(ind.data().toString())
										.arg(index.data(Qt::DisplayRole).toString());

	QString log_file = index.data(ArchivePage_ui::LogRole).toString();
	QString dv_file = index.data(ArchivePage_ui::DvStatusRole).toString();

	AdvancedProtocolDialog dial;
 	dial.setDataToSide(log_file, f_name, dv_file, AdvancedProtocolDialog::LEFT);

	dial.exec();
}
void ArchivePage::tree_item_clicked(const QModelIndex &index)
{
	ui.updateFilesList(index.data().toString(),index.data(ArchivePage_ui::InPathRole).toString());
}