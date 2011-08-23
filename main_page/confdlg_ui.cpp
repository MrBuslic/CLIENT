#include "configdialog.h"
#include "../pages/autopage.h"
#include "../pages/dialogpage.h"
#include "../pages/base_page.h"
#include "../pages/editorpage.h"
#include "../MKPA_state.h"
#include "../additional_thread/execThread.h"

confdlg_ui::confdlg_ui(QWidget* host) : host_widget(host), verticalLayout(NULL)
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

	QDockWidget* pages_dock = new QDockWidget(main,Qt::Widget);
	pages_dock->setAllowedAreas(Qt::RightDockWidgetArea);
	pages_dock->setFeatures(QDockWidget::NoDockWidgetFeatures);
	pages_dock->setTitleBarWidget(new QLabel());
	pages_dock->titleBarWidget()->close();
	pages_dock->setWidget(rightPanel);
	main->addDockWidget(Qt::RightDockWidgetArea, pages_dock);
	pages_dock->setMinimumWidth(250);

    QHBoxLayout *horizontalLayout = new QHBoxLayout;
    horizontalLayout->addWidget(contentsWidget);
	horizontalLayout->addWidget(main);
	//horizontalLayout->addLayout(verticalLayout);

    host_widget->setLayout(horizontalLayout);

    contentsWidget->setCurrentRow(0);

    host_widget->setWindowTitle("Выбор режима");

	QObject::connect(contentsWidget,SIGNAL(currentItemChanged(QListWidgetItem*,QListWidgetItem*)),host_widget, SLOT(changePage(QListWidgetItem*,QListWidgetItem*)));
	
	static_cast<ConfigDialog*>(host_widget)->changePage(contentsWidget->currentItem(), NULL);
	QObject::connect(pagesWidget->widget(findPageIndex(instruments::autoPN())),SIGNAL(goToEditorPage(QString,QStringList)),pagesWidget->widget(findPageIndex(instruments::editPN())),SLOT(checkFiles(QString,QStringList)));
	QObject::connect(pagesWidget->widget(findPageIndex(instruments::autoPN())),SIGNAL(goToEditorPage(QString,QStringList)),host_widget,SLOT(toPage(QString)));
}


void confdlg_ui::SetPage(QListWidgetItem *current)
{
	base_page* bp = static_cast<base_page*>(pagesWidget->currentWidget());
	bp->RemoveWidgetsFromPanel();

	pagesWidget->setCurrentIndex(contentsWidget->row(current));	
	bp = static_cast<base_page*>(pagesWidget->currentWidget());
	bp->AddWidgetsToPanel();
}
Status_Group* confdlg_ui::getStatusGroup()
{
	return s_gr;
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