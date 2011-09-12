#include "searchwindow.h"
#include "../common_functions/instruments.h"///Only for setFont!

SearchBox::SearchBox(QLineEdit *parent): QWidget(parent)
{
    QHBoxLayout* h_layout = new QHBoxLayout(this);
    QTextCodec::setCodecForCStrings(QTextCodec::codecForName("CP1251"));
    searchOptions = new QWidget;
    searchOptions->setFixedSize(200,100);
    searchOptions->setWindowTitle("Параметры поиска");
    searchOptions->setWindowFlags(Qt::WindowCloseButtonHint);
	searchOptions->setFont(instruments::firstFont());
    QVBoxLayout* v_layout = new QVBoxLayout(searchOptions);
    chb_reg = new QCheckBox("С учетом регистра");
    chb_full = new QCheckBox("Слово целиком");
    chb_start = new QCheckBox("С начала строки");

    v_layout->addWidget(chb_reg);
    v_layout->addWidget(chb_full);
    v_layout->addWidget(chb_start);

    editor = new QLineEdit(this);
    adjustSize();
    resize(400, height());
	editor->setMinimumWidth(250);
    editor->setFocus();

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


    timer = new QTimer(this);
    timer->setSingleShot(true);
    timer->setInterval(500);
    option_but = new QPushButton();
	option_but->setIcon(QIcon(":/images/find.png"));

    h_layout->addWidget(editor);
    h_layout->addWidget(option_but);
    connect(timer, SIGNAL(timeout()), SLOT(renewSearchList()));
    connect(editor, SIGNAL(textEdited(QString)), timer, SLOT(start()));
    connect(popup, SIGNAL(itemClicked(QTreeWidgetItem*,int)),SLOT(doneCompletion()));
    connect(chb_reg, SIGNAL(stateChanged(int)),timer,SLOT(start()));
    connect(chb_full, SIGNAL(stateChanged(int)),timer,SLOT(start()));
    connect(chb_start, SIGNAL(stateChanged(int)),timer,SLOT(start()));
    connect(option_but,SIGNAL(clicked()),this,SLOT(showOptions()));
}
void SearchBox::showOptions()
{
    timer->start();
    searchOptions->move(option_but->mapToGlobal(QPoint(0, option_but->height())));
    searchOptions->show();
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

    if(Qt::Checked == chb_full->checkState())
        str = "^"+str+"$";
    else
        str +=".*";
    if(Qt::Checked == chb_start->checkState())
        str ="^"+str;
    if(Qt::Unchecked == chb_reg->checkState())
		str = str.toUpper();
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

