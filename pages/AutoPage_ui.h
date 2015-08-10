#pragma once

#include <QtCore>
#include <QtGui>
#include "../tmp/modcompar.h"
#include "../logs/logs_model.h"
#include "../logs/ProtocolDialog.h"
#include "../additional_thread/itc_object.h"
#include "../logs/logwidget_ui.h"
#include "../delegates/time_edit_delegate.h"
#include "../common_widgets/rowDDTableView.h"
#include "../client_options.h"

class MyBtn : public QPushButton
{
	Q_OBJECT
public:
	MyBtn(QString text, int role, QWidget* parent = 0) : QPushButton(parent), my_role(role)
	{
		setText(text);
	}
	int getRole()
	{
		return my_role;
	}
protected:
	void keyPressEvent(QKeyEvent* ev)
	{
		if((ev->key() == Qt::Key_Return) || (ev->key() == Qt::Key_Enter))
			emit btn_clicked(my_role);
		return QPushButton::keyPressEvent(ev);
	}
	void mousePressEvent(QMouseEvent* ev)
	{
		emit btn_clicked(my_role);
		return QPushButton::mousePressEvent(ev);
	}
private:
	int my_role;
signals :
	void btn_clicked(int role);
};

class ChooseDialog : public QDialog
{
	Q_OBJECT
public:
	ChooseDialog(QWidget* parent = 0) : QDialog(parent), time_off(false)
	{
		setWindowTitle("Выберите значение");
		setLayout(&v_lay);
		v_lay.addWidget(&text_lab, 0, Qt::AlignHCenter);
		setWindowFlags(Qt::SubWindow);

		connect(&update_timer, SIGNAL(timeout()), this, SLOT(updateWaitTime()));
	}
	QVariantList getCheckStates()
	{
		QVariantList cb_states;
		foreach(const QCheckBox* cb, findChildren<QCheckBox *>())
			cb_states.push_back((cb->checkState() == Qt::Checked) ? 1 : 0);

		return cb_states;
	}
	int start(QString text, QStringList vals, int wait_time, QVariantList checkbox_states = QVariantList())
	{
		
		time_off = false;
		foreach(QHBoxLayout* row_lay, lay_rows_list)
			v_lay.removeItem(row_lay);

		v_lay.removeWidget(&wait_lab);

		text_lab.setText(text);
		lay_rows_list.clear();

		QHBoxLayout* first_row_lay = new QHBoxLayout;
		lay_rows_list.push_back(first_row_lay);
		v_lay.addLayout(first_row_lay);
		static QRegExp tmp_rx("^\".*\"$"), lab_rx("^(\\l|\\n\\l).*$"), n_rx("^\n.*$"), cb_rx("^(\\f|\\n\\f).*$");

		for(QStringList::const_iterator begin(vals.begin()), itr(begin), end(vals.end()); itr != end; ++itr)
		{
			
			QString val = *itr;
			if(tmp_rx.exactMatch(val))
			{
				val.chop(1);
				val.remove(0, 1);
			}

			bool is_label = lab_rx.exactMatch(val);
			bool is_checkbox = cb_rx.exactMatch(val);

			if(is_label)
				val.remove('\l');

			else if(is_checkbox)
				val.remove('\f');

			if(n_rx.exactMatch(val))
			{
				val.remove(0, 1);
				QHBoxLayout* new_row_lay = new QHBoxLayout;
				new_row_lay->setSpacing(10);
				lay_rows_list.push_back(new_row_lay);
				v_lay.addLayout(new_row_lay);
					
			}
			
			if(is_label)
				lay_rows_list.last()->addWidget(new QLabel(val), 0, Qt::AlignHCenter);
			else 
			{
				if(is_checkbox)
				{
					QCheckBox* cb = new QCheckBox(val);
					if(!checkbox_states.isEmpty())
						cb->setCheckState(checkbox_states.takeFirst().toInt() ? Qt::Checked : Qt::Unchecked);

					lay_rows_list.last()->addWidget(cb, 0, Qt::AlignLeft);
				}
				else
				{
					MyBtn* btn = new MyBtn(val, itr - begin, this);
					connect(btn, SIGNAL(btn_clicked(int)), this, SLOT(btn_clicked(int)));
					lay_rows_list.last()->addWidget(btn);
				}
			}
		}
		if(wait_time > 0)
		{
			cur_wait_time = wait_time;
			timer.start(wait_time * 1000);

			connect(&timer, SIGNAL(timeout()), this, SLOT(timeout()));
			v_lay.addWidget(&wait_lab, 0, Qt::AlignHCenter);
			updateWaitTime();
		}
		update();
		update_timer.start(1000);
		exec();
		update_timer.stop();
		timer.stop();
		disconnect(&timer, SIGNAL(timeout()), this, SLOT(timeout()));
		return (time_off) ?  -1 : ret_btn;
	}
private:
	QTimer update_timer;
	bool time_off;
	QTimer timer;
	QVBoxLayout v_lay;
	QList<QHBoxLayout*> lay_rows_list;
	QLabel text_lab;
	QLabel wait_lab;
	int ret_btn;
	int cur_wait_time;
public slots:
	void updateWaitTime()
	{
		wait_lab.setText(QString("Осталось %1 сек.").arg(--cur_wait_time));
	}
	void btn_clicked(int ind)
	{
		timer.stop();
		ret_btn = ind;
		accept();
	}
	void timeout()
	{
		timer.stop();
		time_off = true;
		accept();
	}
};

//ИОК - программа \"Информационное обеспечение контроля (испытаний) БКУПИ\"
/**
 *!\class InDialog
 *	\brief Диалоговое окно для ввода данных с проверкой вводимого значения
 */
class InDialog : public QDialog
{
	Q_OBJECT
public:
	/**
	*	\brief Конструктор класса InDialog
	*	\param parent - родительский графический объект
	*/
	InDialog(QWidget* parent = 0);
	/**
	*	\brief Закрытие окна ввода и передача введенных данных в процесс
	*/
	void finish();
private:
	///Настройка палитры поля ввода
	QPalette pal;
	///Кнопа подтверждения введенных данных
	QPushButton* confirm_btn;
	///Поле ввода данных
	QLineEdit* value_field;
	///Имя переменной(параметра)
	QString name;
	///Строка ограничения допустимых значений для переменной(параметра),задается в виде мини программы понятной МИИПу
	QString reg_limit;
	///Блок отображения описания
	QLabel* discr_lab;
protected:
	/**
	*	\brief Обработка события клавиш
	*	\param ev - событие
	*/
	void keyPressEvent(QKeyEvent * ev);
public slots:
	/**
	*	\brief Отображение ввода переменной окна
	*	\param text - описание
	*	\param _name - имя переменной
	*	\param _reg_limit - алгоритм проверки валидности введенной перменной
	*/
	void start(QString text, QString _name, QString _reg_limit);
	/**
	*	\brief Проверка данных введенным пользователем
	*/
	void checkValue();
	/**
	*	\brief Изменение цвета текста
	*/
	void returnTextColor();
};

/**
 *!\class AutoPage_ui
 *	\brief Реализация интерфейса пользователя страницы автоматического режима
 */
class AutoPage_ui
{
public:
	/**
	*	\brief Конструктор класса AutoPage_ui
	*	\param host - родительский графический объект
	*/
	AutoPage_ui(QWidget* host);
	///Деструктор класса AutoPage_ui
	~AutoPage_ui();
	/**
	*	\brief Сохранение списка результатов выполнения в файл
	*	Сохраняются после окончания выполнения очереди в файл для отображения при следующей загрузке программы
	*/
	void saveRecentList();
	/**
	*	\brief Смена статуса для пропущенных процессов на "пропущена"
	*	\param row - номер процессовы в очереди
	*/
	void processIsMissed(int row);
	/**
	*	\brief Возвращает список выбранных процессов
	*	\return Список выбранных процессов
	*/
	QList<int> getCheckedRows();
	/**
	*	\brief Разблокирование текущего процесса, если его выполнение еще не началось
	*	\param row - номер строки в таблице очереди
	*/
	void setProcessEnable(int row);
	/**
	*	\brief Сброс статуса процесса
	*	\param row - номер строки в таблице очереди
	*	\param time - первоначальное время задержки исполнения процесса
	*/
	void resetProcessStatus(int row, int time);
	/**
	*	\brief Разблокирование всех элементов таблицы очереди
	*/
	void enableChosenModel();
	/**
	 *	\brief Настройка графического интерфейса
	 *	Создаются все графические элементы управления. Производится настройка размеров и поведения.
	 *	\param options - настройки программы
	 */
	void setUpDialog(const ClientOptions* options);
	 /**
	 *	\brief Функция добавления выделенных в списке ИОК процессов в очередь
	 *	\param force - принудительное добавление(не учитывая активность списка ИОК). По умолчанию отключено.
	 *	\return Список добавленных процессов
	 */
	QStringList addProcessFromTree(bool force = false);
	bool addProcessToQueue(Process* proc, QString filePath = "", int time = 0);
	 /**
	 *	\brief Функция возвращает список полных имен выделенных в списке ИОК процессов 
	 *	\return Список добавленных процессов
	 */
	QStringList selectedProcessesInTree();
	 /**
	 *	\brief Функция удаления процессовы из таблицы очереди
	 *	\param row - номер строки
	 */
	void deleteProcessFromChosenModel(int row);
	 /**
	 *	\brief Функция очистки таблицы очереди
	 */
	void clearChosenModel();
	/**
	 *	\brief Функция возвращает список номеров выделенных строк в таблице очереди
	 *	\return Список номеров выделенных строк в таблице очереди
	 */
	QList<int> getIndexFocusCommandFromChosenModel();
	 /**
	 *	\brief Функция обновления времени задержки
	 *	\param row - номер строки в таблице очереди
	 */
	void updateTime(int row);
	 /**
	 *	\brief Запрет изменения времени задержки процесса во время его исполнения
	 *	\param row - номер строки в таблице очереди
	 */
	void disableProcessTimeDelay(int row);
	/**
	*	\brief 	Создает меню со списком альтернатив.
	*		Альтернативы:
	*		- Повторить выполнение оператора
	*		- Продолжить процесса управления
	*		- Выйти в диалог (переход в диалоговый режим)
	*		- Прекратить контроль (завершение исполнения ИКФ)
	*	\param error - сообщение об ошибке
	*/
	void serverErrorDialogInAutoMode(QString error, int btns);
	/**
	*	\brief Добавление протокола,последнего выполненого процесса, в список ИОК 
	*	\param processPath - полное имя процесса
	*	\param startTime - время начала процесса
	*	\param prot_res - успешность выполнения
	*/
	void addProtocolToTree(const QString& processPath, QString startTime, QString prot_res);
	/**
	*	\brief Возвращает количество строк таблицы очереди процессов
	*	\return Количество строк таблицы
	*/
	int getChosenModelCount()
	{
		return chosen_model->rowCount();
	}
	/**
	*	\brief Возвращает указатель на таблицу очереди
	*	\return Указатель на таблицу очереди
	*/
	QObject* getChosenTableModel()
	{
		return static_cast<QObject*>(chosen_model);
	}
	/**
	*	\brief Возвращает указатель на модель выделения элементов таблицы очереди
	*	\return Указатель на модель выделения элементов таблицы очереди
	*/
	QItemSelectionModel* getChosenSelectionModel()
	{
		return chosen_table->selectionModel();
	}
	/**
	*	\brief Обработка нажатия на элемент списка ИОК
	*	Обновляет список ИОК
	*	\param index - ссылка на индекс в модели средства отображения
	*/
	void tree_item_clicked(const QModelIndex &index);
	/**
	*	\brief Обработка двойного нажатия на элемент списка ИОК
	*	Обновляет список ИОК
	*	\param index - ссылка на индекс в модели средства отображения
	*/
	void tree_item_doubleclicked(const QModelIndex &index);
	/**
	*	\brief Обработка нажатия на элемент списка результатов выполнения
	*	\param index - ссылка на индекс в модели средства отображения
	*/
	void recent_list_item_clicked(const QModelIndex &index);
	/**
	*	\brief Создание списка ИОК
	*/
	void load_logs_auto();
	/**
	 *	\brief Возвращает время задержки до начала исполнения процесса
	 *	\param row - номер строки в таблице очереди
	 *	\return Время задержки процесса до начала исполнения
	 */
	QTime getTimeDelay(int row);
	/**
	 *	\brief Изменение статуса процесса
	 *	\param row - номер строки в таблице очереди
	 *	\param executing - флаг исполнения текущего процесса
	 *	\param time_delay - время задержки исполнения при следующем запуске
	 */
	void changeCommandstatus(int row, QString status, int time_delay);
	/**
	*	\brief Поиск процесса (по пути к файлу ИОК) в списке процессов
	*	\param processPath - путь к файлу ИОК
	*	\return Процесс из списка
	*/
	Process* findProcessByPath(QString processPath);
	///Свойство элемента списка ИОКов - внутренний путь
	enum Roles {InPathRole = Qt::UserRole + 1};
	/*
	*	Свойство элемента дерева ИОКов - тип элемента :
	*	DIR - директория процессов
	*	JSFILE - процесс
	*	LOG - протокол процесса
	*/
	enum DataTypes {DIR = 0, JSFILE, LOG};
	/**
	*	\brief 	Возвращает указатель на диалоговое окно для ввода данных
	*	\return Указатель на диалоговое окно для ввода данных
	*/
	const QWidget* inputDialog()
	{
		return static_cast<QWidget*>(in_dial);
	}
	/**
	*	\brief Закрывает диалоговое окно для ввода данных
	*/
	void closeUserDialogs();
	/**
	*	\brief Создание окна множественного выбора
	*	\param text - текст сообщения
	*	\param vals - список значений
	*/
	int makeChoiceDlg(QString text, QStringList vals, int wait_time = -1, int default_val = 0, QVariantList cb_states = QVariantList());
	/**
	*	\brief Добавление процесса в дерево отображения процессов исполнения
	*	\param name - имя процесса
	*/
	void addProcessToEPTree(QString name);
	/**
	*	\brief Возвращение к продительскому процессу в дереве отображения процессов исполнения
	*/
	void returnToPreviousEP();
	/**
	*	\brief Отобажение(скрытие) дерева отображения процессов исполнения
	*	\param visible - свойство отображения(true - отображается, false - скрыто)
	*/
	void setVisibleEPTree(bool visible);
	/**
	*	\brief Очистка дерева отображения процессов исполнения
	*/
	void clearEPTree();
	void getProcessPathList(QStringList& p_list);
private:
	///Корневой элемент дерева отображения процессов исполнения
	QStandardItem* rootItemEPTree;
	///Текущий элемент дерева отображения процессов исполнения
	QStandardItem* curEPparent;
	///Диалоговое окно множественного выбора
	ChooseDialog* multipleChoceMsg;
	///Диалоговое окно для ввода данных
	InDialog* in_dial;
	///Настройки программы
	const ClientOptions* op;
	///Обновление дерева
	QStandardItem* updateItem;
	///Таблица связи внутреннего пути с именем протокола
	QMultiMap<QString, QString> rli_list;
    ///Модель элементов списка результатов выполнения
	QStandardItemModel* recent_list_model;
	///Модель элементов дерева модулей
    QStandardItemModel* process_tree_model;
	///Модель элементов дерева модулей
    QStandardItemModel* exec_process_tree_model;
	///Модель элементов таблицы очереди процессов
    QStandardItemModel *chosen_model;
	///Модель выделения элементов списка ИОК
	QItemSelectionModel* process_tree_selection_model;
	///Текущий процесс
	Process* current_process;
	///Список процессов
	QVector<std::shared_ptr<Process>> processes;
	///Таблица отображения выбранных процессов
    RowDDTableView *chosen_table;
	///Главное окно
	QWidget* host_widget;
	///Путь к директории с протоколами ИОК
	QString protocolpath;
	///Путь к директории с процессами
	QString processpath;
	/**
	*	\brief Создание протокола
	*	\param parentItem - элемент процесса в списке ИОК
	*	\param text - имя протокола
	*/
	void makeProtocol(QStandardItem* parentItem, QString text);
	/**
	*	\brief Поиск элемента процесса (по внутреннему пути) в списке ИОК
	*	\param internalPath - внутренний путь
	*	\param parentItem - начальный(старший т.к. поиск сверху вниз по дереву) элемент поиска
	*	\return Элемент процесса в списке ИОК
	*/
	QStandardItem* getItemByProcessInternalPath(QStringList internalPath, QStandardItem* parentItem, DataTypes f_type);
	/**
	*	\brief Рекурсивная функция чтения директорий и добавления их процессов в список ИОК вместе с их протоколами
	*	\param path - путь к директории
	*	\param parent - элемента процесса в списке ИОК
	*/
	void readDirWithFiles(QString path, QStandardItem* parent, const QMap<QString, QStringList>& recent_files);
	/**
	*	\brief Создание списка результатов выполнения
	*/
	void load_recent_list();
	/**
	*	\brief Функция создания заголовка таблицы очереди процессов
	*/
    void set_chosen_header();
	///Список результатов выполнения
	QListView* recent_list;
	///Дерево с ИОКами
    QTreeView* process_tree;
	///Дерево отображения процессов исполнения
	QTreeView* exec_process_tree;
	/**
	*	\brief Поиск по имени в дереве отображения процессов исполнения
	*	\param text - имя процесса
	*/
	QStandardItem* findInEPTree(const QString& text);
};	
