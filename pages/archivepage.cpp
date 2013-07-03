#include "archivepage.h"
#include "../logs/ProtocolDialog.h"

DateTimeFilterPanel::DateTimeFilterPanel(QWidget *_parent): QGroupBox(_parent)
{
	setTitle("Фильтрация");
	setFixedHeight(120);
	setFont(instruments::mainFont());
	QGridLayout * g_layout = new QGridLayout(this);

	from_box	= new QCheckBox("с",this);
	from_edit	= new QDateTimeEdit(this);
	
	from_edit->setDisplayFormat("yyyy.MM.dd HH.mm.ss");

	until_box	= new QCheckBox("по",this);
	until_edit	= new QDateTimeEdit(this);

	until_edit->setDisplayFormat("yyyy.MM.dd HH.mm.ss");
	until_edit->setDate(QDate::currentDate());

	include_box	 = new QCheckBox("название",this);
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
	
	connect(this,SIGNAL(dateTimeChanged(QDateTime,QDateTime)),_parent,SLOT(updateDT(QDateTime,QDateTime)));
	connect(_parent,SIGNAL(needUpdateDT()),this,SLOT(updateSearchDT()));
	connect(this,SIGNAL(nameChanged(QString)),_parent,SLOT(renewProtListWithName(QString)));
	
}
void DateTimeFilterPanel::updateSearchName()
{
	try
	{
		Trace T("DateTimeFilterPanel::updateSearchName");
		QString name = include_box->isChecked() ? search_field->text() : "";
		emit nameChanged(name);
	}
	CATCH_EXCEPTION("DateTimeFilterPanel::updateSearchName()");
}

void DateTimeFilterPanel::updateSearchDT()
{
	try
	{
		Trace T("DateTimeFilterPanel::updateSearchDT");
		QDateTime startDT = from_box->isChecked() ? from_edit->dateTime() : QDateTime();		
		QDateTime endDT = until_box->isChecked() ? until_edit->dateTime() : QDateTime::currentDateTime();

		emit dateTimeChanged(startDT, endDT);
	}
	CATCH_EXCEPTION("DateTimeFilterPanel::updateSearchDT()");
}	

void ArchivePage::updateDT(QDateTime startDT, QDateTime endDT)
{
	Trace T("ArchivePage::updateDT");
	ui.filterProtList(startDT, endDT);
}

ArchivePage::ArchivePage(const ClientOptions* options, QWidget *parent) : base_page(parent), ui(this), op(options)
{
	ui.setUpDialog();
	
	connect(&LOGSMODEL::Instance(), SIGNAL(updateFilesList(QString, QString)), this, SLOT(appendFileToList(QString, QString)));
	
	w_list.push_back(WIDGETS_POS());
	Loki::Field<0>(w_list.back()) = new DateTimeFilterPanel(this);
	Loki::Field<1>(w_list.back()) = 1;
}

void ArchivePage::updateFilesTree()
{
	Trace T("ArchivePage::updateFilesTree");
	ui.updateFilesTree();
}

void ArchivePage::appendFileToList(QString path,QString fileName)
{
	Trace T("ArchivePage::appendFileToList");
	LOGSMODEL::Instance().logFileIsDownLoaded(QString("%1/%2").arg(path).arg(fileName));

	ui.appendFileToList(fileName.left(QRegExp("_\\d+\\.\\d+\\.\\d+\\_\\d+\\.\\d+\\.\\d+").lastIndexIn(fileName)), fileName);
}

void ArchivePage::list_item_dbl_clicked(const QModelIndex &index)
{
	Trace T(QString("ArchivePage::list_item_dbl_clicked row %1").arg(index.row()).toStdString());
	QString tmp_str = index.data().toString();
	QString prot_commnon = ui.getMainTreeCurrentIndex().data().toString();
	
	QWidget widg;
	instruments::showWaitMsg(&widg, "Идет загрузка протокола...");
	ProtocolDialog p_dlg(QString("%1_%2.log").arg(prot_commnon).arg(tmp_str), ui.getCurrentProtocols(), op);
	widg.close();
	p_dlg.exec();
}

void ArchivePage::tree_item_clicked(const QModelIndex &index)
{
	Trace T(QString("ArchivePage::tree_item_clicked row %1").arg(index.row()).toStdString());
	if(index.data(Qt::UserRole).toInt() !=  ArchivePage_ui::JSFILE)
		ui.clearProtList();
	else
	{
		emit needUpdateDT();
		ui.updateFilesList(index.data().toString(), index.data(ArchivePage_ui::InPathRole).toString());
	}
}
void ArchivePage::renewProtListWithName(QString name)
{
	Trace T(QString("ArchivePage::renewProtListWithName name %1").arg(name).toStdString());
	ui.renewProtListWithName(name);
}

void ArchivePage::removeFile()
{
	Trace T("ArchivePage::removeFile");
	QModelIndex ind = ui.getMainTreeCurrentIndex();
	QString prot_commnon = ind.data().toString();
	QString full_name = QString("%1_%2.log").arg(prot_commnon).arg(ui.getSelectedProtocolIndex().data().toString());
	if(instruments::showSimpleMsg("Подтверждение операции", QString("Вы действительно хотите удалить протокол\n%1?").arg(full_name)))
	{
		LOGSMODEL::Instance().removeFileFromDB("", full_name);
		ui.updateFilesList(prot_commnon, ind.data(ArchivePage_ui::InPathRole).toString());
	}
}

void ArchivePage::pjListsItemDoubleClicked(const QModelIndex& index)
{
	Trace T(QString("ArchivePage::pjListsItemDoubleClicked row %1").arg(index.row()).toStdString());
	QString f_name = index.data().toString();
	QString file_path = QString("%1/%2.txt").arg(op->get(ClientOptions::LOGS).toString()).arg(f_name);
	if(QFile::exists(file_path))
		ui.showFileData(file_path);
	else
		LOGSMODEL::Instance().removeFileFromDB(QString("Файл %1 был удален в процессе работы программы").arg(f_name),  f_name + ".txt"); 
}

void ArchivePage::removeVisibleWidg(QString f_name)
{
	Trace T(QString("ArchivePage::removeVisibleWidg f_name %1").arg(f_name).toStdString());
	ui.removeVisibleWidg(f_name);
}