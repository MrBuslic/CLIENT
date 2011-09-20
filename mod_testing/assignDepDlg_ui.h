#pragma once

#include <QtGui>
#include <QDialog>
#include "../common_functions/instruments.h"

template <class T>
class assignDepDlg_ui
{
public:
	assignDepDlg_ui(T* host) : host_widget(host){};
	~assignDepDlg_ui(){};
	/**
	 *	\brief Настройка графического интерфейса
	 *
	 *	Создаются все графические элементы управления. Производится настройка размеров и поведения.
	 */
	void setUpDialog()
	{
		
		host_widget->setWindowTitle("Соответствие модулей");
		host_widget->setFixedSize(522,435);
		host_widget->setFont(instruments::firstFont());
		tests_tree = new QTreeWidget(host_widget);
		tests_tree->setColumnCount(2);
		tests_tree->header()->hide();
		tests_tree->setColumnWidth(0,380);
		tests_tree->setWindowTitle("Модули доступные для сопоставления");
		tests_tree->setFixedSize(500,370);
		tests_tree->setFont(instruments::firstFont());

		acceptButton = new QPushButton("Подтвердить",host_widget);
		cancelButton = new QPushButton("Отменить",host_widget);

		h_layout = new QHBoxLayout;
		h_layout->addWidget(acceptButton);
		h_layout->addWidget(cancelButton);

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

			QVariantList& devices_list = m_list.at(1).toList();
			if(devices_list.isEmpty())
			 continue;

			QVariantList& deps_list = m_list.at(2).toList();
			if(deps_list.isEmpty())
			 continue;


			QTreeWidgetItem* tree_item = new QTreeWidgetItem;
			tree_item->setFlags(Qt::ItemIsEnabled);

			tree_item->setText(0, m_list.at(0).toString());

			host_widget->init_list[m_list.at(0).toString()] = QStringList(m_list.at(2).toStringList());
			host_widget->cur_list[m_list.at(0).toString()] = QStringList(m_list.at(2).toStringList());


			for(int j = 0; j < devices_list.count(); j++)
			{
				QTreeWidgetItem* item_child = new QTreeWidgetItem(tree_item);
				item_child->setFlags(Qt::ItemIsEnabled|Qt::ItemIsEditable);

				item_child->setText(0, devices_list.at(j).toString());
				item_child->setText(1, "Не задано");
				host_widget->cur_modules[m_list.at(0).toString()][devices_list.at(j).toString()] = "Не задано";
			}

			items.append(tree_item);
		}
		tests_tree->insertTopLevelItems(0,items);
		if(items.count()==0)
		{
			QTreeWidgetItem* tmp_item = new QTreeWidgetItem(tests_tree->invisibleRootItem());
			tmp_item->setText(0,"Нет доступного обрудования!");
		}
		tests_tree->expandAll();
	}
public:
	QTreeWidget* tests_tree;
	QVBoxLayout* v_layout;
	QHBoxLayout* h_layout;
	QPushButton* acceptButton;
	QPushButton* cancelButton;
	QList<QTreeWidgetItem *> items;
private:
	T* host_widget;

};
