#pragma once

#include <QtGui>
#include <QDialog>
#include "../common_functions/instruments.h"
#include "../logs/logs_model.h"

/**
 *!\class ModuleDevice
 *	\brief 
 */
class ModuleDevice
{
public:
	/**
	*	\brief Конструктор класса ModuleDevice
	*/
	ModuleDevice(){}
	///имя устройства
	QString dev_name;
	///полный список устройств, требуемых для работы модуля
	QStringList wanted_list;
	///текущий список устройств, требуемых для работы модуля
	QStringList still_wanted_list;
};
typedef QHash<QString, ModuleDevice> DEVICE_LIST;
class ModuleT
{
public:
	ModuleT(){}
	///список устройств данного модуля
	DEVICE_LIST device_list;
	///признак необходмости выбора варианта использования
	bool instr;
	///полный список вариантов использования
	QStringList ini_dep_list;
	///текущий список вариантов использования
	QStringList dep_list;
	///сохраненный список вариантов использования
	QStringList tmp_dep_list;
	///соответствие имен устройств выбранным вариантам
	QHash<QString, QString> assigned_modules;
	///сохраненное соответствие имен устройств выбранным вариантам
	QHash<QString, QString> tmp_assigned_modules;
};

template <class T>
/**
* \class testOptionsDlg_ui
* \brief Графическая часть диалога настройки списка тестируеых устройств
*/
class testOptionsDlg_ui
{
public:
	/**
	*	\brief Конструктор класса testOptionsDlg_ui
	*	\param host - родительский объект
	*/
	testOptionsDlg_ui(T* host) : host_widget(host){};
	~testOptionsDlg_ui(){};
	/**
	 *	\brief Настройка графического интерфейса
	 *
	 *	Создаются все графические элементы управления. Производится настройка размеров и поведения.
	 */
	void setUpDialog()
	{
		host_widget->setWindowTitle("Список тестов МКПА");
		host_widget->setFixedSize(722, 435);
		host_widget->setFont(instruments::mainFont());
		tests_tree = new QTreeWidget(host_widget);
		tests_tree->setColumnCount(2);
		tests_tree->header()->hide();
		tests_tree->setColumnWidth(0, 380);
		tests_tree->setWindowTitle("Модули доступные для тестирования");
		tests_tree->setFixedSize(700, 370);
		tests_tree->setFont(instruments::mainFont());

		acceptButton = new QPushButton("Подтвердить", host_widget);
		checkButton = new QPushButton("Выбрать все", host_widget);
		uncheckButton = new QPushButton("Очистить все", host_widget);
		cancelButton = new QPushButton("Сброс", host_widget);

		acceptButton->setFont(instruments::mainFont());
		checkButton->setFont(instruments::mainFont());
		uncheckButton->setFont(instruments::mainFont());
		cancelButton->setFont(instruments::mainFont());

		h_layout = new QHBoxLayout;
		h_layout->addWidget(acceptButton);
		h_layout->addWidget(checkButton);
		h_layout->addWidget(uncheckButton);
		h_layout->addWidget(cancelButton);

		v_layout = new QVBoxLayout(host_widget);
		v_layout->addWidget(tests_tree);
		v_layout->addLayout(h_layout);
		
		QObject::connect(acceptButton, SIGNAL(clicked( bool)), host_widget, SLOT(SaveModules()));
		QObject::connect(acceptButton, SIGNAL(clicked( bool)), host_widget, SLOT(saveDependanceEtalons()));

		QObject::connect(tests_tree, SIGNAL(itemChanged( QTreeWidgetItem*, int)), host_widget, SLOT(checkItem( QTreeWidgetItem*, int)));
	}

	/**
	 *	\brief Непосредственное построение дерева модулей
	 *
	 *	Дерево модулей строится на основе задаваемого списка v_list
	 *	\param v_list - список доступных модулей и устройств МКПА
	 *	\param full - флаг полного обновления списка
	 */
	void makeTree(const QVariantList& v_list, bool full)
	{
		try
		{
			/* Структура v_list:
			 * [ИМЯ МОДУЛЯ,[ИМЯ УСТРОЙСТВА, ИМЯ УСТРОЙСТВА,...],...[ИМЯ МОДУЛЯ,[ИМЯ УСТРОЙСТВА, ИМЯ УСТРОЙСТВА,...]
			 */
			tests_tree->clear();
			items.clear();

			for (int i = 0; i < v_list.count(); ++i)
			{
				QVariantList& m_list = v_list.at(i).toList();
				QVariantList& devices_list = m_list.at(1).toList();
				if(devices_list.isEmpty())
					continue;
				ModuleT tmp_module;
				if (full)
				{
					ModuleT t_module;
				
					for (int j = 0; j < devices_list.count(); ++j)
					{
						ModuleDevice tmp_device;
						QVariantList& tmp_list = devices_list.at(j).toList();
						tmp_device.dev_name = tmp_list.at(0).toString();
						tmp_device.wanted_list = tmp_list.at(1).toStringList();//полный список устройств, требуемых для работы модуля
						tmp_device.still_wanted_list = tmp_list.at(1).toStringList();//текущий список устройств, требуемых для работы модуля
						t_module.device_list[tmp_list.at(0).toString()] = tmp_device;
					}
					t_module.dep_list = m_list.at(2).toStringList();
					t_module.ini_dep_list = m_list.at(2).toStringList();
					t_module.instr = (t_module.dep_list.count() == 0);//признак необходимости выбора вариантов использования
					tmp_module = t_module;
					host_widget->modules_list[m_list.at(0).toString()] = tmp_module;
				}
				else
					tmp_module = host_widget->modules_list[m_list.at(0).toString()];

				if(full || !tmp_module.instr)
				{
					QTreeWidgetItem* tree_item = new QTreeWidgetItem;
					if(full)
					{
						tree_item->setFlags(tree_item->flags()|Qt::ItemIsUserCheckable|Qt::ItemIsTristate);
						tree_item->setCheckState(0,Qt::Checked);
					}

					tree_item->setText(0, m_list.at(0).toString());
					tree_item->setToolTip(0, tree_item->text(0));
					int active_items = tmp_module.device_list.count();
					for(DEVICE_LIST::iterator dev_itr = tmp_module.device_list.begin(); dev_itr!=tmp_module.device_list.end(); dev_itr++)
					{
						bool inactive_flag = !dev_itr.value().still_wanted_list.isEmpty();
						QTreeWidgetItem* item_child = new QTreeWidgetItem(tree_item);
						if(!tmp_module.instr)
						{
							item_child->setFlags(item_child->flags()|Qt::ItemIsEditable);
							item_child->setText(1, "Не задано");
						}
						if(full)
						{
							item_child->setFlags(item_child->flags() | Qt::ItemIsUserCheckable|Qt::ItemIsTristate);
							item_child->setDisabled(inactive_flag);
							item_child->setCheckState(0, inactive_flag ? Qt::Unchecked : Qt::Checked);
						}
						if(inactive_flag)
						{
							--active_items;
							item_child->setToolTip(0, QString("Требуется ") + dev_itr.value().still_wanted_list.join(", "));
						}
						else
							item_child->setToolTip(0, dev_itr.key());

						item_child->setText(0, dev_itr.key());
						/*if(!inactive_flag)
							host_widget->cur_opt_modules[m_list.at(0).toString()].append(dev_itr.key());*/
					}
					if(!active_items)
						tree_item->setDisabled(true);
					items.append(tree_item);
				}
			}
			tests_tree->insertTopLevelItems(0,items);
			tests_tree->expandAll();
		}
		CATCH_EXCEPTION("testOptionsDlg_ui::makeTree()");
	}
public:
	///Дерево для отображения списка модулей
	QTreeWidget* tests_tree;
	///Общий шаблон размещения элементов
	QVBoxLayout* v_layout;
	///Шаблон размещения управляющих кнопок
	QHBoxLayout* h_layout;
	///Кнопка подтверждения
	QPushButton* acceptButton;
	///Кнопка "Очистить все"
	QPushButton* uncheckButton;
	///Кнопка "Выбрать все"
	QPushButton* checkButton;
	///Кнопка "Сброс"
	QPushButton* cancelButton;
	///Список элементов дерева
	QList<QTreeWidgetItem *> items;
private:
	///Родительский объект
	T* host_widget;

};

