#include "configdialog.h"
#include "../pages/autopage.h"
#include "../pages/dialogpage.h"
#include "../pages/base_page.h"
#include "../pages/editorpage.h"
#include "../pages/archivepage.h"
#include "../pages/optionspage.h"
#include "../MKPA_state.h"
#include "../additional_thread/execThread.h"

void MyListWidget::mousePressEvent(QMouseEvent* ev)
{
	QListWidgetItem* cur_item = itemAt(ev->pos());
	if(cur_item)
	{
		if(cur_item->data(Qt::UserRole).toInt() == confdlg_ui::ARCHIVE_PAGE)
		{
			int row = selectionModel()->selectedRows()[0].row();
			return setCurrentItem(cur_item);
			//return emit currentItemChanged(cur_item, item(row));
		}
	}
	QListWidget::mousePressEvent(ev);
}

void MyListWidget::keyPressEvent(QKeyEvent* ev)
{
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
			return emit currentItemChanged(cur_item, item(row));
	}
	QListWidget::keyPressEvent(ev);
}

confdlg_ui::confdlg_ui(QWidget* host) : host_widget(host), verticalLayout(NULL)
{
}

confdlg_ui::~confdlg_ui()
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
	/*if(verticalLayout)
		delete verticalLayout;*/
	
	rightPanel = new QGroupBox;

	verticalLayout = new QVBoxLayout(rightPanel);
	s_gr = new Status_Group(host_widget);
	s_gr->setDefaultModel(&MKPASTATE::Instance());
	s_gr->setObjectName("StatusGrid");
	
	QObject::connect(&MKPASTATE::Instance(),SIGNAL(modelReset()),s_gr,SLOT(updateTreeColumnSize()));

	verticalLayout->addWidget(s_gr, 0, Qt::AlignTop);
	
	AddPage<AutoPage>	("Автомат",	":/images/auto.PNG",	op, AUTO_PAGE);
	AddPage<DialogPage>	("Диалог",	":/images/dialog.PNG",	op, DIALOG_PAGE);
	AddPage<ArchivePage>("Архив", ":/images/archive.PNG", op, ARCHIVE_PAGE);
	AddPage<EditorPage>	("Редактор",	":/images/editor.PNG",	op, EDITOR_PAGE);
	AddPage<OptionsPage>("Настройки",	":/images/options.png", op, OPTIONS_PAGE);

	QMainWindow* main = new QMainWindow;
	main->setCentralWidget(pagesWidget);
	pagesWidget->setMinimumWidth(450);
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
	emergency_btn->setToolTip("Аварийный останов(Ctrl+Shift+Del)");
	
	emergency_btn->setFont(font3);

	v_layout->addWidget(contentsWidget);
	v_layout->addWidget(emergency_btn);

    horizontalLayout->addLayout(v_layout);
	horizontalLayout->addWidget(main);

    contentsWidget->setCurrentRow(0);

	QObject::connect(contentsWidget,		 SIGNAL(currentItemChanged(QListWidgetItem*,QListWidgetItem*)), host_widget, SLOT(changePage(QListWidgetItem*,QListWidgetItem*)));
	QObject::connect(s_gr->getTestButton(),	 SIGNAL(clicked()),												host_widget, SLOT(initTest()));
	QObject::connect(emergency_btn,			 SIGNAL(pressed()),												host_widget, SLOT(emergency_btn_pressed()));
	QObject::connect(emergency_btn,			 SIGNAL(released()),											host_widget, SLOT(emergency_btn_released()));

	static_cast<ConfigDialog*>(host_widget)->changePage(contentsWidget->currentItem(), NULL);
}

void confdlg_ui::SetPage(QListWidgetItem *current)
{
	try
	{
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
		return static_cast<QWidget*>(s_gr->getTestButton());
	}
	CATCH_EXCEPTION("confdlg_ui::getSGTestButton()");
	return 0;
}

QPushButton* confdlg_ui::getEmergencyButton()
{
	return emergency_btn;
}

int confdlg_ui::findPageIndex(pages page_type)
{
	try
	{
		for(int i = 0, end = contentsWidget->count(); i < end; ++i)
			if(contentsWidget->item(i)->data(Qt::UserRole).toInt() == page_type)
				return i;
	}
	CATCH_EXCEPTION("confdlg_ui::findPageIndex()");
	return 0;

}

void confdlg_ui::goToPage(pages page_ind)
{	
	try
	{
		contentsWidget->setCurrentRow(findPageIndex(page_ind));
	}
	CATCH_EXCEPTION("confdlg_ui::goToPage()");
}

void confdlg_ui::setEnableExecute(bool enabled)
{
	try
	{
		QMetaObject::invokeMethod(host_widget, "changeEditorExec", Qt::DirectConnection, Q_ARG(bool, enabled));
		contentsWidget->item(findPageIndex(AUTO_PAGE))->setFlags(enabled ? (Qt::ItemIsEnabled | Qt::ItemIsSelectable) : Qt::NoItemFlags);
	}
	CATCH_EXCEPTION("confdlg_ui::setEnableExecute()");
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