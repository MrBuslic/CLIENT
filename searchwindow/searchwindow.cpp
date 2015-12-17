#include "searchwindow.h"
#include "../common_functions/instruments.h"///Only for setFont!
#include "../logs/logs_model.h"
#include <qmenu.h>
#include <qaction.h>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QToolButton>
#include <QLabel>
#include <QPushButton>
#include <QCheckBox>
#include <QDialogButtonBox>
#include <QDialog>
#include <QGroupBox>

SearchBox::SearchBox(QWidget *parent): QWidget(parent)
{
    QHBoxLayout* h_layout = new QHBoxLayout(this);
	
    editor = new QLineEdit();
	editor->installEventFilter(this);
	editor->setFixedHeight(24);
	editor->setToolTip("Поле поиска.");

    search_model = new QStandardItemModel();

    sfp_model = new QSortFilterProxyModel();
    sfp_model->setFilterKeyColumn(0);
    sfp_model->setFilterRegExp(".*");
    sfp_model->setSourceModel(search_model);

    popup = new QListView();
    popup->setModel(sfp_model);
	popup->setWindowFlags(Qt::Popup);
    popup->setFocusProxy(parent);
    popup->setMouseTracking(true);
    popup->setFrameStyle(QFrame::Box | QFrame::Plain);
    popup->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    popup->installEventFilter(this);
	popup->setFont(instruments::mainFont());
	popup->setToolTip("Результат поиска.");

    timer = new QTimer(this);
    timer->setSingleShot(true);
    timer->setInterval(250);
    option_but = new QToolButton();
	option_but->setIcon(QIcon(":/images/search.png"));
	option_but->setIconSize(QSize(20,20));
	option_but->setMenu(makeMenu());
	option_but->setPopupMode(QToolButton::InstantPopup);
	option_but->setToolTip("Параметры поиска.");
	editor->setFocus();

	h_layout->addWidget(editor);
    h_layout->addWidget(option_but);
	h_layout->setSpacing(0);
	h_layout->setMargin(0);

    connect(timer,	SIGNAL(timeout()),	SLOT(renewSearchList()));
    connect(editor, SIGNAL(textEdited(QString)), timer, SLOT(start()));
	connect(editor, SIGNAL(returnPressed()), this, SLOT(agreeWithOutList()));
    connect(popup,	SIGNAL(clicked(QModelIndex)),this,SLOT(doneCompletion()));
	connect(this,	SIGNAL(FocusToSearch()), this, SLOT(SetFocusToSearch()));	
}


SearchBox::~SearchBox()
{
	delete search_model;
	delete sfp_model;
}
QMenu* SearchBox::makeMenu()
{
	try
	{
		//Trace T("SearchBox::makeMenu");
		QMenu* menu = new QMenu(this);
		reg_act = new QAction("С учетом регистра", menu);
		reg_act->setCheckable(true);
		full_act = new QAction("Слово целиком", menu);
		full_act->setCheckable(true);
		start_act = new QAction("С начала строки", menu);
		start_act->setCheckable(true);
		menu->addAction(reg_act);
		menu->addAction(full_act);
		menu->addAction(start_act);
		connect(menu, SIGNAL(triggered(QAction*)), timer, SLOT(start()));
		return menu;
	}
	CATCH_EXCEPTION("SearchBox::makeMenu()");
	return 0;
}

bool SearchBox::eventFilter(QObject *obj, QEvent *ev)
{
	try
	{
		//Trace T("SearchBox::eventFilter");
		if (obj == editor)
			{
				if (ev->type() == QEvent::MouseButtonPress)
					{
					if (static_cast<QMouseEvent*>(ev)->button() == Qt::LeftButton)
						{
							ActivateKeyboardLayout((HKL)MAKELANGID(LANG_RUSSIAN, SUBLANG_DEFAULT), KLF_SETFORPROCESS);
							return true;
						}
					}
			}
		if (obj != popup)
			return false;
		if (ev->type() == QEvent::MouseButtonPress) {
			popup->hide();
			editor->setFocus();
			return true;
		}
		if (ev->type() == QEvent::KeyPress) {
			bool consumed = false;
			int key = static_cast<QKeyEvent*>(ev)->key();
			switch (key) {
			case Qt::Key_Enter:
			case Qt::Key_Return:
				doneCompletion();
				consumed = true;

			case Qt::Key_Escape:

				//editor->setFocus();
				popup->hide();
				consumed = true;
			case Qt::Key_Down:
			case Qt::Key_Up:
			case Qt::Key_Home:
			case Qt::Key_End:
			case Qt::Key_PageUp:
			case Qt::Key_PageDown:
				break;

			default:
				editor->setFocus();
				editor->event(ev);
				popup->hide();
				break;
			}
			return consumed;
		}

	}
	CATCH_EXCEPTION("SearchBox::eventFilter()");
    return false;
}

void SearchBox::doneCompletion()
{
	try
	{
		//Trace T("SearchBox::doneCompletion");
		popup->hide();
		editor->setFocus();
		editor->setText(popup->currentIndex().data().toString());
		emit finishSearch(editor->text());
	}
	CATCH_EXCEPTION("SearchBox::doneCompletion()");
}

void SearchBox::agreeWithOutList()
{
	try
	{
		//Trace T("SearchBox::agreeWithOutList");
		renewSearchList();
		int rows = popup->model()->rowCount();
		switch(rows)
		{
			case 0 :
			{
				popup->hide();
				editor->clear();
				editor->setFocus();
			}
			break;
			case 1 :
			{
				popup->setCurrentIndex(sfp_model->index(0,0));
				doneCompletion();
			}
			break;
			default :
				renewSearchList();
			break;
		}
	}
	CATCH_EXCEPTION("SearchBox::agreeWithOutList()");
}

void SearchBox::SetFocusToSearch()
{
	try
	{
		//Trace T("SearchBox::SetFocusToSearch");
		editor->setFocus();	
		editor->selectAll();
		ActivateKeyboardLayout((HKL)MAKELANGID(LANG_RUSSIAN, SUBLANG_DEFAULT), KLF_SETFORPROCESS);
	}
	CATCH_EXCEPTION("SearchBox::SetFocusToSearch()");
}

void SearchBox::renewSearchList()
{
	try
	{
		//Trace T("SearchBox::renewSearchList");
		QString str = editor->text();

		full_act->isChecked() ? str = "^"+str+"$" : str +=".*";
		start_act->isChecked() ? str ="^"+str : 0 ;
		reg_act->isChecked() ? 0 : str = str;
		sfp_model->setFilterRegExp(str);
		sfp_model->setFilterCaseSensitivity(Qt::CaseInsensitive);
		popup->adjustSize();
		popup->setUpdatesEnabled(true);

		int h = popup->sizeHintForRow(0) * qMin(7, sfp_model->rowCount()) + 3;
		popup->resize(editor->width(), h);

		popup->move(editor->mapToGlobal(QPoint(0, editor->height())));
		popup->setFocus();
		popup->show();
	}
	CATCH_EXCEPTION("SearchBox::renewSearchList()");
}
void SearchBox::setListData(const QStringList &processes)
{
    try
	{
		//Trace T("SearchBox::setListData");
		search_model->clear();
		foreach(QString line,processes)
		{
			QStandardItem* std_item = new QStandardItem(line);
			std_item->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
			search_model->appendRow(std_item);
		}
		sfp_model->sort(0);
	}
	CATCH_EXCEPTION("SearchBox::setListData()");
}

FindReplaceWidget::FindReplaceWidget(QWidget *parent)
    : QDialog(parent)
{
    QLabel* searchLabel = new QLabel(tr("Образец:"));
    searchLineEdit = new QLineEdit;
	searchLineEdit->setFixedWidth(130);
    searchLabel->setBuddy(searchLineEdit);

    QLabel* replaceLabel = new QLabel(tr("Заменить на:"));
    replaceLineEdit = new QLineEdit;
	replaceLineEdit->setFixedWidth(130);
    replaceLabel->setBuddy(replaceLineEdit);


    searchButton = new QPushButton(tr("Поиск"));
	searchButton->setShortcut(QKeySequence("F3"));
	searchButton->setAutoDefault(true);

    replaceButton = new QPushButton(tr("Заменить"));

	replaceAllButton = new QPushButton(tr("Заменить все"));

    moreButton = new QPushButton("+");
    moreButton->setCheckable(true);

    moreButton->setAutoDefault(false);
    moreButton->setFixedWidth(20);

    QDialogButtonBox* buttonBox = new QDialogButtonBox(Qt::Vertical);
    buttonBox->addButton(searchButton, QDialogButtonBox::ActionRole);
    buttonBox->addButton(replaceButton, QDialogButtonBox::ActionRole);
    buttonBox->addButton(replaceAllButton, QDialogButtonBox::ActionRole);
	

    QGroupBox* extension = new QGroupBox("Параметры поиска");

	regExpCheckBox = new QCheckBox(tr("Регулярное выражение"));
    //caseCheckBox = new QCheckBox(tr("С у&четом регистра"));
	//caseCheckBox->setCheckState(Qt::Checked);
    wholeWordsCheckBox = new QCheckBox(tr("Слово целиком"));
	fromStartCheckBox = new QCheckBox(tr("Поиск сначала"));
	forwardCheckBox = new QCheckBox(tr("Искать назад"));

    connect(moreButton, SIGNAL(toggled(bool)), extension, SLOT(setVisible(bool)));
    connect(moreButton, SIGNAL(toggled(bool)),this, SLOT(changeMoreButtonText(bool)));

    QVBoxLayout *extensionLayout = new QVBoxLayout;
    extensionLayout->setMargin(0);
	extensionLayout->addWidget(regExpCheckBox);
    //extensionLayout->addWidget(caseCheckBox);
    extensionLayout->addWidget(wholeWordsCheckBox);
	extensionLayout->addWidget(fromStartCheckBox);
	extensionLayout->addWidget(forwardCheckBox);

    extension->setLayout(extensionLayout);

    QHBoxLayout *topLeftLayout = new QHBoxLayout;
    topLeftLayout->addWidget(searchLabel);
	topLeftLayout->addWidget(searchLineEdit,0,Qt::AlignRight);

    QHBoxLayout *middleLeftLayout = new QHBoxLayout;
    middleLeftLayout->addWidget(replaceLabel);
    middleLeftLayout->addWidget(replaceLineEdit,0,Qt::AlignRight);


    QVBoxLayout *leftLayout = new QVBoxLayout;
    leftLayout->addLayout(topLeftLayout);
    leftLayout->addLayout(middleLeftLayout);
    leftLayout->addWidget(moreButton);
    leftLayout->addStretch(1);

    QGridLayout *mainLayout = new QGridLayout;
    mainLayout->setSizeConstraint(QLayout::SetFixedSize);
    mainLayout->addLayout(leftLayout, 0, 0);
    mainLayout->addWidget(buttonBox, 0, 1);
    mainLayout->addWidget(extension, 1, 0, 1, 2);
    setLayout(mainLayout);

    setWindowTitle(tr("Поиск и замена"));
	setFont(instruments::mainFont());
    extension->hide();

	connect(wholeWordsCheckBox, SIGNAL(clicked(bool)), this, SLOT(updateFlags()));
	connect(fromStartCheckBox,	SIGNAL(clicked(bool)), this, SLOT(updateFlags()));
	connect(regExpCheckBox,		SIGNAL(clicked(bool)), this, SLOT(updateFlags()));
	connect(forwardCheckBox,	SIGNAL(clicked(bool)), this, SLOT(updateFlags()));
	
	searchButton->setDefault(true);
	updateFlags();
}

QString FindReplaceWidget::getSearchText() 
{
	try
	{
		return searchLineEdit->text();
	}
	CATCH_EXCEPTION("FindReplaceWidget::getSearchText()");
	return "";
}

void FindReplaceWidget::updateFlags()
{
	try
	{
		flags = (regExpCheckBox->isChecked() ? FR_REGEXP : 0)	|
				(wholeWordsCheckBox->isChecked() ? FR_WW : 0)	|
				(forwardCheckBox->isChecked() ? 0 : FR_FORWARD) |
				(fromStartCheckBox->isChecked() ? FR_FROMSTART : 0);
		
		emit flagsChanged(flags);
	}
	CATCH_EXCEPTION("FindReplaceWidget::updateFlags()");
}