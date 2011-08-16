#pragma once

#include <QtGui>
#include <QDialog>
#include "../common_functions/instruments.h"

template <class T>
class testOptionsDlg_ui
{
public:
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
		host_widget->setFixedSize(500,435);
		host_widget->setFont(instruments::firstFont());
		tests_tree = new QTreeWidget(host_widget);
		tests_tree->setColumnCount(1);
		tests_tree->header()->hide();
		tests_tree->setColumnWidth(0,480);
		tests_tree->setWindowTitle("Модули доступные для тестирования");
		tests_tree->setFixedSize(500,370);
		tests_tree->setFont(instruments::firstFont());

		acceptButton = new QPushButton("Подтвердить",host_widget);
		checkButton = new QPushButton("Выбрать все",host_widget);
		uncheckButton = new QPushButton("Отменить все",host_widget);

		h_layout = new QHBoxLayout;
		h_layout->addWidget(acceptButton);
		h_layout->addWidget(checkButton);
		h_layout->addWidget(uncheckButton);

		v_layout = new QVBoxLayout(host_widget);
		v_layout->addWidget(tests_tree);
		v_layout->addLayout(h_layout);
		
		QObject::connect(acceptButton, SIGNAL(clicked( bool)), host_widget, SLOT(accept()));

		QObject::connect(tests_tree, SIGNAL(itemChanged( QTreeWidgetItem*, int)), host_widget, SLOT(checkItem( QTreeWidgetItem*, int)));
	}

	/**
	 *	\brief Непосредственное построение дерева модулей
	 *
	 *	Дерево модулей строится на основе задаваемого списка v_list
	 *	\param v_list - список доступных модулей и устройств МКПА
	 */
	void makeTree(const QVariantList& v_list)
	{
		/* Структура v_list:
		 * [ИМЯ МОДУЛЯ,[ИМЯ УСТРОЙСТВА, ИМЯ УСТРОЙСТВА,...],...[ИМЯ МОДУЛЯ,[ИМЯ УСТРОЙСТВА, ИМЯ УСТРОЙСТВА,...]
		 */
		tests_tree->clear();
		for (int i = 0; i < v_list.count(); ++i)
		{
			QVariantList& m_list = v_list.at(i).toList();
			if(m_list.isEmpty())
			 continue;

			QTreeWidgetItem* tree_item = new QTreeWidgetItem;
			tree_item->setFlags(tree_item->flags()|Qt::ItemIsUserCheckable|Qt::ItemIsTristate);
			tree_item->setCheckState(0,Qt::Checked);

			tree_item->setText(0, m_list.at(0).toString());

			QVariantList& devices_list = m_list.at(1).toList();

			host_widget->cur_modules[m_list.at(0).toString()] = QStringList();

			if(devices_list.isEmpty())
			 continue;

			for(int j = 0; j < devices_list.count(); j++)
			{
				QTreeWidgetItem* item_child = new QTreeWidgetItem(tree_item);
				item_child->setFlags(item_child->flags()|Qt::ItemIsUserCheckable|Qt::ItemIsTristate);
				item_child->setCheckState(0,Qt::Checked);

				item_child->setText(0, devices_list.at(j).toString());
				host_widget->cur_modules[m_list.at(0).toString()].append(devices_list.at(j).toString());
			}

			items.append(tree_item);
		}
		tests_tree->insertTopLevelItems(0,items);
		if(items.count()==0)
		{
			QTreeWidgetItem* tmp_item = new QTreeWidgetItem(tests_tree->invisibleRootItem());
			tmp_item->setText(0,"Нет доступного обрудования!");
		}
	}
public:
	QTreeWidget* tests_tree;
	QVBoxLayout* v_layout;
	QHBoxLayout* h_layout;
	QPushButton* acceptButton;
	QPushButton* uncheckButton;
	QPushButton* checkButton;
	QList<QTreeWidgetItem *> items;
private:
	T* host_widget;

};
