#include "proxy.h"
#include "logwidget_ui.h"
#include <QTextStream>
#include "../common_functions/instruments.h"
#include "../delegates/time_edit_delegate.h"
#include "../MKPA_state.h"
#include "../delegates/html_delegate.h"
#include "../additional_thread/itc_object.h"


MyDockWidget::MyDockWidget(QWidget* input_widget, QString title, QWidget* parent) : QDockWidget(title, parent), firstUndock(true), tb(NULL)
{
	setWidget(input_widget);
	setAllowedAreas(Qt::AllDockWidgetAreas);
	setFeatures(QDockWidget::DockWidgetFloatable |QDockWidget::DockWidgetMovable);
	connect(this, SIGNAL(topLevelChanged(bool)), this, SLOT(maximizeHeight()));
	QFont font = instruments::mainFont();
}

LogView::LogView(const ClientOptions* options, LogListModel* model, QWidget *_parent)
	: QListView(_parent), op(options), sourceModel(model), pause(false),  scrolling(true), 
	hide_model(true), tb(NULL)
{
	installEventFilter(this);

	setFont(instruments::journalFont());
	setWordWrap(true);
	setMinimumSize(400, 100);
	setResizeMode(QListView::Adjust);
	setToolTip("Окно сообщений.");

	setModel(sourceModel);
	//setItemDelegate(new HtmlDelegate);

	connect(&updateTimer,  SIGNAL(timeout()), this, SLOT(scrollList()));
	updateTimer.setInterval(250);
	updateTimer.start();
}

LogView::~LogView()
{
	//delete proxyModel;
}

void LogView::setTabBar(QTabBar* tabBar)
{
	try
	{
		//Trace T("LogView::setTabBar");
		tb = tabBar;
	}
	CATCH_EXCEPTION("LogView::setTabBar()")
}

void LogView::topLvlChange(bool toplvl)
{
	try
	{
		if(!tb)
			return;

		if(toplvl)
			QMetaObject::invokeMethod(tb, "currentChanged", Q_ARG(int, tb->currentIndex()));

		else if(tb->count())
		{
			int index_in_tb = 0;
			for(int i = 0, end = tb->count(); i < end; ++i)
			{
				if(windowTitle() == tb->tabText(i))
					index_in_tb = i;
			}
			tb->setCurrentIndex(index_in_tb);
		}
	}
	CATCH_EXCEPTION("LogView::topLvlChange()")
}

void LogView::clearModel()
{
	try
	{
		//Trace T("LogView::clearModel");
		sourceModel->clearLogs();
	}
	CATCH_EXCEPTION("LogView::clearModel()")
}

void LogView::scrollList()
{
	try
	{
		//Trace T("LogView::scrollList");
		if(!pause && !hide_model)
		{
			if(scrolling)
				scrollToBottom();
			
			viewport()->update();
		}
	}
	CATCH_EXCEPTION("LogView::scrollList()")
}

void LogView::mousePressEvent(QMouseEvent * ev)
{
	try
	{
		//Trace T("LogView::mousePressEvent");
		if(!pause && (ev->button() == Qt::LeftButton))
			scrolling = false;
		QListView::mousePressEvent(ev);
	}
	CATCH_EXCEPTION("LogView::mousePressEvent()");
}

void LogView::keyPressEvent(QKeyEvent * ev)
{
	try
	{
		//Trace T("LogView::keyPressEvent");
		if(!pause)
		{
			if((ev->key() == Qt::Key_Down) || (ev->key() == Qt::Key_Up))
				scrolling = false;
			if((ev->modifiers() & Qt::ControlModifier) && (ev->key() == Qt::Key_End))
				scrolling = true;
		}
		QListView::keyPressEvent(ev);
	}
	CATCH_EXCEPTION("LogView::keyPressEvent()");
}

void LogView::focusOutEvent(QFocusEvent * ev)
{
	try
	{
		//Trace T("LogView::focusOutEvent");
		if(!pause)
			scrolling = true;

		QListView::focusOutEvent(ev);
	}
	CATCH_EXCEPTION("LogView::focusOutEvent()");
}

void LogView::wheelEvent(QWheelEvent * ev)
{
	try
	{
		//Trace T("LogView::wheelEvent");
		if(!pause)
			scrolling = false;

		QListView::wheelEvent(ev);
	}
	CATCH_EXCEPTION("LogView::wheelEvent()");
}

void LogView::setPause(bool _pause)
{
	try
	{
		pause = _pause;
		LOGSMODEL::Instance().setPause(pause);
		if(!pause)
			scrolling = true;
	}
	CATCH_EXCEPTION("LogView::setPause()");
}

//функция сохранения протокола
void LogView::saveLogs()
{
	try
	{
		//Trace T("LogView::saveLogs");
		QString cur_path = op->getPath(ClientOptions::CUR_PROT_PATH);
		QString fileName = QFileDialog::getSaveFileName(this, QString("%1. Сохранение сообщений").arg(windowTitle()), cur_path, "Текстовые файлы (*.txt);;Все(*.*)");
		if(fileName.isEmpty())
			fileName = cur_path;
		op->setPath(ClientOptions::CUR_PROT_PATH, QFileInfo(fileName).absoluteDir().path());

		QFile _file(fileName);
		_file.open(QIODevice::WriteOnly);
		QTextStream in(&_file);
		in.setCodec("UTF-8");

		for (int i = 0, end = model()->rowCount(); i < end; ++i)
			in << model()->index(i, 0).data().toString() << "\r\n";

		_file.close();
	}
	CATCH_EXCEPTION("LogWindow::saveLogs()");
}

void LogView::hideLogs(bool hide_logs)
{
	//Trace T("LogView::hideLogs");
	//T << "Start with " << hide_logs << std::endl;
	hide_model = hide_logs;
	sourceModel->hide(hide_logs);
	
	if(!hide_logs)
		sourceModel->resetUpdateTime();
}

//WINDOW А НЕ WIDGET!!!!!!!!!!!!!!!
LogWindow::LogWindow(const ClientOptions* options, QWidget* _parent): 
	QGroupBox(_parent), pause(false), op(options), prev_tb_ind(0), blocked_tab(-1),
	frame_log_msg_num(0)
{
	try
	{
		setToolTip("Панель управления списком сообщений.");
		setAttribute(Qt::WA_DeleteOnClose);

		QVBoxLayout* v_layout = new QVBoxLayout(this);
		pause_btn = new QPushButton(QIcon(":images/log_pause.png"),"");
		pause_btn->setIconSize(QSize(40, 40));
		pause_btn->setToolTip("Отключить автоматическую прокрутку сообщений");
		save_btn = new QPushButton(QIcon(":images/log_save.png"),"");
		save_btn->setIconSize(QSize(40, 40));
		save_btn->setToolTip("Сохранить текущий список сообщений");
		clear_btn = new QPushButton(QIcon(":images/log_clear.png"),"");
		clear_btn->setIconSize(QSize(40, 40));
		clear_btn->setToolTip("Очистить окно сообщений");

		QMainWindow* main = new QMainWindow;
		QWidget* main_widg = new QWidget();
		main->setCentralWidget(main_widg);
		main_widg->hide();

		log_lw = new LogView(options, LOGSMODEL::Instance().getLogsModel());
		log_lw->setWindowTitle("Журнал");
		log_dw = new MyDockWidget(log_lw, log_lw->windowTitle());
		connect(log_dw, SIGNAL(topLevelChanged(bool)), log_lw, SLOT(topLvlChange(bool)));

		prot_lw = new LogView(options, LOGSMODEL::Instance().getProtocolsModel());
		prot_lw->setWindowTitle("Протокол");
		prot_dw = new MyDockWidget(prot_lw, prot_lw->windowTitle());
		connect(prot_dw, SIGNAL(topLevelChanged(bool)), prot_lw, SLOT(topLvlChange(bool)));
	
		device_tree = new QTreeView(this);
		device_tree->header()->setSectionResizeMode(QHeaderView::ResizeToContents);
		device_tree->header()->hide();
		device_tree->setTextElideMode(Qt::ElideNone);
		device_tree->setToolTip("Древовидная схема состояний устройств БКУПИ");
		device_tree->setFont(instruments::mainFont());
		device_tree->setModel(MKPASTATE::Instance().getBKUPIDevicesModel());
		//device_tree->setSortingEnabled(false);
		device_tree->expandAll();

		devices_dw = new MyDockWidget(device_tree);
		devices_dw->setWindowTitle("Абоненты МЦА");

		frame_lw = new LogView(options, LOGSMODEL::Instance().getFrameModel());
		frame_lw->setWindowTitle("Кадровый журнал");
		connect(frame_lw, SIGNAL(topLevelChanged(bool)), frame_lw, SLOT(topLvlChange(bool)));

		frame_dw = new MyDockWidget(frame_lw, frame_lw->windowTitle());

		tabs_names.insert(PROTOCOL, prot_dw->windowTitle());
		tabs_names.insert(LOGS, log_dw->windowTitle());
		tabs_names.insert(DEVICE_STATUS, devices_dw->windowTitle());
		tabs_names.insert(FRAME_INF, frame_dw->windowTitle());

		main->addDockWidget(Qt::BottomDockWidgetArea, log_dw);
		main->addDockWidget(Qt::BottomDockWidgetArea, prot_dw);
		main->addDockWidget(Qt::BottomDockWidgetArea, devices_dw);
		main->addDockWidget(Qt::BottomDockWidgetArea, frame_dw);

		main->tabifyDockWidget(log_dw, prot_dw);
		main->tabifyDockWidget(prot_dw, devices_dw);
		main->tabifyDockWidget(devices_dw, frame_dw);

		QList<QTabBar *> tabList = main->findChildren<QTabBar *>();
		if(!tabList.isEmpty())
		{
			tabBar = tabList.at(0);
			tabBar->setCurrentIndex(0);
			connect(tabBar, SIGNAL(currentChanged(int)), this, SLOT(changeLogsHide(int)));
			log_lw->setTabBar(tabBar);
			prot_lw->setTabBar(tabBar);
			devices_dw->setTabBar(tabBar);
			frame_dw->setTabBar(tabBar);
		}
		else
			throw std::exception("Ошибка создания меню вкладок(журнал, протокол и статус устройств).");

		tabBar->setToolTip("Смена режима вывода сообщений.");

		QHBoxLayout* h_layout = new QHBoxLayout;

		QVBoxLayout* v_layout2 = new QVBoxLayout;

		v_layout2->addWidget(pause_btn);
		v_layout2->addWidget(save_btn);
		v_layout2->addWidget(clear_btn);
		v_layout2->addItem(new QSpacerItem(1,20,QSizePolicy::Minimum,QSizePolicy::Expanding));

		h_layout->addWidget(main);
		h_layout->addLayout(v_layout2);
	
		v_layout->addLayout(h_layout);
		v_layout->setSpacing(0);


		connect(&ITCObject::Instance(), SIGNAL(addFrameLog(QString)), this, SLOT(addFrameLog(QString)));
		connect(pause_btn, SIGNAL(clicked()), this, SLOT(changePauseMode()));
		connect(save_btn,  SIGNAL(clicked()), this, SLOT(save()));
		connect(clear_btn, SIGNAL(clicked()), this, SLOT(clear()));
		connect(device_tree, SIGNAL(collapsed(QModelIndex)), this , SLOT(ItemIsCollapsed(QModelIndex)));
		connect(device_tree, SIGNAL(expanded(QModelIndex)), this , SLOT(ItemIsExpanded(QModelIndex)));
		connect(&MKPASTATE::Instance(), SIGNAL(needExpand(QModelIndex)), device_tree, SLOT(expand(QModelIndex)));
		connect(&LOGSMODEL::Instance(), SIGNAL(changeLogsTabHeader(QString, QString)), this, SLOT(changeTBHeaders(QString, QString)));
		sc_change_log_type = new QShortcut(QKeySequence("Ctrl+Tab"), this, SLOT(changeTab()));
		
		updateHotKeys();
	}
	CATCH_EXCEPTION("LogWindow::LogWindow()");
}

void LogWindow::ItemIsExpanded(const QModelIndex& index)
{
	//Trace T(QString("LogWindow::ItemIsExpanded row %1").arg(index.row()).toStdString());
	device_tree->model()->setData(index, true, Qt::UserRole);
}

void LogWindow::ItemIsCollapsed(const QModelIndex& index)
{
	//Trace T(QString("LogWindow::ItemIsCollapsed row %1").arg(index.row()).toStdString());
	device_tree->model()->setData(index, false, Qt::UserRole);
}

void LogWindow::setShortcutContext(Qt::ShortcutContext context)
{
	try
	{
		//Trace T(QString("LogWindow::setShortcutContext context %1").arg(context).toStdString());
		sc_change_log_type->setContext(context);
	}
	CATCH_EXCEPTION("LogWindow::setShortcutContext()");
}

void LogWindow::makeInteraction(Log_Widget* l_widget)
{
	try
	{
		//Trace T("LogWindow::makeInteraction");
		connect(l_widget, SIGNAL(addFilter(QString, bool)),	   prot_lw->model(),	SLOT(addFilter(QString, bool)));
		connect(l_widget, SIGNAL(removeFilter(QString, bool)), prot_lw->model(),	SLOT(removeFilter(QString, bool)));
		connect(l_widget, SIGNAL(addFilter(QString, bool)),	   log_lw->model(),		SLOT(addFilter(QString, bool)));
		connect(l_widget, SIGNAL(removeFilter(QString, bool)), log_lw->model(),		SLOT(removeFilter(QString, bool)));
		connect(l_widget, SIGNAL(addFilter(QString, bool)),	   frame_lw->model(),	SLOT(addFilter(QString, bool)));
		connect(l_widget, SIGNAL(removeFilter(QString, bool)), frame_lw->model(),	SLOT(removeFilter(QString, bool)));
		
		l_widget->makeFilterTree();
	}
	CATCH_EXCEPTION("LogWindow::makeInteraction()");
}

void LogWindow::save()
{
	try
	{
		//Trace T("LogWindow::save");
		if(log_dw->isTopLevel())
			log_lw->saveLogs();

		if(prot_dw->isTopLevel())
			prot_lw->saveLogs();
		
		if(frame_dw->isTopLevel())
			frame_lw->saveLogs();

		if((tabBar->count() > 0) && !log_dw->isTopLevel() && !prot_dw->isTopLevel() && !frame_dw->isTopLevel())
		{
			switch(tabs_names.key(tabBar->tabText(tabBar->currentIndex())))
			{
				case PROTOCOL : prot_lw->saveLogs(); break;
				case LOGS : log_lw->saveLogs(); break;
				case DEVICE_STATUS : QMessageBox::information(0, "Операция сохранения не требуется", "Состояния устройств сохраняются атоматически."); break;
				case FRAME_INF : frame_lw->saveLogs(); break;
			}
		}
	}
	CATCH_EXCEPTION("LogWindow::save()");
}

void LogWindow::changeLogsHide(int tb_ind)
{
	try
	{
		//Trace T("LogWindow::changeLogsHide");
		//T << "Start with " << tb_ind << std::endl;
		tab_types curtab = tabs_names.key(tabBar->tabText(tb_ind));
		bool need_block_tab = (tabBar->count() == 1);
		switch(curtab)
		{
			case PROTOCOL :
			{
				//T << "protocol " << std::endl;
				prot_lw->hideLogs(false);
				log_lw->hideLogs(!log_dw->isTopLevel());
				frame_lw->hideLogs(!frame_dw->isTopLevel());
				if(need_block_tab)
					prot_dw->setFeatures(QDockWidget::NoDockWidgetFeatures);
			}
			break;
			case LOGS :
			{
				//T << "logs " << std::endl;
				log_lw->hideLogs(false);
				prot_lw->hideLogs(!prot_dw->isTopLevel());
				frame_lw->hideLogs(!frame_dw->isTopLevel());
				if(need_block_tab)
					log_dw->setFeatures(QDockWidget::NoDockWidgetFeatures);
			}
			break;
			case FRAME_INF :
			{
				//T << "logs " << std::endl;
				frame_lw->hideLogs(false);
				prot_lw->hideLogs(!prot_dw->isTopLevel());
				log_lw->hideLogs(!log_lw->isTopLevel());
				if(need_block_tab)
					log_dw->setFeatures(QDockWidget::NoDockWidgetFeatures);
			}
			break;
			case DEVICE_STATUS :
			{
				//T << "device status " << std::endl;
				log_lw->hideLogs(!log_dw->isTopLevel());
				prot_lw->hideLogs(!prot_dw->isTopLevel());
				frame_lw->hideLogs(!frame_dw->isTopLevel());
				if(need_block_tab)
					devices_dw->setFeatures(QDockWidget::NoDockWidgetFeatures);
			}
			break;
		}
		//T << "check tab block" << std::endl;
		if(need_block_tab)
			blocked_tab = curtab; 
		else if(blocked_tab != -1)
		{
			//T << "unblock tab" << std::endl;
			switch(blocked_tab)
			{
				case PROTOCOL      : prot_dw->setFeatures(QDockWidget::DockWidgetFloatable |QDockWidget::DockWidgetMovable);	break;
				case LOGS		   : log_dw->setFeatures(QDockWidget::DockWidgetFloatable |QDockWidget::DockWidgetMovable);		break;
				case DEVICE_STATUS : devices_dw->setFeatures(QDockWidget::DockWidgetFloatable |QDockWidget::DockWidgetMovable); break;
				case FRAME_INF	   : frame_dw->setFeatures(QDockWidget::DockWidgetFloatable |QDockWidget::DockWidgetMovable);	break;
			}
			blocked_tab = -1;
		}
	}
	CATCH_EXCEPTION("LogWindow::changeLogsHide()");
}

void LogWindow::updateTab(bool show_logs)
{
	try
	{
		//Trace T("LogView::updateTab");
		//T << "Start with " << show_logs << std::endl;
		if(show_logs)
		{
			//T << "update hide flags" << std::endl;
			prot_lw->hideLogs(!prot_dw->isTopLevel());
			log_lw->hideLogs(!log_dw->isTopLevel());
			frame_lw->hideLogs(!frame_dw->isTopLevel());

			if(tabBar->count() > 0)
			{
				//T << "set show logs" << std::endl;
				tab_types cur_tab = tabs_names.key(tabBar->tabText(tabBar->currentIndex()));

				if(cur_tab == PROTOCOL)
					return prot_lw->hideLogs(false);

				if(cur_tab == LOGS)
					return log_lw->hideLogs(false);

				if(cur_tab == FRAME_INF)
					return frame_lw->hideLogs(false);
			}
		}
	}
	CATCH_EXCEPTION("LogWindow::updateTab()");
}

void LogWindow::changeTab()
{
	try
	{	
		//Trace T("LogView::changeTab");
		//T << "Start" << std::endl;
		if(tabBar->count() > 1)
		{
			int tb_ind = tabBar->currentIndex();
			/*//T << "cur tab ind " << tb_ind << std::endl;
			switch(tabs_names.key(tabBar->tabText(tb_ind)))
			{
				case PROTOCOL :
				{
					//T << "protocol" << std::endl;
					prot_lw->hideLogs(false);
					log_lw->hideLogs(!log_dw->isTopLevel());
				}
				break;
				case LOGS :
				{
					//T << "logs" << std::endl;
					log_lw->hideLogs(false);
					prot_lw->hideLogs(!prot_dw->isTopLevel());
				}
				break;
				case DEVICE_STATUS :
				{
					//T << "device status" << std::endl;
					log_lw->hideLogs(!log_dw->isTopLevel());
					prot_lw->hideLogs(!prot_dw->isTopLevel());
				}
				break;
			}*/
			//T << "check tb count" << std::endl;
			if((++tb_ind) >= tabBar->count())
				tabBar->setCurrentIndex(0);
			else
				tabBar->setCurrentIndex(tb_ind);
		}
	}
	CATCH_EXCEPTION("LogWindow::changeTab()");
}

void LogWindow::clear()
{
	try
	{
		//Trace T("LogWindow::clear");
		if(prot_dw->isTopLevel())
			prot_lw->clearModel();

		if(log_dw->isTopLevel())
			log_lw->clearModel();

		if(frame_dw->isTopLevel())
			frame_lw->clearModel();

		if(tabBar->count() > 0)
		{
			tab_types cur_tab = tabs_names.key(tabBar->tabText(tabBar->currentIndex()));

			if(cur_tab == PROTOCOL)
				return prot_lw->clearModel();

			if(cur_tab == LOGS)
				return log_lw->clearModel();

			if(cur_tab == FRAME_INF)
				frame_lw->clearModel();
		}
	}
	CATCH_EXCEPTION("LogWindow::clear()");
}


void LogWindow::updateHotKeys()
{
	try
	{
		//Trace T("LogWindow::updateHotKeys");
		sc_change_log_type->setKey(op->get(ClientOptions::HK_CHANGE_LOG_TYPE).toString());
		pause_btn->setShortcut(op->get(ClientOptions::HK_PLAY_PAUSE).toString());
	}
	CATCH_EXCEPTION("LogWindow::updateHotKeys()");
}

void LogWindow::changePauseMode()
{
	try
	{
		//Trace T("LogWindow::changePauseMode");
		pause = !pause;

		if(prot_dw->isTopLevel())
			prot_lw->setPause(pause);

		if(log_dw->isTopLevel())
			log_lw->setPause(pause);

		if(frame_dw->isTopLevel())
			frame_lw->setPause(pause);

		if(tabBar->count() > 0)
		{
			tab_types cur_tab = tabs_names.key(tabBar->tabText(tabBar->currentIndex()));

			if(cur_tab == PROTOCOL)
				prot_lw->setPause(pause);

			else if(cur_tab == LOGS)
				log_lw->setPause(pause);
				
			else if(cur_tab == FRAME_INF)
				frame_lw->setPause(pause);
		}	
		pause_btn->setIcon(QIcon(pause ? ":images/log_play.png" : ":images/log_pause.png"));
		pause_btn->setToolTip(QString(pause ? "Включить " : "Отключить ") + "отображение новых сообщений.");

	}
	CATCH_EXCEPTION("LogWindow::changePauseMode()");
}

void LogWindow::changeTBHeaders(QString j_fname, QString p_fname)
{

	log_dw->setWindowTitle(j_fname.isEmpty() ? "Журнал" : QString("Журнал(Доп. вывод в файл: %1)").arg(j_fname));
	//log_dw->setStyleSheet(QString("QTabBar::tab{max-width : 100px}"));
	prot_dw->setWindowTitle(p_fname.isEmpty() ? "Протокол" : QString("Протокол(Доп. вывод в файл: %1)").arg(p_fname));
	//prot_dw->setStyleSheet(QString("QTabBar::tab{max-width : 100px}"));
}

void LogWindow::addFrameLog(QString msg)
{
	LOGSMODEL::Instance().getFrameModel()->showStr(msg);
	//frame_lw->reset();
}

Log_Widget::Log_Widget(QWidget* parent): QGroupBox(parent)
{
	//Trace T("Log_Widget::Log_Widget");
	setTitle("Фильтрация сообщений");
	setAttribute(Qt::WA_DeleteOnClose);

	QVBoxLayout* v_layout = new QVBoxLayout(this);

	filter_tree = new QTreeWidget(this);
    filter_tree->setFont(instruments::mainFont());
    filter_tree->setHeaderHidden(true);
	filter_tree->setExpandsOnDoubleClick(false);
	filter_tree->setToolTip("Список фильтров. При двойном нажатии на элемент списка\nвыпадает меню с дополнительной настройкой фильтра.");
	filter_tree->setColumnCount(1);
    filter_tree->header()->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
    filter_tree->header()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    filter_tree->header()->setStretchLastSection(false); 

	combo = new QComboBox();
	combo->addItem(QIcon(":images/include.png"),"Включая");
	combo->addItem(QIcon(":images/exclude.png"),"Исключая");
	combo->setToolTip("Меню дополнительной настройки текущего выбранного фильтра.");

	filter_edit = new QLineEdit;
	filter_edit->setFixedWidth(130);
	filter_edit->setToolTip("Поле ввода фильтра.");
	QLabel * filter_lab = new QLabel("Ввод фильтра");
	addfilter_btn = new QPushButton("Добавить фильтр");
	addfilter_btn->setToolTip("Добавление фильтра в список.");
	removefilter_btn = new QPushButton("Удалить фильтр");
	removefilter_btn->setToolTip("Удаление текущего выделенного фильтра вместе с его вложенными фильтрами.");

	QHBoxLayout* h_layout2 = new QHBoxLayout;
	h_layout2->addWidget(filter_edit);
	h_layout2->addWidget(combo);
	
	QHBoxLayout* h_layout3 = new QHBoxLayout;
	h_layout3->addWidget(removefilter_btn);
	h_layout3->addWidget(addfilter_btn);

	v_layout->addWidget(filter_tree);
	v_layout->addWidget(filter_lab);
	v_layout->addLayout(h_layout2);
	v_layout->addLayout(h_layout3);

	connect(&LOGSMODEL::Instance(), SIGNAL(filterChosenChanged(QString, Qt::CheckState)),		   this, SLOT(changeCheckState(QString, Qt::CheckState)));
	connect(&LOGSMODEL::Instance(), SIGNAL(filterStateChanged(QString, bool)),					   this, SLOT(changeFilterState(QString, bool)));
	connect(&LOGSMODEL::Instance(), SIGNAL(makeNewFilter(QString, QString, Qt::CheckState, bool)), this, SLOT(makeNewFilter(QString, QString, Qt::CheckState, bool)));
	connect(&LOGSMODEL::Instance(),	SIGNAL(filterRemoved(QString)),								   this, SLOT(removeFilterItem(QString)));

	connect(filter_tree,	  SIGNAL(itemChanged(QTreeWidgetItem*, int)),		this, SLOT(filter_tree_itemChanged(QTreeWidgetItem*, int)));
	connect(filter_tree,	  SIGNAL(itemDoubleClicked(QTreeWidgetItem*, int)), this, SLOT(filter_tree_item_dblClicked()));
	connect(addfilter_btn,	  SIGNAL(clicked()),								this, SLOT(addfilter_btn_clicked()));
	connect(removefilter_btn, SIGNAL(clicked()),								this, SLOT(removefilter_btn_clicked()));
}

void Log_Widget::filter_tree_itemChanged(QTreeWidgetItem * item, int column)
{
	try
	{
		//Trace T(QString("Log_Widget::filter_tree_itemChanged item %1 column %2").arg(item->text(0)).arg(column).toStdString());
		int check_state = item->checkState(0);
		if(item->data(0, PrevCheckStateRole).toInt() == check_state)
			return;
		item->setData(0, PrevCheckStateRole,check_state);
		QString text = item->text(column);

		if(check_state == Qt::Unchecked)
			LOGSMODEL::Instance().removeChosenFilter(text);
		else
		{
			if(item->data(0, IncludeRole).isNull())
				item->setData(0, IncludeRole, true);

			LOGSMODEL::Instance().addChosenFilter(text);
		}
	}
	CATCH_EXCEPTION("Log_Widget::filter_tree_itemChanged()");
} 

//Функция поиска элемента в дереве фильтров
QTreeWidgetItem* Log_Widget::findItem(QTreeWidgetItem* item, QString text)
{
	try
	{
		//Trace T(QString("Log_Widget::findItem item %1 text %2").arg(item->text(0)).arg(text).toStdString());
		if(!text.isEmpty())
		{
			if(item->text(0) == text)
				return item;

			if(item->childCount() > 0)
			{
				for(int i = 0, end = item->childCount(); i < end; ++i)
				{
					QTreeWidgetItem* tmp_item = findItem(item->child(i),text);
					if(tmp_item != NULL)
						return tmp_item;
				}
			}
		}
	}
	CATCH_EXCEPTION("Log_Widget::findItem()");
	return NULL;
}

//Рекурсивная функция создания "ветки" дерева фильтров, по строке из настроек
void Log_Widget::makelistbranch(QTreeWidgetItem* parent, QStringList str_list, QVariantList status_list)
{
	try
	{
		QString tmp_str = str_list.takeFirst();
		bool state = status_list.takeFirst().toBool();
		QTreeWidgetItem* tmp_item = findItem(parent,tmp_str);
		if(tmp_item == NULL)
			tmp_item = makeFilterTreeBranch(parent,tmp_str,state);

		if(str_list.count())
			makelistbranch(tmp_item,str_list,status_list);
	}
	CATCH_EXCEPTION("Log_Widget::findItem()");
}

//Функция создания "листа" на "ветке" дерева фильтров
QTreeWidgetItem* Log_Widget::makeFilterTreeBranch(QTreeWidgetItem* parent, QString text, bool state)
{
	try
	{
		//Trace T(QString("Log_Widget::makeFilterTreeBranch parent %1 text %2 state %3").arg(parent->text(0)).arg(text).arg(state).toStdString());
		QTreeWidgetItem* item = findItem(rootItem,text);
		if(item == NULL)
		{
			item = new QTreeWidgetItem;
			item->setFlags(item->flags()|Qt::ItemIsUserCheckable|Qt::ItemIsTristate);
			instruments::setFilterItemIcon(item,state);
			QStringList ch_filters = LOGSMODEL::Instance().getFiltersNames(ClientDB::OP_CH_FILTERS);
			if(ch_filters.contains(text))
			{
				item->setCheckState(0,Qt::Checked);
				item->setData(0,PrevCheckStateRole,Qt::Checked);
				expandFilterTree(parent);
				emit addFilter(text,state);
				LOGSMODEL::Instance().addChosenFilter(text);
			}
			else
			{
				item->setCheckState(0,Qt::Unchecked);
				item->setData(0,PrevCheckStateRole,Qt::Unchecked);
			}
			item->setText(0, text);
			parent->addChild(item);
		}
		return item;
	}
	CATCH_EXCEPTION("Log_Widget::makeFilterTreeBranch()");
	return NULL;
}

//Функция создания дерева фильтров
void Log_Widget::makeFilterTree()
{
	try
	{
		//Trace T("Log_Widget::makeFilterTree");
		rootItem = new QTreeWidgetItem(filter_tree->invisibleRootItem());
		rootItem->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
		rootItem->setText(0, "Фильтры");
	
		foreach(QString str, LOGSMODEL::Instance().getFiltersNames(ClientDB::OP_FILTERS))
		{	
			QStringList internal_keys = str.split("/");
			QVariantList keys_values = LOGSMODEL::Instance().getFilterValue(str);
			if(internal_keys.count() != keys_values.count())
			{
				QMessageBox::critical(0,"Ошибка файла фильтров:\"filter_settings.ini\"","Фильтр "+str+" содержит неправильный формат данных и будет удален!");
				LOGSMODEL::Instance().removeFilterFromSettings(str);
			}
			else
				makelistbranch(rootItem, internal_keys, keys_values);
		}
	}
	CATCH_EXCEPTION("Log_Widget::makeFilterTree()");
}

void Log_Widget::addfilter_btn_clicked()
{
	try
	{
		//Trace T("Log_Widget::addfilter_btn_clicked");
		QString text = filter_edit->text();
		if(text.isEmpty())
			return;

		QTreeWidgetItem* item = rootItem;
		if(filter_tree->currentIndex() != QModelIndex())
			item = filter_tree->currentItem();	
		if(findItem(rootItem, text) == NULL)
		{
			QVariantList statusList;
			QString parent_path = makeFilterPath(item, statusList);
			QString path = parent_path.isEmpty() ? text : QString("%1/%2").arg(parent_path).arg(text);
			bool state = !combo->currentIndex();
			statusList.push_back(state);
			QMetaObject::invokeMethod(&LOGSMODEL::Instance(), " makeNewFilter", Qt::DirectConnection, 
										Q_ARG(QString, text),
										Q_ARG(QString, item->text(0)),
										Q_ARG(Qt::CheckState, Qt::Checked),
										Q_ARG(bool, state)
									 );

			LOGSMODEL::Instance().addChosenFilter(text);
			LOGSMODEL::Instance().setFilterValueToSettings(path, statusList);
		}
	}
	CATCH_EXCEPTION("Log_Widget::addfilter_btn_clicked()");
}

void Log_Widget::expandFilterTree(QTreeWidgetItem* item)
{
	try
	{
		//Trace T(QString("Log_Widget::expandFilterTree item %1").arg(item->text(0)).toStdString());
		item->setExpanded(true);

		if(item == rootItem)
			return;

		QTreeWidgetItem* parent = item->parent();
		expandFilterTree(parent);
	}
	CATCH_EXCEPTION("Log_Widget::expandFilterTree()");
}

void Log_Widget::removeFilterWithChildren(QTreeWidgetItem* parentItem, bool removeSettings, bool emit_signal)
{
	try
	{
		for(int i = 0, end = parentItem->childCount(); i < end; ++i)
			removeFilterWithChildren(parentItem->child(i), removeSettings);
		if(removeSettings)
			LOGSMODEL::Instance().removeFilterFromSettings(makeFilterPath(parentItem, QVariantList()));
		
		if(emit_signal)
			emit removeFilter(parentItem->text(0), parentItem->data(0, IncludeRole).toBool());
	}
	CATCH_EXCEPTION("Log_Widget::removeFilterWithChildren()");
}

void Log_Widget::removefilter_btn_clicked()
{
	try
	{
		//Trace T("Log_Widget::removefilter_btn_clicked");
		QModelIndex cur_index = filter_tree->currentIndex();
		QTreeWidgetItem* cur_item = filter_tree->currentItem();
		if(cur_item == rootItem)
			return;
		if(cur_index != QModelIndex())
		{
			removeFilterWithChildren(cur_item, true, true);
			QMetaObject::invokeMethod(&LOGSMODEL::Instance(), "filterRemoved", Qt::DirectConnection, Q_ARG(QString, cur_item->text(0)));
		}
	}
	CATCH_EXCEPTION("Log_Widget::removefilter_btn_clicked()");
}

void Log_Widget::removeFilterItem(QString name)
{
	try
	{
		//Trace T(QString("Log_Widget::removeFilterItem name %1").arg(name).toStdString());
		QTreeWidgetItem* item = findItem(rootItem,name);
		if(item != NULL)
		{
			item->parent()->removeChild(item);
			removeFilterWithChildren(item, false);
		}
	}
	CATCH_EXCEPTION("Log_Widget::removeFilterItem()");
}

QString Log_Widget::makeFilterPath(QTreeWidgetItem* item, QVariantList& statusList)
{
	try
	{
		//Trace T(QString("Log_Widget::makeFilterPath item %1").arg(item->text(0)).toStdString());
		QString path ="";
		if(item != rootItem)
		{
			(item->parent()!=rootItem) ? path = makeFilterPath(item->parent(),statusList)+"/"+item->text(0): path = item->text(0);
			statusList.push_back(item->data(0,IncludeRole));
		}
		return path;
	}
	CATCH_EXCEPTION("Log_Widget::makeFilterPath()");
	return "";
}

void Log_Widget::addFilterWithChildren(QTreeWidgetItem* parentItem)
{
	try
	{
		//Trace T(QString("Log_Widget::addFilterWithChildren parentItem %1").arg(parentItem->text(0)).toStdString());
		for(int i = 0, end = parentItem->childCount(); i < end; ++i)
			addFilterWithChildren(parentItem->child(i));

		emit addFilter(parentItem->text(0), parentItem->data(0,IncludeRole).toBool());
	}
	CATCH_EXCEPTION("Log_Widget::addFilterWithChildren()");
}

void Log_Widget::changeCheckState(QString name, Qt::CheckState check_state)
{
	try
	{
		//Trace T(QString("Log_Widget::changeCheckState name %1 check_state %2").arg(name).arg(check_state).toStdString());
		QTreeWidgetItem* item = findItem(filter_tree->invisibleRootItem(),name);
		if(item != NULL)
		{
			item->setCheckState(0, check_state);
			item->setData(0, PrevCheckStateRole, check_state);
			(check_state == Qt::Checked) ? addFilterWithChildren(item) : removeFilterWithChildren(item, false, true);
		}
	}
	CATCH_EXCEPTION("Log_Widget::changeCheckState()");
}

void Log_Widget::changeFilterState(QString name, bool state)
{
	try
	{
		//Trace T(QString("Log_Widget::changeFilterState name %1 state %2").arg(name).arg(state).toStdString());
		QTreeWidgetItem* item = findItem(filter_tree->invisibleRootItem(),name);
		if(item != NULL)
		{
			instruments::setFilterItemIcon(item, state);
			if(item->checkState(0) == Qt::Checked)
			{
				emit removeFilter(name, !state);
				emit addFilter(name, state);
			}
		}
	}
	CATCH_EXCEPTION("Log_Widget::changeFilterState()");
}

void Log_Widget::makeNewFilter(QString name, QString parent_name, Qt::CheckState check_state, bool state)
{
	try
	{
		QTreeWidgetItem* new_item = new QTreeWidgetItem;
		new_item->setText(0, name);
		new_item->setFlags(new_item->flags()|Qt::ItemIsUserCheckable|Qt::ItemIsTristate);
		QTreeWidgetItem* parentItem = (!parent_name.isEmpty() && parent_name != rootItem->text(0)) ? findItem(rootItem, parent_name) : rootItem;
		parentItem->addChild(new_item);
		instruments::setFilterItemIcon(new_item, state);//порядок действий важен :)
		new_item->setData(0, PrevCheckStateRole, check_state);
		new_item->setCheckState(0, check_state);
		expandFilterTree(parentItem);

	}
	CATCH_EXCEPTION("Log_Widget::makeNewFilter()");
}

void Log_Widget::filter_tree_item_dblClicked()
{
	try
	{
		//Trace T("Log_Widget::filter_tree_item_dblClicked");
		if(filter_tree->currentItem() == rootItem)
			return;

		QMenu* menu = new QMenu();
		QAction* inc_act = new QAction(QIcon(":images/include.png"),"Включая",menu);
		QAction* exc_act = new QAction(QIcon(":images/exclude.png"),"Исключая",menu);
		connect(inc_act, SIGNAL(triggered(bool)), this, SLOT(includeItem()));
		connect(exc_act, SIGNAL(triggered(bool)), this, SLOT(excludeItem()));
		menu->addAction(inc_act);
		menu->addAction(exc_act);
		menu->move(QCursor::pos());
		menu->show();
	}
	CATCH_EXCEPTION("Log_Widget::filter_tree_item_dblClicked()");
}

void Log_Widget::includeItem()
{
	try
	{
		//Trace T("Log_Widget::includeItem");
		filter_tree->currentItem()->setIcon(0, QIcon(":images/include.png"));
		filter_tree->currentItem()->setData(0, IncludeRole, true);
		QVariantList statusList;
		QString key = makeFilterPath(filter_tree->currentItem(), statusList);
		QString cut_name = filter_tree->currentItem()->text(0);
		LOGSMODEL::Instance().setFilterValueToSettings(key, statusList);
		QMetaObject::invokeMethod(&LOGSMODEL::Instance(), "filterStateChanged", Qt::DirectConnection, Q_ARG(QString, cut_name), Q_ARG(bool, true));
	}
	CATCH_EXCEPTION("Log_Widget::includeItem()");
}

void Log_Widget::excludeItem()
{
	try
	{
		//Trace T("Log_Widget::excludeItem");
		filter_tree->currentItem()->setIcon(0, QIcon(":images/exclude.png"));
		filter_tree->currentItem()->setData(0, IncludeRole, false);
		QVariantList statusList;
		QString key = makeFilterPath(filter_tree->currentItem(), statusList);
		QString cut_name = filter_tree->currentItem()->text(0);
		LOGSMODEL::Instance().setFilterValueToSettings(key, statusList);
		QMetaObject::invokeMethod(&LOGSMODEL::Instance(), "filterStateChanged", Qt::DirectConnection, Q_ARG(QString, cut_name), Q_ARG(bool, false));
	}
	CATCH_EXCEPTION("Log_Widget::excludeItem()");
}

