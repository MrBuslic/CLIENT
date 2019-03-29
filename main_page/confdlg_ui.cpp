#include "confdlg_ui.h"
#include "../pages/autopage.h"
#include "../pages/dialogpage.h"
#include "../pages/editorpage.h"
#include "../pages/archivepage.h"
#include "../pages/optionspage.h"
#include "../MKPA_state.h"
#include "../additional_thread/itc_object.h"

void MyListWidget::mousePressEvent(QMouseEvent* ev)
{
	//Trace T("MyListWidget::mousePressEvent");
	QListWidgetItem* cur_item = itemAt(ev->pos());
	if(cur_item && (cur_item->data(Qt::UserRole).toInt() == confdlg_ui::ARCHIVE_PAGE))
		return setCurrentItem(cur_item);

	QListWidget::mousePressEvent(ev);
}

void MyListWidget::keyPressEvent(QKeyEvent* ev)
{
	//Trace T("MyListWidget::keyPressEvent");
	int key = ev->key();
	if((key == Qt::Key_Down) ||(key == Qt::Key_Up))
	{
		int row = selectionModel()->selectedRows()[0].row();
		QListWidgetItem* cur_item = 0;

		if((key == Qt::Key_Down) && (row < model()->rowCount()))
			cur_item = item(row + 1);
		else if((key == Qt::Key_Up) && (row > 0))
			cur_item = item(row - 1);

		if(cur_item && cur_item->data(Qt::UserRole).toInt() == confdlg_ui::ARCHIVE_PAGE)
			return setCurrentItem(cur_item);
	}
	QListWidget::keyPressEvent(ev);
}

confdlg_ui::confdlg_ui(QWidget* host) : host_widget(host), verticalLayout(NULL)
{
}

void confdlg_ui::setUpDialog(ClientOptions* options)
{
	op = options;
    host_widget->setFont(instruments::mainFont());

	contentsWidget = new MyListWidget(host_widget);

	contentsWidget->setViewMode(QListView::IconMode);
    contentsWidget->setIconSize(QSize(96, 84));
    contentsWidget->setMovement(QListView::Static);
    contentsWidget->setFixedWidth(128);
    contentsWidget->setSpacing(12);
    contentsWidget->setFont(instruments::mainFont());

    pagesWidget = new QStackedWidget(host_widget);
	
	rightPanel = new QGroupBox;

	QVBoxLayout* right_panel_lay = new QVBoxLayout(rightPanel);
	verticalLayout = new QVBoxLayout;
	s_gr = new Status_Group(host_widget);
	s_gr->setDefaultModel(MKPASTATE::Instance().getMKPADevicesModel());
	s_gr->setObjectName("StatusGrid");
	QObject::connect(MKPASTATE::Instance().getMKPADevicesModel(), SIGNAL(modelReset()), s_gr, SLOT(updateTreeColumnSize()));

	bv_panel = new BVPanel(host_widget);

	verticalLayout->addWidget(s_gr, 0, Qt::AlignTop);
	verticalLayout->addWidget(bv_panel, 0, Qt::AlignTop);
	
	AddPage<AutoPage>	("Автомат",	":/images/auto.PNG",	op, AUTO_PAGE);
	AddPage<DialogPage>	("Диалог",	":/images/dialog.PNG",	op, DIALOG_PAGE);
	AddPage<ArchivePage>("Архив", ":/images/archive.PNG", op, ARCHIVE_PAGE);
	AddPage<EditorPage>	("Редактор",	":/images/editor.PNG",	op, EDITOR_PAGE);
	AddPage<OptionsPage>("Настройки",	":/images/options.png", op, OPTIONS_PAGE);

	LogWindow* log_w = new LogWindow(options, host_widget);
	Log_Widget* l_widget = new Log_Widget();
	log_w->makeInteraction(l_widget);
	log_w->setMinimumHeight(200);
	l_widget->setMinimumSize(300, 250);

	right_panel_lay->addLayout(verticalLayout);
	right_panel_lay->addSpacerItem(new QSpacerItem(1, 20, QSizePolicy::Minimum, QSizePolicy::Expanding));
	right_panel_lay->addWidget(l_widget);
	
	QMainWindow* centralWidget = new QMainWindow;
	centralWidget->setCentralWidget(pagesWidget);

	QMainWindow* main = new QMainWindow;

	main->setCentralWidget(centralWidget);

	QScrollArea* r_panel_scroll = new QScrollArea;
	r_panel_scroll->setWidget(rightPanel);
	r_panel_scroll->setWidgetResizable(true);
	r_panel_scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	r_panel_scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
	r_panel_scroll->show();

	pagesWidget->setMinimumWidth(450);
	QDockWidget* pages_dock = new QDockWidget(main,Qt::Widget);
	pages_dock->setAllowedAreas(Qt::RightDockWidgetArea);
	pages_dock->setFeatures(QDockWidget::NoDockWidgetFeatures);
	pages_dock->setTitleBarWidget(new QWidget());
	pages_dock->titleBarWidget()->close();
	pages_dock->setWidget(r_panel_scroll);
	pages_dock->setMinimumWidth(350);



	QDockWidget* log_dock = new QDockWidget(centralWidget, Qt::Widget);
	log_dock->setAllowedAreas(Qt::BottomDockWidgetArea);
	log_dock->setFeatures(QDockWidget::NoDockWidgetFeatures);
	log_dock->setTitleBarWidget(new QWidget());
	log_dock->titleBarWidget()->close();
	log_dock->setWidget(log_w);
	log_dock->setMinimumHeight(200);

	main->addDockWidget(Qt::RightDockWidgetArea, pages_dock);
	centralWidget->addDockWidget(Qt::BottomDockWidgetArea, log_dock);
	QHBoxLayout *horizontalLayout = new QHBoxLayout(host_widget);
	QVBoxLayout* v_layout = new QVBoxLayout;
	
	QFont font3;
    font3.setFamily(QString::fromUtf8("Arial"));
    font3.setPointSize(11);
    font3.setBold(true);
    font3.setWeight(75);

	emergency_btn = new MyEmergencyButton(QIcon(":/images/emergency_pop.png"),"");
	emergency_btn->setIconSize(QSize(100,100));
	emergency_btn->setShortcut(QKeySequence("Ctrl+Shift+Del"));
	emergency_btn->setToolTip("Аварийный останов(Ctrl+Shift+Del)");
	
	emergency_btn->setFont(font3);

	v_layout->addWidget(contentsWidget);
	v_layout->addWidget(emergency_btn);

    horizontalLayout->addLayout(v_layout);
	horizontalLayout->addWidget(main);

    contentsWidget->setCurrentRow(0);

	QObject::connect(host_widget,				SIGNAL(hotkeysChanged()),										log_w,		  SLOT(updateHotKeys()));
	QObject::connect(contentsWidget,			SIGNAL(currentItemChanged(QListWidgetItem*,QListWidgetItem*)),	host_widget, SLOT(changePage(QListWidgetItem*,QListWidgetItem*)));
	QObject::connect(s_gr->getTestButton(),		SIGNAL(clicked()),												host_widget, SLOT(initTest()));
	QObject::connect(s_gr->getReconfigButton(),	SIGNAL(clicked()),												host_widget, SLOT(reconfigTest()));
	QObject::connect(&ITCObject::Instance(),	SIGNAL(changeIbep(QString)),									s_gr,		 SLOT(updateIbepState(QString)));
	QObject::connect(&ITCObject::Instance(),	SIGNAL(changeKP100(double)),									s_gr,		 SLOT(updateKP100State(double)));
	QObject::connect(&ITCObject::Instance(),	SIGNAL(tmChanged(QVariantList)),								s_gr,		 SLOT(updateTM(QVariantList)));
	QObject::connect(&ITCObject::Instance(), SIGNAL(resistMeasureErr()), 
						s_gr, SLOT(showMeasureResistErr()));
	QObject::connect(emergency_btn,				SIGNAL(leftClicked()),												host_widget, SLOT(emergency_btn_pressed()));
	QObject::connect(emergency_btn, SIGNAL(rightClicked()), host_widget, SLOT(emergency_btn_dbl_clicked()));
	QObject::connect(&ITCObject::Instance(),	SIGNAL(emergencyStop()),										host_widget, SLOT(emergency_btn_pressed()));
	QObject::connect(&ITCObject::Instance(),	SIGNAL(updateBVandUTC(int, QDateTime)),							bv_panel,	 SLOT(updateTime(int, QDateTime)));
	
	const ResistClass& resist = ITCObject::Instance().getResist();

	QObject::connect(&resist, SIGNAL(resistChanged(QString)), s_gr, SLOT(updateResist(QString)));
	QObject::connect(&resist, SIGNAL(errorRp(double, double)), s_gr, SLOT(errorRp(double, double)));
	QObject::connect(&resist, SIGNAL(errorRm(double, double)), s_gr, SLOT(errorRm(double, double)));

	static_cast<ConfigDialog*>(host_widget)->changePage(contentsWidget->currentItem(), NULL);
}

void confdlg_ui::SetPage(QListWidgetItem *current)
{
	try
	{	
		//Trace T(QString("confdlg_ui::SetPage current %1").arg(current->text()).toStdString());
		int row = contentsWidget->row(current);
		current->setSelected(true);
		contentsWidget->setCurrentRow(row);
		base_page* bp = static_cast<base_page*>(pagesWidget->currentWidget());
		bp->RemoveWidgetsFromPanel();

		pagesWidget->setCurrentIndex(row);	
		bp = static_cast<base_page*>(pagesWidget->currentWidget());
		bp->AddWidgetsToPanel();
	}
	CATCH_EXCEPTION("confdlg_ui::SetPage()");
}

QWidget* confdlg_ui::getSGTestButton()
{
	try
	{
		//Trace T("confdlg_ui::getSGTestButton");
		return static_cast<QWidget*>(s_gr->getTestButton());
	}
	CATCH_EXCEPTION("confdlg_ui::getSGTestButton()");
	return 0;
}

QPushButton* confdlg_ui::getEmergencyButton()
{
	return emergency_btn;
}

int confdlg_ui::getPageIndex(pages page_type)
{
	try
	{
		//Trace T(QString("confdlg_ui::getPageIndex page_type %1").arg(page_type).toStdString());
		for(int i = 0, end = contentsWidget->count(); i < end; ++i)
			if(contentsWidget->item(i)->data(Qt::UserRole).toInt() == page_type)
				return i;
	}
	CATCH_EXCEPTION("confdlg_ui::getPageIndex()");
	return 0;

}

void confdlg_ui::goToPage(pages page_ind)
{	
	try
	{
		//Trace T(QString("confdlg_ui::getPageIndex page_ind %1").arg(page_ind).toStdString());
		contentsWidget->setCurrentRow(getPageIndex(page_ind));
	}
	CATCH_EXCEPTION("confdlg_ui::goToPage()");
}

void confdlg_ui::setFocusToStackWidget()
{
	try
	{
		//Trace T("confdlg_ui::setFocusToStackWidget");
		contentsWidget->setFocus();
	}
	CATCH_EXCEPTION("confdlg_ui::setFocusToStackWidget()");
}

void confdlg_ui::InsertPanelWidget(QWidget* widget, int index)
{
	try
	{
		//Trace T(QString("confdlg_ui::InsertPanelWidget index %1").arg(index).toStdString());
		widget->show();
		verticalLayout->insertWidget(index, widget);
	}
	CATCH_EXCEPTION("confdlg_ui::InsertPanelWidget()");
}

void confdlg_ui::RemovePanelWidget(int index)
{
	try
	{
		//Trace T(QString("confdlg_ui::RemovePanelWidget index %1").arg(index).toStdString());
		QLayoutItem* item =  verticalLayout->takeAt(index);
		if(item)
			item->widget()->hide();
	}
	CATCH_EXCEPTION("confdlg_ui::RemovePanelWidget()");
}

QWidget* confdlg_ui::GetControlPanelWidget(const QString& widget) const
{
	try
	{
		//Trace T(QString("confdlg_ui::GetControlPanelWidget widget %1").arg(widget).toStdString());
		if(!verticalLayout)
			return NULL;

		QWidget* wd = NULL;
		for(int i = 0; i < verticalLayout->count(); i++)
		{
			wd = verticalLayout->itemAt(i)->widget();
			if(wd->objectName() == widget)
				break;
		}
		return wd;
	}
	CATCH_EXCEPTION("confdlg_ui::GetControlPanelWidget()");
	return 0;
}

confdlg_ui::pages confdlg_ui::getCurrentPage()
{
	try
	{
		//Trace T("confdlg_ui::getCurrentPage");
		return static_cast<pages>(contentsWidget->currentItem()->data(Qt::UserRole).toInt());
	}
	CATCH_EXCEPTION("confdlg_ui::getCurrentPage()");
	return OPTIONS_PAGE;
}

QWidget* confdlg_ui::getPageWidget(pages page_ind)
{
	//Trace T(QString("confdlg_ui::getPageWidget page_ind %1").arg(page_ind).toStdString());
	return pagesWidget->widget(getPageIndex(page_ind));
}




MyEmergencyButton::MyEmergencyButton(QWidget* parent) : QPushButton(parent) {  }

MyEmergencyButton::MyEmergencyButton(const QIcon& icon, const QString& text, QWidget *parent) : QPushButton(icon, text, parent) {}

void MyEmergencyButton::mousePressEvent(QMouseEvent* ev)
{
	if (ev->button() == Qt::LeftButton)
		emit leftClicked();

	if (ev->button() == Qt::RightButton)
		emit rightClicked();

}

MyAskDialog::MyAskDialog(QWidget* parent) : QDialog(parent)
{
	QVBoxLayout* main_lay = new QVBoxLayout(this);
	this->setWindowTitle("Экстренная команда");
	command_edit = new QLineEdit;
	this->setFixedWidth(350);
	this->setFixedHeight(100);

	QHBoxLayout* btn_lay = new QHBoxLayout();

	accept_btn = new QPushButton("Выполнить");

	reject_btn = new QPushButton("Отмена");
	btn_lay->addWidget(accept_btn);
	btn_lay->addWidget(reject_btn);

	main_lay->addWidget(command_edit);
	main_lay->addLayout(btn_lay);

	connect(accept_btn, &QPushButton::clicked, this, &QDialog::accept);
	connect(reject_btn, &QPushButton::clicked, this, &QDialog::reject);
}