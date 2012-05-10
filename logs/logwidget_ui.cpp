#include "logwidget_ui.h"
#include <QTextStream>
#include "../common_functions/instruments.h"
#include "../delegates/time_edit_delegate.h"

LogView::LogView(const ClientOptions* options, QWidget *_parent): QListView(_parent), op(options), pausing(false)
{
	installEventFilter(this);
	setFont(instruments::firstFont());
	setWordWrap(true);
	setToolTip("Окно сообщений.");
	setMinimumSize(400,100);
	proxyModel = new MSortFilterProxyModel();
	proxyModel->setDynamicSortFilter(true);
	proxyModel->setFilterKeyColumn(0);
	proxyModel->setSourceModel(&LOGSMODEL::Instance());

	setModel(proxyModel);
	scrollTimer = new QTimer();
	scrollTimer->setInterval(options->get(ClientOptions::SYS_SCROLL_DEL).toInt());
	connect(scrollTimer, SIGNAL(timeout()),	this, SLOT(scrollToBottom()));
	scrollTimer->start();
}

void LogView::mouseDoubleClickEvent( QMouseEvent * ev) 
{
	if(ev->button() == Qt::MouseButton::LeftButton)
		scrollTimer->stop();
	QListView::mouseDoubleClickEvent(ev);
}
void LogView::mousePressEvent(QMouseEvent * ev)
{
	if(ev->button() == Qt::MouseButton::LeftButton)
		scrollTimer->start();
	QListView::mousePressEvent(ev);
}

void LogView::keyPressEvent(QKeyEvent * ev)
{
	if((ev->key() == Qt::Key_Down) || (ev->key() == Qt::Key_Up))
		scrollTimer->stop();
	QListView::keyPressEvent(ev);
}
void LogView::focusOutEvent(QFocusEvent * ev)
{
	if(!pausing)
		scrollTimer->start();
	QListView::focusOutEvent(ev);
}

void LogView::wheelEvent(QWheelEvent * ev)
{
	scrollTimer->stop();
	QListView::wheelEvent(ev);
}
//WINDOW А НЕ WIDGET!!!!!!!!!!!!!!!
LogWindow::LogWindow(LogView* _logview,QWidget* _parent): QGroupBox(_parent), logview(_logview), op(_logview->op)
{
	setToolTip("Панель управления списком сообщений.");

	QVBoxLayout* v_layout = new QVBoxLayout(this);
	pause_btn = new QPushButton(QIcon(":images/log_pause.png"),"");
	pause_btn->setIconSize(QSize(40,40));
	pause_btn->setToolTip("Отключить автоматическую прокрутку сообщений");
	save_btn = new QPushButton(QIcon(":images/log_save.png"),"");
	save_btn->setIconSize(QSize(40,40));
	clear_btn = new QPushButton(QIcon(":images/log_clear.png"),"");
	clear_btn->setIconSize(QSize(40,40));
	clear_btn->setToolTip("Очистить окно сообщений");
	tb = new QTabBar();
	tb->setToolTip("Смена режима вывода сообщений.");
	tb->addTab("Журнал");
	tb->addTab("Протокол");
	tb->setCurrentIndex(1);
	QGroupBox* grb = new QGroupBox();

	QHBoxLayout* h_layout2 = new QHBoxLayout(grb);

	QVBoxLayout* v_layout2 = new QVBoxLayout;

	v_layout2->addWidget(pause_btn);
	v_layout2->addWidget(save_btn);
	v_layout2->addWidget(clear_btn);
	v_layout2->addItem(new QSpacerItem(1,20,QSizePolicy::Minimum,QSizePolicy::Expanding));

	h_layout2->addWidget(logview);
	h_layout2->addLayout(v_layout2);
	
	v_layout->addWidget(tb,0,Qt::AlignLeft);
	v_layout->addWidget(grb);
	v_layout->setSpacing(0);
	connect(pause_btn,SIGNAL(clicked()),this,SLOT(changePauseMode()));
	connect(tb,SIGNAL(currentChanged(int)),this,SLOT(changeProtocolType(int)));
	connect(&LOGSMODEL::Instance(),SIGNAL(typeChanged(int)), tb, SLOT(setCurrentIndex(int)));
	connect(save_btn,SIGNAL(clicked()),this,SLOT(saveLogs()));
	connect(clear_btn,SIGNAL(clicked()),&LOGSMODEL::Instance(),SLOT(clearLogs()));
	updateHotKeys();
}
void LogWindow::changeProtocolType(int index)
{	
	if(index != LOGSMODEL::Instance().getProtocolType())
		LOGSMODEL::Instance().setProtocolType(index);
	save_btn->setToolTip("Сохранить "+tb->tabText(index).toLower());
}
void LogWindow::updateHotKeys()
{
	pause_btn->setShortcut(op->get(ClientOptions::HK_PLAY_PAUSE).toString());
}

void LogWindow::changePauseMode()
{
	logview->playPause();
	LOGSMODEL::Instance().setPause(logview->isPaused());
	if(logview->isPaused())
	{	
		logview->scrollTimer->stop();
		pause_btn->setIcon(QIcon(":images/log_play.png"));
		pause_btn->setToolTip("Включить отображение новых сообщений.");
	}
	else
	{
		logview->scrollTimer->start();
		pause_btn->setIcon(QIcon(":images/log_pause.png"));
		pause_btn->setToolTip("Отключить отображение новых сообщений.");
	}
}

//функция сохранения протокола
void LogWindow::saveLogs()
{
	QString str = QString("Сохранение %1").arg((LOGSMODEL::Instance().getProtocolType() == Logs_Model::PROTOCOLS)? "протокола" : "журнала");
	QString cur_path = op->getPath(ClientOptions::CUR_PROT_PATH);
	QString fileName = QFileDialog::getSaveFileName(this, str, cur_path,"Текстовые файлы (*.txt);;Все(*.*)");
	if(fileName.isEmpty())
		fileName = cur_path;
	op->setPath(ClientOptions::CUR_PROT_PATH,QFileInfo(fileName).absoluteDir().path());
	QFile _file(fileName);
	_file.open(QIODevice::WriteOnly);
	QTextStream in(&_file);
	in.setCodec("UTF-8");
	QAbstractItemModel* model = logview->model();
	for (int i = 0; i< model->rowCount(); ++i)
		in << model->data(model->index(i,0)).toString() << endl;
	_file.close();
	connect(logview, SIGNAL(viewportEntered()), this, SLOT(stopAutoScroll()));
}

Log_Widget::Log_Widget(QWidget *_parent,QListView *_logsList): QGroupBox(_logsList),
																chn_filter_settings(QCoreApplication::applicationDirPath()+"/chosen_filters.ini",QSettings::IniFormat)
{
	LogView* logsList = static_cast<LogView*>(_logsList);

	connect(this,SIGNAL(addFilter(QString,bool)),logsList->model(),SLOT(addFilter(QString,bool)));
	connect(this,SIGNAL(removeFilter(QString)),logsList->model(),SLOT(removeFilter(QString)));
	connect(this,SIGNAL(addFilterToSettings(QString,bool)),logsList->model(),SLOT(addFilterToSettings(QString,bool)));
	connect(this,SIGNAL(removeFilterFromSettings(QString)),logsList->model(),SLOT(removeFilterFromSettings(QString)));

	setTitle("Фильтрация сообщений");

	QVBoxLayout* v_layout = new QVBoxLayout(this);

	filter_tree = new QTreeWidget(this);
    filter_tree->setFont(instruments::firstFont());
    filter_tree->setHeaderHidden(true);
	filter_tree->setExpandsOnDoubleClick(false);
	filter_tree->setToolTip("Список фильтров. При двойном нажатии на элемент списка\nвыпадает меню с дополнительной настройкой фильтра.");

	combo = new QComboBox();
	combo->addItem(QIcon(":images/include.jpeg"),"Включая");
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
	
	makeFilterTree();

	connect(filter_tree, SIGNAL(itemChanged(QTreeWidgetItem*, int)),this,SLOT(filter_tree_itemChanged(QTreeWidgetItem*, int)));
	connect(filter_tree, SIGNAL(itemDoubleClicked(QTreeWidgetItem*, int)),this,SLOT(filter_tree_item_dblClicked()));
	connect(filter_edit, SIGNAL(textChanged(QString)),this,SLOT(addUserFilter(QString)));
	connect(addfilter_btn,SIGNAL(clicked()),this,SLOT(addfilter_btn_clicked()));
	connect(removefilter_btn,SIGNAL(clicked()),this,SLOT(removefilter_btn_clicked()));
	connect(_parent,SIGNAL(updateTree()),this,SLOT(updateFilters()));
	connect(combo,SIGNAL(currentIndexChanged(int)),this,SLOT(updateUserFilter(int)));
}

void Log_Widget::filter_tree_itemChanged(QTreeWidgetItem * item, int column)
{
	QString tmp_str = item->text(column);
	if(item->checkState(0) == Qt::Unchecked)
		emit removeFilterFromSettings(tmp_str);
	else
	{
		if(item->data(0, Qt::UserRole).isNull())
			item->setData(0, Qt::UserRole, true);
		emit addFilterToSettings(tmp_str,item->data(0,Qt::UserRole).toBool());
	}
} 

//Функция поиска элемента в дереве фильтров
QTreeWidgetItem* Log_Widget::findItem(QTreeWidgetItem* item, QString text)
{
	if(item->text(0) == text)
		return item;
	if(item->childCount() > 0)
	{
		for(int i = 0; i < item->childCount(); ++i)
		{
			QTreeWidgetItem* tmp_item = findItem(item->child(i),text);
			if(!tmp_item->text(0).isEmpty())
				return tmp_item;
		}
	}

	QTreeWidgetItem* empty_item = new QTreeWidgetItem;
	return empty_item;
}

//Рекурсивная функция создания "ветки" дерева фильтров, по строке из настроек
void Log_Widget::makelistbranch(QTreeWidgetItem* parent, QStringList str_list, QVariantList status_list)
{
	QString tmp_str = str_list.takeFirst();
	bool state = status_list.takeFirst().toBool();
	QTreeWidgetItem* tmp_item = findItem(parent,tmp_str);
	if(tmp_item->text(0).isEmpty())
		tmp_item = makeFilterTreeBranch(parent,tmp_str,state);
	if(str_list.count())
		makelistbranch(tmp_item,str_list,status_list);
}

//Функция создания "листа" на "ветке" дерева фильтров
QTreeWidgetItem* Log_Widget::makeFilterTreeBranch(QTreeWidgetItem* parent,QString text,bool state)
{
	QTreeWidgetItem* item = findItem(rootItem,text);
	if(item->text(0).isEmpty())
	{
		item = new QTreeWidgetItem;
		item->setFlags(item->flags()|Qt::ItemIsUserCheckable|Qt::ItemIsTristate);
		instruments::setFilterItemIcon(item,state);
		if(chn_filter_settings.contains(text))
		{
			item->setCheckState(0,Qt::Checked);
			expandeFilterTree(parent);
			emit addFilterToSettings(text,state);
		}
		else
			item->setCheckState(0,Qt::Unchecked);
		item->setText(0, text);
		parent->addChild(item);
	}
	return item;
}

//Функция создания дерева фильтров
void Log_Widget::makeFilterTree()
{
	rootItem = new QTreeWidgetItem(filter_tree->invisibleRootItem());
	rootItem->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
	rootItem->setText(0, "Фильтры");

	QStringList str_list = LOGSMODEL::Instance().getFilterSettings().allKeys();
	
	for(int i=0;i<str_list.count();i++)
	{	
		QStringList internal_keys = str_list.at(i).split("/");
		QVariantList keys_values = LOGSMODEL::Instance().getFilterSettings().value(str_list.at(i)).toList();
		if(internal_keys.count()!=keys_values.count())
		{
			QMessageBox::critical(0,"Ошибка файла фильтров:\"filter_settings.ini\"","Фильтр "+str_list.at(i)+" содержит неправильный формат данных и будет удален!");
			LOGSMODEL::Instance().removeFilterFromSettings(str_list.at(i));
		}
		else
			makelistbranch(rootItem,internal_keys,keys_values);
	}

}

//Функция добавления фильтра
void Log_Widget::addUserFilter(QString text)
{	
	bool state = (combo->currentIndex() == 0);
	if(!previousText.isEmpty())
	{
		QTreeWidgetItem* item = findItem(rootItem,previousText);
		if(!item->text(0).isEmpty())
			emit addFilter(previousText,item->data(0,Qt::UserRole).toBool());
		else
			emit removeFilter(previousText);
	}
	previousText = text;
	if(!text.isEmpty())
		emit addFilter(text,state);
}


void Log_Widget::addfilter_btn_clicked()
{
	QTreeWidgetItem* item = rootItem;
	QStringList internal_keys;
	QString text = filter_edit->text();
	if(text.isEmpty())
		return;
	if(filter_tree->currentIndex() != QModelIndex())
		item = filter_tree->currentItem();	
	QTreeWidgetItem* new_item = findItem(rootItem,text);
	if(new_item->text(0).isEmpty())
	{
		new_item = new QTreeWidgetItem;
		new_item->setText(0,text);
		new_item->setFlags(new_item->flags()|Qt::ItemIsUserCheckable|Qt::ItemIsTristate);
		new_item->setCheckState(0,Qt::Checked);
		instruments::setFilterItemIcon(new_item,(combo->currentIndex()==0));
		item->addChild(new_item);
	}
	expandeFilterTree(item);
	saveFilters();
}

void Log_Widget::saveFilters()
{
	QVariantMap filtersPath;
	chn_filter_settings.clear();
	makeFiltersForSettings(rootItem, "", filtersPath, QVariantList());
	LOGSMODEL::Instance().setFilterSettings(filtersPath);
	chn_filter_settings.sync();
}

void Log_Widget::expandeFilterTree(QTreeWidgetItem* item)
{
	item->setExpanded(true);

	if(item == rootItem)
		return;

	QTreeWidgetItem* parent = item->parent();
	expandeFilterTree(parent);
}
void Log_Widget::removeFilterWithChildren(QTreeWidgetItem* parentItem)
{
	for(int i = 0; i < parentItem->childCount(); ++i)
		removeFilterWithChildren(parentItem->child(i));
	emit removeFilter(parentItem->text(0));
}
void Log_Widget::removefilter_btn_clicked()
{
	QModelIndex cur_index = filter_tree->currentIndex();
	
	if(filter_tree->currentItem()== rootItem)
		return;
	if(cur_index != QModelIndex())
	{
		removeFilterWithChildren(filter_tree->currentItem());
		filter_tree->model()->removeRow(cur_index.row(),cur_index.parent());
	}
	saveFilters();
}

void Log_Widget::makeFiltersForSettings(QTreeWidgetItem* item,QString path,QVariantMap& filtersPath,QVariantList statusList)
{
	if(!path.isEmpty())
	{
		statusList.push_back(item->data(0,Qt::UserRole));
		if(!item->childCount())
		{
			filtersPath.insert(path,statusList);
			if(item->checkState(0) == Qt::Checked)
				chn_filter_settings.setValue(item->text(0), true);
		}
		else
			path+="/";
	}
	for(int i = 0; i < item->childCount(); ++i)
		makeFiltersForSettings(item->child(i),path+item->child(i)->text(0),filtersPath,statusList);	
	if(statusList.count()>0)
		statusList.removeLast();
}
QString Log_Widget::makeFilterPath(QTreeWidgetItem* item,QVariantList& statusList)
{
	QString path;
	(item->parent()!=rootItem) ? path = makeFilterPath(item->parent(),statusList)+"/"+item->text(0): path = item->text(0);
	statusList.push_back(item->data(0,Qt::UserRole));
	return path;
}
void Log_Widget::updateFilters()
{
	filter_tree->clear();
	makeFilterTree();
}

void Log_Widget::filter_tree_item_dblClicked()
{
	if(filter_tree->currentItem() == rootItem)
		return;
	QMenu* menu = new QMenu();
	QAction* inc_act = new QAction(QIcon(":images/include.jpeg"),"Включая",menu);
	QAction* exc_act = new QAction(QIcon(":images/exclude.png"),"Исключая",menu);
	connect(inc_act, SIGNAL(triggered(bool)), this, SLOT(includeItem()));
	connect(exc_act, SIGNAL(triggered(bool)), this, SLOT(excludeItem()));
	menu->addAction(inc_act);
	menu->addAction(exc_act);
	menu->move(QCursor::pos());
	menu->show();
}

void Log_Widget::includeItem()
{
	filter_tree->currentItem()->setIcon(0,QIcon(":images/include.jpeg"));
	filter_tree->currentItem()->setData(0,Qt::UserRole,true);
	QVariantList statusList;
	QString key = makeFilterPath(filter_tree->currentItem(),statusList);
	LOGSMODEL::Instance().setFilterValueToSettings(key,statusList);
}
void Log_Widget::excludeItem()
{
	filter_tree->currentItem()->setIcon(0,QIcon(":images/exclude.png"));
	filter_tree->currentItem()->setData(0,Qt::UserRole,false);
	QVariantList statusList;
	QString key = makeFilterPath(filter_tree->currentItem(),statusList);
	LOGSMODEL::Instance().setFilterValueToSettings(key,statusList);
}
void Log_Widget::updateUserFilter(int index)
{
	QString text = filter_edit->text();
	if(!text.isEmpty())
		emit addFilter(text, (index == 0));
}