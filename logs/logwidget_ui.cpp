#include "proxy.h"
#include "logwidget_ui.h"
#include <QTextStream>
#include "../common_functions/instruments.h"
#include "../delegates/time_edit_delegate.h"

LogView::LogView(const ClientOptions* options, LogListModel* model, QWidget *_parent)
	: QListView(_parent), op(options), sourceModel(model), pause(false)
{
	installEventFilter(this);
	setFont(instruments::journalFont());
	setWordWrap(true);
	setToolTip("Окно сообщений.");
	setMinimumSize(400, 100);
	setResizeMode(QListView::Adjust);
	proxyModel = new MSortFilterProxyModel();
	proxyModel->setDynamicSortFilter(true);
	proxyModel->setFilterKeyColumn(0);
	proxyModel->setSourceModel(sourceModel);

	setModel(proxyModel);
	scrollTimer = new QTimer();
	scrollTimer->setInterval(options->get(ClientOptions::SYS_SCROLL_DEL).toInt());
	connect(scrollTimer, SIGNAL(timeout()),	this, SLOT(scrollText()));
	connect(model, SIGNAL(layoutChanged()), this, SLOT(updateWaitTimer()));
	scrollTimer->start();
	waitTime.start();
}

void LogView::clearModel()
{
	try
	{
		sourceModel->clearLogs();
	}
	CATCH_EXCEPTION("LogView::clearModel()")
}
void LogView::updateWaitTimer()
{
	waitTime.restart();
}

void LogView::scrollText()
{
	try
	{
		if(!pause && (waitTime.elapsed() < 5000))
			scrollToBottom();
	}
	CATCH_EXCEPTION("LogView::scrollText()")
}

void LogView::mousePressEvent(QMouseEvent * ev)
{
	try
	{
		if(!pause && (ev->button() == Qt::LeftButton))
			scrollTimer->stop();
		QListView::mousePressEvent(ev);
	}
	CATCH_EXCEPTION("LogView::mousePressEvent()");
}

void LogView::keyPressEvent(QKeyEvent * ev)
{
	try
	{
		if(!pause)
		{
			if((ev->key() == Qt::Key_Down) || (ev->key() == Qt::Key_Up))
				scrollTimer->stop();
			if((ev->modifiers() & Qt::ControlModifier) && (ev->key() == Qt::Key_End))
				scrollTimer->start();
		}
		QListView::keyPressEvent(ev);
	}
	CATCH_EXCEPTION("LogView::keyPressEvent()");
}

void LogView::focusOutEvent(QFocusEvent * ev)
{
	try
	{
		if(!pause)
			scrollTimer->start();
		QListView::focusOutEvent(ev);
	}
	CATCH_EXCEPTION("LogView::focusOutEvent()");
}

void LogView::wheelEvent(QWheelEvent * ev)
{
	try
	{
		if(!pause)
			scrollTimer->stop();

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
		(pause) ? scrollTimer->stop() : scrollTimer->start();
	}
	CATCH_EXCEPTION("LogView::setPause()");
}

//функция сохранения протокола
void LogView::saveLogs()
{
	try
	{
		QString cur_path = op->getPath(ClientOptions::CUR_PROT_PATH);
		QString fileName = QFileDialog::getSaveFileName(this, "Сохранение сообщений", cur_path, "Текстовые файлы (*.txt);;Все(*.*)");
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

//WINDOW А НЕ WIDGET!!!!!!!!!!!!!!!
LogWindow::LogWindow(const ClientOptions* options, QWidget* _parent): QGroupBox(_parent), pause(false), op(options)
{
	setToolTip("Панель управления списком сообщений.");
	setAttribute(Qt::WA_DeleteOnClose);

	QVBoxLayout* v_layout = new QVBoxLayout(this);
	pause_btn = new QPushButton(QIcon(":images/log_pause.png"),"");
	pause_btn->setIconSize(QSize(40, 40));
	pause_btn->setToolTip("Отключить автоматическую прокрутку сообщений");
	save_btn = new QPushButton(QIcon(":images/log_save.png"),"");
	save_btn->setIconSize(QSize(40, 40));
	clear_btn = new QPushButton(QIcon(":images/log_clear.png"),"");
	clear_btn->setIconSize(QSize(40, 40));
	clear_btn->setToolTip("Очистить окно сообщений");

	tb = new QTabWidget();
	tb->setFont(instruments::mainFont());
	tb->setToolTip("Смена режима вывода сообщений.");
	tb->addTab(new LogView(options, LOGSMODEL::Instance().getLogsModel()), "Журнал");
	tb->addTab(new LogView(options, LOGSMODEL::Instance().getProtocolsModel()), "Протокол");

	QGroupBox* grb = new QGroupBox();

	QHBoxLayout* h_layout2 = new QHBoxLayout(grb);

	QVBoxLayout* v_layout2 = new QVBoxLayout;

	v_layout2->addWidget(pause_btn);
	v_layout2->addWidget(save_btn);
	v_layout2->addWidget(clear_btn);
	v_layout2->addItem(new QSpacerItem(1,20,QSizePolicy::Minimum,QSizePolicy::Expanding));

	h_layout2->addWidget(tb);
	h_layout2->addLayout(v_layout2);
	
	v_layout->addWidget(grb);
	v_layout->setSpacing(0);

	connect(pause_btn, SIGNAL(clicked()), this, SLOT(changePauseMode()));
	connect(save_btn,  SIGNAL(clicked()), this, SLOT(save()));
	connect(clear_btn, SIGNAL(clicked()), this, SLOT(clear()));
	
	sc_change_log_type = new QShortcut(QKeySequence("Ctrl+Tab"), this, SLOT(changeTab()));
	updateHotKeys();
}

void LogWindow::setShortcutContext(Qt::ShortcutContext context)
{
	sc_change_log_type->setContext(context);
}

void LogWindow::makeInteraction(Log_Widget* l_widget)
{
	try
	{
		for(int i = 0, end = tb->count(); i < end; ++i)
		{
			QAbstractItemModel* model = static_cast<LogView*>(tb->widget(i))->model();
			connect(l_widget, SIGNAL(addFilter(QString, bool)), model, SLOT(addFilter(QString, bool)));
			connect(l_widget, SIGNAL(removeFilter(QString, bool)), model, SLOT(removeFilter(QString, bool)));
		}
		l_widget->makeFilterTree();
	}
	CATCH_EXCEPTION("LogWindow::makeInteraction()");
}


void LogWindow::save()
{
	try
	{
		static_cast<LogView*>(tb->currentWidget())->saveLogs();
	}
	CATCH_EXCEPTION("LogWindow::save()");
}

void LogWindow::changeTab()
{
	try
	{
		tb->setCurrentIndex(!tb->currentIndex());
	}
	CATCH_EXCEPTION("LogWindow::changeTab()");
}

void LogWindow::clear()
{
	try
	{
		static_cast<LogView*>(tb->currentWidget())->clearModel();
	}
	CATCH_EXCEPTION("LogWindow::clear()");
}


void LogWindow::updateHotKeys()
{
	try
	{
		sc_change_log_type->setKey(op->get(ClientOptions::HK_CHANGE_LOG_TYPE).toString());
		pause_btn->setShortcut(op->get(ClientOptions::HK_PLAY_PAUSE).toString());
	}
	CATCH_EXCEPTION("LogWindow::updateHotKeys()");
}

void LogWindow::changePauseMode()
{
	try
	{
		pause = !pause;
		static_cast<LogView*>(tb->currentWidget())->setPause(pause);
		if(pause)
		{	
			pause_btn->setIcon(QIcon(":images/log_play.png"));
			pause_btn->setToolTip("Включить отображение новых сообщений.");
		}
		else
		{
			pause_btn->setIcon(QIcon(":images/log_pause.png"));
			pause_btn->setToolTip("Отключить отображение новых сообщений.");
		}
	}
	CATCH_EXCEPTION("LogWindow::changePauseMode()");
}


Log_Widget::Log_Widget(QWidget* parent): QGroupBox(parent)
{
	setTitle("Фильтрация сообщений");
	setAttribute(Qt::WA_DeleteOnClose);

	QVBoxLayout* v_layout = new QVBoxLayout(this);

	filter_tree = new QTreeWidget(this);
    filter_tree->setFont(instruments::mainFont());
    filter_tree->setHeaderHidden(true);
	filter_tree->setExpandsOnDoubleClick(false);
	filter_tree->setToolTip("Список фильтров. При двойном нажатии на элемент списка\nвыпадает меню с дополнительной настройкой фильтра.");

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

	connect(filter_tree,	  SIGNAL(itemClicked(QTreeWidgetItem*, int)),		this, SLOT(filter_tree_itemChanged(QTreeWidgetItem*, int)));
	connect(filter_tree,	  SIGNAL(itemDoubleClicked(QTreeWidgetItem*, int)), this, SLOT(filter_tree_item_dblClicked()));
	connect(filter_edit,	  SIGNAL(textChanged(QString)),						this, SLOT(addUserFilter(QString)));
	connect(addfilter_btn,	  SIGNAL(clicked()),								this, SLOT(addfilter_btn_clicked()));
	connect(removefilter_btn, SIGNAL(clicked()),								this, SLOT(removefilter_btn_clicked()));
	connect(combo,			  SIGNAL(currentIndexChanged(int)),					this, SLOT(updateUserFilter(int)));
}

void Log_Widget::filter_tree_itemChanged(QTreeWidgetItem * item, int column)
{
	try
	{
		int check_state = item->checkState(0);
		if(item->data(0, PrevCheckStateRole).toInt() == check_state)
			return;
		item->setData(0, PrevCheckStateRole,check_state);
		QString text = item->text(column);

		bool combo_state = (!combo->currentIndex());
		bool item_state = item->data(0, IncludeRole).toBool();

		if(check_state == Qt::Unchecked)
		{
			if((filter_edit->text() != text) || (item_state != combo_state))
				LOGSMODEL::Instance().removeChosenFilter(text);
		}
		else
		{
			if(item->data(0, IncludeRole).isNull())
				item->setData(0, IncludeRole, true);
			{

				if((filter_edit->text() != text) || (item_state != combo_state))
					LOGSMODEL::Instance().addChosenFilter(text);
			}
		}
	}
	CATCH_EXCEPTION("Log_Widget::filter_tree_itemChanged()");
} 

//Функция поиска элемента в дереве фильтров
QTreeWidgetItem* Log_Widget::findItem(QTreeWidgetItem* item, QString text)
{
	try
	{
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
QTreeWidgetItem* Log_Widget::makeFilterTreeBranch(QTreeWidgetItem* parent,QString text,bool state)
{
	try
	{
		QTreeWidgetItem* item = findItem(rootItem,text);
		if(item == NULL)
		{
			item = new QTreeWidgetItem;
			item->setFlags(item->flags()|Qt::ItemIsUserCheckable|Qt::ItemIsTristate);
			instruments::setFilterItemIcon(item,state);
			QStringList ch_filters = LOGSMODEL::Instance().getChosenFiltersNames();
			if(ch_filters.contains(text))
			{
				item->setCheckState(0,Qt::Checked);
				item->setData(0,PrevCheckStateRole,Qt::Checked);
				expandeFilterTree(parent);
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
		rootItem = new QTreeWidgetItem(filter_tree->invisibleRootItem());
		rootItem->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
		rootItem->setText(0, "Фильтры");

		QStringList str_list = LOGSMODEL::Instance().getFiltersNames();
	
		for(int i = 0; i<str_list.count(); ++i)
		{	
			QStringList internal_keys = str_list.at(i).split("/");
			QVariantList keys_values = LOGSMODEL::Instance().getFilterValue(str_list.at(i));
			if(internal_keys.count() != keys_values.count())
			{
				QMessageBox::critical(0,"Ошибка файла фильтров:\"filter_settings.ini\"","Фильтр "+str_list.at(i)+" содержит неправильный формат данных и будет удален!");
				LOGSMODEL::Instance().removeFilterFromSettings(internal_keys.last(),str_list.at(i));
			}
			else
				makelistbranch(rootItem,internal_keys,keys_values);
		}
	}
	CATCH_EXCEPTION("Log_Widget::makeFilterTree()");
}

void Log_Widget::updateUserFilter(int index)
{
	try
	{
		bool state = !index;

		QString text = filter_edit->text();
		QTreeWidgetItem* item = findItem(rootItem, text);
		if(item != NULL)
		{
			bool item_state = item->data(0, IncludeRole).toBool();
			if((item->checkState(0) != Qt::Unchecked))
				return (item_state == state) ? emit removeFilter(text, !state) : emit addFilter(text, state);
		}
		if(!text.isEmpty())
		{
			emit removeFilter(text, !state);
			emit addFilter(text, state);
		}
	}
	CATCH_EXCEPTION("Log_Widget::updateUserFilter()");
}

//Функция добавления фильтра
void Log_Widget::addUserFilter(QString text)
{	
	try
	{
		bool state = (!combo->currentIndex());

		QTreeWidgetItem* prev_item = findItem(rootItem, previousText);
		if(prev_item != NULL)
		{
			bool prev_item_state = prev_item->data(0, IncludeRole).toBool();
			if(prev_item->checkState(0) == Qt::Unchecked)
				emit removeFilter(previousText, state);
			else if (prev_item_state != state)
				emit removeFilter(previousText, state);
		}
		else if(!previousText.isEmpty())
			emit removeFilter(previousText, state);

		QTreeWidgetItem* item = findItem(rootItem, text);
		if(item != NULL)
		{
			bool item_state = item->data(0, IncludeRole).toBool();
			if(item->checkState(0) == Qt::Unchecked)
				emit addFilter(text, state);
			else if (item_state != state)
				emit addFilter(text, state);
		}
		else if(!text.isEmpty())
			emit addFilter(text, state);

		previousText = text;
	}
	CATCH_EXCEPTION("Log_Widget::addUserFilter()");
}

void Log_Widget::addfilter_btn_clicked()
{
	try
	{
		QString text = filter_edit->text();
		filter_edit->clear();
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
																									 Q_ARG(bool, state));
			LOGSMODEL::Instance().addChosenFilter(text);
			LOGSMODEL::Instance().setFilterValueToSettings(text, path, statusList);
		}
	}
	CATCH_EXCEPTION("Log_Widget::addfilter_btn_clicked()");
}

void Log_Widget::expandeFilterTree(QTreeWidgetItem* item)
{
	try
	{
		item->setExpanded(true);

		if(item == rootItem)
			return;

		QTreeWidgetItem* parent = item->parent();
		expandeFilterTree(parent);
	}
	CATCH_EXCEPTION("Log_Widget::expandeFilterTree()");
}

void Log_Widget::removeFilterWithChildren(QTreeWidgetItem* parentItem, bool removeSettings)
{
	try
	{
		for(int i = 0, end = parentItem->childCount(); i < end; ++i)
			removeFilterWithChildren(parentItem->child(i), removeSettings);
		if(removeSettings)
			LOGSMODEL::Instance().removeFilterFromSettings(parentItem->text(0), makeFilterPath(parentItem, QVariantList()));
		emit removeFilter(parentItem->text(0), parentItem->data(0, IncludeRole).toBool());
	}
	CATCH_EXCEPTION("Log_Widget::removeFilterWithChildren()");
}

void Log_Widget::removefilter_btn_clicked()
{
	try
	{
		QModelIndex cur_index = filter_tree->currentIndex();
		QTreeWidgetItem* cur_item = filter_tree->currentItem();
		if(cur_item == rootItem)
			return;
		if(cur_index != QModelIndex())
		{
			removeFilterWithChildren(cur_item);
			QMetaObject::invokeMethod(&LOGSMODEL::Instance(), "filterRemoved", Qt::DirectConnection, Q_ARG(QString, cur_item->text(0)));
		}
	}
	CATCH_EXCEPTION("Log_Widget::removefilter_btn_clicked()");
}

void Log_Widget::removeFilterItem(QString name)
{
	try
	{
		QTreeWidgetItem* item = findItem(rootItem,name);
		if(item != NULL)
		{
			item->parent()->removeChild(item);
			removeFilterWithChildren(item, false);
		}
	}
	CATCH_EXCEPTION("Log_Widget::removeFilterItem()");
}

QString Log_Widget::makeFilterPath(QTreeWidgetItem* item,QVariantList& statusList)
{
	try
	{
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
		QTreeWidgetItem* item = findItem(filter_tree->invisibleRootItem(),name);
		if(item != NULL)
		{
			item->setCheckState(0, check_state);
			item->setData(0, PrevCheckStateRole, check_state);
			(check_state == Qt::Checked) ? addFilterWithChildren(item) : removeFilterWithChildren(item, false);
		}
	}
	CATCH_EXCEPTION("Log_Widget::changeCheckState()");
}

void Log_Widget::changeFilterState(QString name, bool state)
{
	try
	{
		QTreeWidgetItem* item = findItem(filter_tree->invisibleRootItem(),name);
		if(item != NULL)
		{
			instruments::setFilterItemIcon(item, state);
			if(item->checkState(0) == Qt::Checked)
				emit addFilter(name, state);
		}
	}
	CATCH_EXCEPTION("Log_Widget::changeFilterState()");
}

void Log_Widget::makeNewFilter(QString name, QString parent_name, Qt::CheckState check_state, bool state)
{
	try
	{
		QTreeWidgetItem* new_item = new QTreeWidgetItem;
		new_item->setText(0,name);
		new_item->setFlags(new_item->flags()|Qt::ItemIsUserCheckable|Qt::ItemIsTristate);
		new_item->setCheckState(0,check_state);
		new_item->setData(0,PrevCheckStateRole,check_state);
		instruments::setFilterItemIcon(new_item, state);
		QTreeWidgetItem* parentItem = (!parent_name.isEmpty() && parent_name != rootItem->text(0)) ? findItem(rootItem,parent_name) : rootItem;
		parentItem->addChild(new_item);
		expandeFilterTree(parentItem);
		emit addFilter(name, state);
	}
	CATCH_EXCEPTION("Log_Widget::makeNewFilter()");
}

void Log_Widget::filter_tree_item_dblClicked()
{
	try
	{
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
		filter_tree->currentItem()->setIcon(0, QIcon(":images/include.png"));
		filter_tree->currentItem()->setData(0, IncludeRole, true);
		QVariantList statusList;
		QString key = makeFilterPath(filter_tree->currentItem(),statusList);
		LOGSMODEL::Instance().setFilterValueToSettings(filter_tree->currentItem()->text(0), key, statusList);
	}
	CATCH_EXCEPTION("Log_Widget::includeItem()");
}

void Log_Widget::excludeItem()
{
	try
	{
		filter_tree->currentItem()->setIcon(0, QIcon(":images/exclude.png"));
		filter_tree->currentItem()->setData(0, IncludeRole, false);
		QVariantList statusList;
		QString key = makeFilterPath(filter_tree->currentItem(),statusList);
		LOGSMODEL::Instance().setFilterValueToSettings(filter_tree->currentItem()->text(0), key, statusList);
	}
	CATCH_EXCEPTION("Log_Widget::excludeItem()");
}

