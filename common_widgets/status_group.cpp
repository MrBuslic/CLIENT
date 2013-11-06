#include "Status_Group.h"
#include "../MKPA_state.h"
#include "../common_functions/instruments.h"
#include "../additional_thread/itc_object.h"

MyToastMsg::MyToastMsg(QWidget* parent):QWidget(parent)
{	
	setWindowFlags(Qt::ToolTip);
	QGroupBox* grb = new QGroupBox(this);
	QHBoxLayout* h_layout = new QHBoxLayout(this);
	QHBoxLayout* h_layout2 = new QHBoxLayout(grb);
	QFont font;
    font.setPointSize(13);
    font.setBold(true);
    font.setFamily(QString::fromUtf8("Arial"));
	label = new QLabel();
	label->setFont(font);
	setWindowOpacity(1);
	updateTimer = new QTimer();
	connect(updateTimer, SIGNAL(timeout()), this, SLOT(updateOpacity()));
	h_layout->addWidget(grb);
	h_layout->setMargin(0);
	h_layout2->addWidget(label);
	setAttribute(Qt::WA_DeleteOnClose);
}
void MyToastMsg::startShow(QString device, QString state)
{
	try
	{
		Trace T(QString("MyToastMsg::startShow").arg(device).arg(state).toStdString());
		opacity = 1.0;
		label->setText("Устройство: "+device+"\nCостояние: "+state);

		int x = QApplication::desktop()->width()/2 - label->width()/2;
		move(QPoint(x, 0));
		show();
		updateTimer->start(50);
	}
	CATCH_EXCEPTION("MyToastMsg::startShow()");
}
void MyToastMsg::updateOpacity()
{
	try
	{
		Trace T("MyToastMsg::updateOpacity");
		opacity -= float(0.025);
		if(opacity <= 0)
		{
			updateTimer->stop();
			close();
		}
		else
			setWindowOpacity(opacity);
	}
	CATCH_EXCEPTION("MyToastMsg::startShow()");
}

Status_Group::Status_Group(QWidget *_parent) : QGroupBox(_parent)
{
	setTitle("Статус");
	setFixedHeight(280);
	tree = new QTreeView(this);
	tree->header()->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
    tree->header()->setResizeMode(QHeaderView::ResizeToContents);
    tree->header()->setStretchLastSection(false); 
    tree->header()->hide();
	tree->setTextElideMode(Qt::ElideNone);
	tree->setToolTip("Древовидная схема состояний устройств МКПА");
	tree->setFont(instruments::mainFont());

	
	QVBoxLayout *verticalLayout = new QVBoxLayout(this);
    verticalLayout->setContentsMargins(11, 11, 11, 11);
	verticalLayout->addWidget(tree);
    //verticalLayout->addItem(new QSpacerItem(20, 40, QSizePolicy::Minimum, QSizePolicy::Expanding));

    test_btn = new QPushButton("Протестировать МКПА",this);
	test_btn->setToolTip("Запуск диалогового окна тестирования устройств МКПА.");
    verticalLayout->addWidget(test_btn);

	reconfig_btn = new QPushButton("Реконфигурация МКПА",this);
	test_btn->setToolTip("Запуск диалогового окна реконфигурации устройств МКПА.");
    verticalLayout->addWidget(reconfig_btn);
}

void Status_Group::setDefaultModel(QAbstractItemModel* model)
{
	try
	{
		Trace T("Status_Group::setDefaultModel");
		tree->setModel(model);
		tree->expandAll();
		tree->resizeColumnToContents(1);
	}
	CATCH_EXCEPTION("Status_Group::setDefaultModel()");
}
void Status_Group::expandAll()
{
	try
	{
		Trace T("Status_Group::expandAll");
		tree->expandAll();
	}
	CATCH_EXCEPTION("Status_Group::expandAll()");
}

void Status_Group::updateTreeColumnSize()
{
	try
	{
		Trace T("Status_Group::updateTreeColumnSize");
		tree->expandAll();
		tree->resizeColumnToContents(1);
	}
	CATCH_EXCEPTION("Status_Group::updateTreeColumnSize()");
}

