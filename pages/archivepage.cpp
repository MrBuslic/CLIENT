#include "archivepage.h"

DateTimeFilterPanel::DateTimeFilterPanel(QWidget *_parent): QGroupBox(_parent)
{
	setTitle("Фильтрация");
	setFixedHeight(120);
	setFont(instruments::firstFont());
	QGridLayout * g_layout = new QGridLayout(this);

	from_box = new QCheckBox("с",this);
	from_edit = new QDateTimeEdit(this);

	until_box = new QCheckBox("по",this);
	until_edit = new QDateTimeEdit(this);
	until_edit->setDate(QDate::currentDate());

	include_box = new QCheckBox("содержит",this);
	search_field = new QLineEdit(this);
	
	g_layout->addWidget(from_box,0,0);
	g_layout->addWidget(from_edit,0,1);
	g_layout->addWidget(until_box,1,0);
	g_layout->addWidget(until_edit,1,1);
	g_layout->addWidget(include_box,2,0);
	g_layout->addWidget(search_field,2,1);
}



ArchivePage::ArchivePage(QWidget *parent) : base_page(parent), ui(this)
{

	ui.setUpDialog();
	
	connect(LOGSMODEL::Instance().db,SIGNAL(updateFilesList(QString)),this,SLOT(updateList(QString)));
	connect(parent,SIGNAL(updateArchiveList(QString)),this,SLOT(updateList(QString)));
	
	w_list.push_back(WIDGETS_POS());
	Loki::Field<0>(w_list.back()) = new DateTimeFilterPanel(this);
	Loki::Field<1>(w_list.back()) = 1;
}

void ArchivePage::updateList(QString fileName)
{
	if(fileName!="")
		LOGSMODEL::Instance().db->fileDownLoaded(fileName);
	ui.updateFilesList();
}
