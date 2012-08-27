#include "configdialog.h"
#include "../pages/autopage.h"
#include "../pages/dialogpage.h"
#include "../pages/base_page.h"
#include "../pages/editorpage.h"
#include "../pages/archivepage.h"
#include "../pages/optionspage.h"
#include "../MKPA_state.h"
#include "../additional_thread/execThread.h"

confdlg_ui::confdlg_ui(QWidget* host) : host_widget(host), verticalLayout(NULL)
{
	pages_names.insert(AUTO_PAGE, "Автомат");
	pages_names.insert(DIALOG_PAGE, "Диалог");
	pages_names.insert(ARCHIVE_PAGE, "Архив");
	pages_names.insert(EDITOR_PAGE, "Редактор");
	pages_names.insert(OPTIONS_PAGE, "Настройки");
}

confdlg_ui::~confdlg_ui()
{
}

QString confdlg_ui::getPageName(pages page_ind) const
{
	try
	{
		return pages_names[page_ind];
	}
	CATCH_EXCEPTION("confdlg_ui::getPageName()");
	return "";
}

void confdlg_ui::setUpDialog(ClientOptions* options)
{
	op = options;
    host_widget->setFont(instruments::mainFont());

	contentsWidget = new QListWidget(host_widget);

	contentsWidget->setViewMode(QListView::IconMode);
    contentsWidget->setIconSize(QSize(96, 84));
    contentsWidget->setMovement(QListView::Static);
    contentsWidget->setFixedWidth(128);
    contentsWidget->setSpacing(12);
    contentsWidget->setFont(instruments::mainFont());

    pagesWidget = new QStackedWidget(host_widget);
	pagesWidget->setMinimumWidth(300);
	if(verticalLayout)
		delete verticalLayout;
	
	rightPanel = new QGroupBox;

	verticalLayout = new QVBoxLayout(rightPanel);
	s_gr = new Status_Group(host_widget);
	s_gr->setDefaultModel(&MKPASTATE::Instance());
	s_gr->setObjectName("StatusGrid");
	
	QObject::connect(&MKPASTATE::Instance(),SIGNAL(modelReset()),s_gr,SLOT(updateTreeColumnSize()));

	verticalLayout->addWidget(s_gr,0,Qt::AlignTop);
	
	AddPage<AutoPage>	(getPageName(confdlg_ui::AUTO_PAGE),	":/images/auto.PNG",	op);
	AddPage<DialogPage>	(getPageName(confdlg_ui::DIALOG_PAGE),	":/images/dialog.PNG",	op);
	AddPage<ArchivePage>(getPageName(confdlg_ui::ARCHIVE_PAGE), ":/images/archive.PNG", op);
	AddPage<EditorPage>	(getPageName(confdlg_ui::EDITOR_PAGE),	":/images/editor.PNG",	op);
	AddPage<OptionsPage>(getPageName(confdlg_ui::OPTIONS_PAGE),	":/images/options.png", op);

	QMainWindow* main = new QMainWindow;
	main->setCentralWidget(pagesWidget);
	pagesWidget->setMinimumWidth(750);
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
	emergency_btn->setShortcut(QKeySequence("Ctrl+Shift+Del"));
	
	emergency_btn->setFont(font3);

	v_layout->addWidget(contentsWidget);
	v_layout->addWidget(emergency_btn);

    horizontalLayout->addLayout(v_layout);
	horizontalLayout->addWidget(main);

    contentsWidget->setCurrentRow(0);

	QObject::connect(contentsWidget,SIGNAL(currentItemChanged(QListWidgetItem*,QListWidgetItem*)),host_widget, SLOT(changePage(QListWidgetItem*,QListWidgetItem*)));

	static_cast<ConfigDialog*>(host_widget)->changePage(contentsWidget->currentItem(), NULL);
}

void confdlg_ui::SetPage(QListWidgetItem *current)
{
	try
	{
		int row = contentsWidget->row(current);
			
		base_page* bp = static_cast<base_page*>(pagesWidget->currentWidget());
		bp->RemoveWidgetsFromPanel();

		pagesWidget->setCurrentIndex(row);	
		bp = static_cast<base_page*>(pagesWidget->currentWidget());
		bp->AddWidgetsToPanel();
		contentsWidget->selectionModel()->select(contentsWidget->model()->index(row, 0), QItemSelectionModel::Select);
	}
	CATCH_EXCEPTION("confdlg_ui::SetPage()");
}

QWidget* confdlg_ui::getSGTestButton()
{
	try
	{
		return static_cast<QWidget*>(s_gr->getTestButton());
	}
	CATCH_EXCEPTION("confdlg_ui::getSGTestButton()");
	return 0;
}

QPushButton* confdlg_ui::getEmergencyButton()
{
	return emergency_btn;
}

int confdlg_ui::findPageIndex(const QString& text)
{
	try
	{
		for(int i = 0, end = contentsWidget->count(); i < end; ++i)
			if(contentsWidget->item(i)->text() == text)
				return i;
	}
	CATCH_EXCEPTION("confdlg_ui::findPageIndex()");
	return 0;

}

void confdlg_ui::goToPage(pages page_ind)
{	
	try
	{
		contentsWidget->setCurrentRow(findPageIndex(getPageName(page_ind)));
	}
	CATCH_EXCEPTION("confdlg_ui::goToPage()");
}

void confdlg_ui::setAutoPageEnable(bool enabled)
{
	try
	{
		contentsWidget->item(findPageIndex(getPageName(confdlg_ui::AUTO_PAGE)))->setFlags(enabled ? (Qt::ItemIsEnabled | Qt::ItemIsSelectable) : Qt::NoItemFlags);
	}
	CATCH_EXCEPTION("confdlg_ui::setAutoPageEnable()");
}

void confdlg_ui::setFocusToStackWidget()
{
	try
	{
		contentsWidget->setFocus();
	}
	CATCH_EXCEPTION("confdlg_ui::setFocusToStackWidget()");
}

void confdlg_ui::InsertPanelWidget(QWidget* widget, int index)
{
	try
	{
		widget->show();
		verticalLayout->insertWidget(index, widget);
	}
	CATCH_EXCEPTION("confdlg_ui::InsertPanelWidget()");
}

void confdlg_ui::RemovePanelWidget(int index)
{
	try
	{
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