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
	connect(from_box,SIGNAL(stateChanged(int)),this,SLOT(updateSearchDT()));
	connect(until_box,SIGNAL(stateChanged(int)),this,SLOT(updateSearchDT()));
	
	
	
	///Обработка изменений содержимых полей
	connect(from_edit,SIGNAL(editingFinished()),this,SLOT(updateSearchDT()));
	connect(until_edit,SIGNAL(editingFinished()),this,SLOT(updateSearchDT()));
	connect(include_box,SIGNAL(stateChanged(int)),this,SLOT(updateSearchName()));
	connect(search_field,SIGNAL(textChanged(QString)),this,SLOT(updateSearchName()));
	
	connect(this,SIGNAL(dateTimeChanged(QDateTime,QDateTime)),_parent,SLOT(updateSearchDT(QDateTime,QDateTime)));
	connect(this,SIGNAL(nameChanged(QString)),_parent,SLOT(renewProtListWithName(QString)));
	
	updateSearchDT();
}
void DateTimeFilterPanel::updateSearchName()
{
	QString name = include_box->isChecked() ? search_field->text() : "";
	emit nameChanged(name);
}
void DateTimeFilterPanel::updateSearchDT()
{
	QDateTime startDT = from_box->isChecked() ? from_edit->dateTime() : QDateTime();		
	QDateTime endDT = until_box->isChecked() ? until_edit->dateTime() : QDateTime::currentDateTime();

	emit dateTimeChanged(startDT,endDT);
}	

void ArchivePage::updateSearchDT(QDateTime startDT, QDateTime endDT)
{
	ui.filterProtList(startDT, endDT);
}
ArchivePage::ArchivePage(QWidget *parent) : base_page(parent), ui(this)
{
	ui.setUpDialog();
	
	connect(&LOGSMODEL::Instance(),	   SIGNAL(updateFilesList(QString,QString,QString,QString)),	this, SLOT(appendFileToList(QString,QString,QString,QString)));
	connect(parent,					   SIGNAL(updateArchiveList()),					this, SLOT(updateFilesTree()));
	
	w_list.push_back(WIDGETS_POS());
	Loki::Field<0>(w_list.back()) = new DateTimeFilterPanel(this);
	Loki::Field<1>(w_list.back()) = 1;
}

void ArchivePage::updateFilesTree()
{
	ui.updateFilesTree();
}

void ArchivePage::appendFileToList(QString path,QString fileName,QString log_file,QString dv_file)
{
	LOGSMODEL::Instance().logFileIsDownLoaded(path+"/"+fileName);
	int pos = QRegExp("_\\d+\\.\\d+\\.\\d+\\_\\d+\\.\\d+\\.\\d+").lastIndexIn(fileName);
	
	ui.appendFileToList(fileName.left(pos),fileName,log_file,dv_file);
}
void ArchivePage::list_item_clicked(const QModelIndex &index)
{
	if(index.data(Qt::UserRole) != "log")
		return;
	QModelIndex ind = ui.getCurrentTreeMI();
	QString app_dir = QCoreApplication::applicationDirPath();
	QString in_path = index.data(ArchivePage_ui::InPathRole).toString();

	QString f_name = QString("%1%2/%3_%4.log").arg(instruments::protocolsFullPath())
											   .arg(in_path.isEmpty() ? in_path : "/"+in_path)
											   .arg(ind.data().toString())
											   .arg(index.data(Qt::DisplayRole).toString());

	QString log_file = QString("%1/%2/%3").arg(app_dir)
											.arg(instruments::logsPath())
											.arg(index.data(ArchivePage_ui::LogRole).toString());

	QString dv_file = QString("%1/%2/%3").arg(app_dir)
										   .arg(instruments::getStatusLogDir())
										   .arg(index.data(ArchivePage_ui::DvStatusRole).toString());

	AdvancedProtocolDialog dial;
 	dial.setDataToSide(log_file, f_name, dv_file, AdvancedProtocolDialog::LEFT);

	dial.exec();
}
void ArchivePage::tree_item_clicked(const QModelIndex &index)
{
	ui.updateFilesList(index.data().toString(),index.data(ArchivePage_ui::InPathRole).toString());
}
void ArchivePage::renewProtListWithName(QString name)
{
	ui.renewProtListWithName(name);
}