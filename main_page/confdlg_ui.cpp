#include "configdialog.h"
#include "../pages/autopage.h"
#include "../pages/dialogpage.h"
#include "../pages/base_page.h"
#include "../pages/editorpage.h"
#include "../MKPA_state.h"
#include "../additional_thread/execThread.h"

confdlg_ui::confdlg_ui(QWidget* host) : host_widget(host), verticalLayout(NULL), e_btn_pressed(false)
{
}

confdlg_ui::~confdlg_ui()
{
}
void confdlg_ui::setUpDialog()
{
    host_widget->setFont(instruments::firstFont());

	contentsWidget = new QListWidget(host_widget);

	contentsWidget->setViewMode(QListView::IconMode);
    contentsWidget->setIconSize(QSize(96, 84));
    contentsWidget->setMovement(QListView::Static);
    contentsWidget->setFixedWidth(128);
    contentsWidget->setSpacing(12);
    contentsWidget->setFont(instruments::firstFont());

    pagesWidget = new QStackedWidget(host_widget);
	pagesWidget->setMinimumWidth(300);
	if(verticalLayout)
		delete verticalLayout;
	
	rightPanel = new QGroupBox;

	verticalLayout = new QVBoxLayout(rightPanel);
	s_gr = new Status_Group(host_widget);
	s_gr->setDefaultModel(&MKPASTATE::Instance());
	s_gr->setObjectName("StatusGrid");
	verticalLayout->addWidget(s_gr,0,Qt::AlignTop);
	//verticalLayout->addStretch();
	//verticalLayout->it;

	AddPage<AutoPage>(instruments::autoPN(),   ":/images/auto.PNG"   );
	AddPage<DialogPage>(instruments::dialPN(),    ":/images/dialog.PNG" );
//	AddPage<DialogPage>("Архив",     ":/images/archive.PNG");
	AddPage<EditorPage>(instruments::editPN(),  ":/images/editor.PNG" );
//	AddPage<DialogPage>("Настройки", ":/images/archive.PNG");

	QMainWindow* main = new QMainWindow;
	main->setCentralWidget(pagesWidget);
	pagesWidget->setMinimumWidth(550);
	QDockWidget* pages_dock = new QDockWidget(main,Qt::Widget);
	pages_dock->setAllowedAreas(Qt::RightDockWidgetArea);
	pages_dock->setFeatures(QDockWidget::NoDockWidgetFeatures);
	pages_dock->setTitleBarWidget(new QWidget());
	pages_dock->titleBarWidget()->close();
	pages_dock->setWidget(rightPanel);
	main->addDockWidget(Qt::RightDockWidgetArea, pages_dock);
	pages_dock->setMinimumWidth(250);

	QHBoxLayout *horizontalLayout = new QHBoxLayout(host_widget);
	QVBoxLayout* v_layout = new QVBoxLayout;
	
	QFont font3;
    font3.setFamily(QString::fromUtf8("Arial"));
    font3.setPointSize(11);
    font3.setBold(true);
    font3.setWeight(75);

	emergency_btn = new QPushButton(QIcon(":/images/emergency_pop.png"),"");
	emergency_btn->setIconSize(QSize(100,100));
	
	emergency_btn->setFont(font3);

	v_layout->addWidget(contentsWidget);
	v_layout->addWidget(emergency_btn);

    horizontalLayout->addLayout(v_layout);
	horizontalLayout->addWidget(main);

    contentsWidget->setCurrentRow(0);

	QObject::connect(contentsWidget,SIGNAL(currentItemChanged(QListWidgetItem*,QListWidgetItem*)),host_widget, SLOT(changePage(QListWidgetItem*,QListWidgetItem*)));
	QObject::connect(emergency_btn,SIGNAL(clicked()),host_widget,SLOT(emergency_btn_clicked()));
	static_cast<ConfigDialog*>(host_widget)->changePage(contentsWidget->currentItem(), NULL);
}


void confdlg_ui::SetPage(QListWidgetItem *current)
{
	base_page* bp = static_cast<base_page*>(pagesWidget->currentWidget());
	bp->RemoveWidgetsFromPanel();

	pagesWidget->setCurrentIndex(contentsWidget->row(current));	
	bp = static_cast<base_page*>(pagesWidget->currentWidget());
	bp->AddWidgetsToPanel();
}
QWidget* confdlg_ui::getSGTestButton()
{
	return static_cast<QWidget*>(s_gr->getTestButton());
}
int confdlg_ui::findPageIndex(const QString& text)
{
	for(int i=0;i<contentsWidget->count();i++)
		if(contentsWidget->item(i)->text() == text)
			return i;
	return 0;
}
void confdlg_ui::goToPage(QString name)
{	
	contentsWidget->setCurrentRow(findPageIndex(name));
}
void confdlg_ui::setAutoPageEnable(bool enabled)
{
	if(enabled)
		contentsWidget->item(findPageIndex(instruments::autoPN()))->setFlags(Qt::ItemIsEnabled|Qt::ItemIsSelectable);
	else
		contentsWidget->item(findPageIndex(instruments::autoPN()))->setFlags(Qt::NoItemFlags);
}

void confdlg_ui::setEBtnIcon()
{
	e_btn_pressed = !e_btn_pressed;
	e_btn_pressed ? emergency_btn->setIcon(QIcon(":images/emergency_push.png")) : emergency_btn->setIcon(QIcon(":images/emergency_pop.png"));
}