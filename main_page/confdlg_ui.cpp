#include "configdialog.h"

#include "../pages/dialogpage.h"
#include "../pages/base_page.h"

#include "../common_widgets/status_group.h"

confdlg_ui::confdlg_ui(QWidget* host) : host_widget(host), verticalLayout(NULL)
{
}

confdlg_ui::~confdlg_ui()
{
}
void confdlg_ui::setUpDialog()
{
    QFont font;

	font.setPointSize(11);
    font.setBold(true);
    font.setFamily(QString::fromUtf8("Arial"));
    host_widget->setFont(font);

	contentsWidget = new QListWidget(host_widget);

	contentsWidget->setViewMode(QListView::IconMode);
    contentsWidget->setIconSize(QSize(96, 84));
    contentsWidget->setMovement(QListView::Static);
    contentsWidget->setFixedWidth(128);
    contentsWidget->setSpacing(12);
    contentsWidget->setFont(font);

    pagesWidget = new QStackedWidget(host_widget);
	pagesWidget->setMinimumWidth(300);

	if(verticalLayout)
		delete verticalLayout;

	verticalLayout = new QVBoxLayout;
	Status_Group* s_gr = new Status_Group(host_widget);
	s_gr->setObjectName("StatusGrid");
	verticalLayout->addWidget(s_gr);
	//verticalLayout->addStretch();
	//verticalLayout->it;


//	AddPage<DialogPage>("Автомат",   ":/images/auto.PNG"   );
	AddPage<DialogPage>("Диалог",    ":/images/dialog.PNG" );
	AddPage<DialogPage>("Диалог",    ":/images/archive.PNG");
//	AddPage<DialogPage>("Архив",     ":/images/archive.PNG");
//	AddPage<DialogPage>("Редактор",  ":/images/editor.PNG" );
//	AddPage<DialogPage>("Настройки", ":/images/archive.PNG");


    QHBoxLayout *horizontalLayout = new QHBoxLayout;
    horizontalLayout->addWidget(contentsWidget);
	horizontalLayout->addWidget(pagesWidget);
	horizontalLayout->addLayout(verticalLayout);

    host_widget->setLayout(horizontalLayout);

    contentsWidget->setCurrentRow(0);

    host_widget->setWindowTitle(QObject::tr("Выбор режима"));

	QObject::connect(contentsWidget,SIGNAL(currentItemChanged(QListWidgetItem*,QListWidgetItem*)),host_widget, SLOT(changePage(QListWidgetItem*,QListWidgetItem*)));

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
