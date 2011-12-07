#include "searchwindow.h"
#include "../common_functions/instruments.h"///Only for setFont!

MyLineEdit::MyLineEdit(QWidget *parent)
 : QLineEdit(parent)
{}

MyLineEdit::~MyLineEdit()
{}

void MyLineEdit::mousePressEvent(QMouseEvent * e)
{
	QLineEdit::mousePressEvent(e);
	instruments::setKeyBoardLanguage("rus");
}

SearchBox::SearchBox(QWidget *parent): QWidget(parent)
{
    QHBoxLayout* h_layout = new QHBoxLayout(this);
	
    editor = new MyLineEdit();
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
	popup->setFont(instruments::firstFont());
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

    connect(timer, SIGNAL(timeout()), SLOT(renewSearchList()));
    connect(editor, SIGNAL(textEdited(QString)), timer, SLOT(start()));
    connect(popup, SIGNAL(clicked(QModelIndex)),this,SLOT(doneCompletion()));
}
QMenu* SearchBox::makeMenu()
{
	QMenu* menu = new QMenu();
	reg_act = new QAction("С учетом регистра",menu);
	reg_act->setCheckable(true);
	full_act = new QAction("Слово целиком",menu);
	full_act->setCheckable(true);
	start_act = new QAction("С начала строки",menu);
	start_act->setCheckable(true);
	menu->addAction(reg_act);
	menu->addAction(full_act);
	menu->addAction(start_act);
	connect(menu,SIGNAL(triggered(QAction*)),timer,SLOT(start()));
	return menu;
}

bool SearchBox::eventFilter(QObject *obj, QEvent *ev)
{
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

            editor->setFocus();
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

    return false;
}

void SearchBox::doneCompletion()
{
    popup->hide();
    editor->setFocus();
    editor->setText(popup->currentIndex().data().toString());
    emit finishSearch(editor->text());
}

void SearchBox::renewSearchList()
{
    QString str = editor->text();

	full_act->isChecked() ? str = "^"+str+"$" : str +=".*";
	start_act->isChecked() ? str ="^"+str : 0 ;
	reg_act->isChecked() ? 0 : str = str.toUpper();
    sfp_model->setFilterRegExp(str);
    popup->adjustSize();
    popup->setUpdatesEnabled(true);

    int h = popup->sizeHintForRow(0) * qMin(7, sfp_model->rowCount()) + 3;
	popup->resize(editor->width(), h);

    popup->move(editor->mapToGlobal(QPoint(0, editor->height())));
    popup->setFocus();

    popup->show();
}
void SearchBox::setListData(const QStringList &processes)
{
    search_model->clear();
    foreach(QString line,processes)
    {
        QStandardItem* std_item = new QStandardItem(line);
        std_item->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
        search_model->appendRow(std_item);
    }
    sfp_model->sort(0);
}

