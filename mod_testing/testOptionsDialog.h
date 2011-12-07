#ifndef TESTOPTIONS_DLG_H
#define TESTOPTIONS_DLG_H

#include "testOptionsDlg_ui.h"
#include "../additional_thread/execThread.h"

/**
 *!\class testOptionsDialog
 *	\brief Диалог настройки списка тестируемых устройств
 *
 *	Диалог предназначен для настройки выборочного тестирования модулей и устройств МКПА.
 */
class testOptionsDialog : public QDialog
{
	Q_OBJECT
private:
	friend testOptionsDlg_ui<testOptionsDialog>;
public:
	///Тип хранилища данных модулях и устройствах внутри модулей
	typedef QHash<QString, QStringList> MODULES_LIST;
	typedef QHash<QString, QHash<QString, QString> > DEP_LIST;
	void refreshTree(int _full)
	{
		full = _full;
		ui.makeTree(ITCObject::Instance().getModules(), full);
		RestoreModules();
		if(full)
		{
			ui.checkButton->show();
			ui.uncheckButton->show();
		}else
		{
			ui.checkButton->hide();
			ui.uncheckButton->hide();
		}
	}
	void QHashToQVariantList(const QHash <QString, QString>& _hash, QVariantList& m_list)
	{
		for (QHash <QString, QString>::const_iterator itr2=_hash.begin(); itr2!= _hash.end(); itr2++)
		{
			QStringList tmp_list;
			tmp_list.append(itr2.key());
			tmp_list.append(itr2.value());
			m_list.append(tmp_list);
		}
	}
	void QHashToQVariantList(const DEP_LIST& m_map, QVariantList& v_list)
	{
		v_list.clear();
		for(DEP_LIST::const_iterator itr = m_map.begin(); itr != m_map.end(); itr++)
		{
			QVariantList m_list;
			m_list.append(itr.key());

			QHashToQVariantList(itr.value(), m_list);

			v_list.push_back(m_list);
		}
	}
	int QHashToQVariantList(const MODULES_LIST& m_map, QVariantList& v_list)
	{
		int count = 0;
		v_list.clear();
		for(QHash<QString, QStringList>::const_iterator itr = m_map.begin(); itr != m_map.end(); itr++)
		{
			QVariantList m_list;
			m_list.append(itr.key());

			count += itr.value().count();
			m_list.append(itr.value());

			v_list.push_back(m_list);
		}
		return count;
	}

	void QVariantListToQHash(const QVariantList& v_list, QHash <QString, QString>& _hash)
	{
		for(QVariantList::const_iterator itr = v_list.begin(); itr!= v_list.end(); itr++)
		{
			QStringList tmp_list = itr->toStringList();
			_hash[tmp_list.at(0)] = tmp_list.at(1);
		}
	}



	testOptionsDialog(QWidget* parent = 0, int _full=1);

	/**
	 *	\brief Возврат списка тестируемых модулей и устройств
	 *	\param count - размер списка
	 *	\return Список тестируемых модулей и устройств
	 */
	QVariantList GetModulesForTest(int& count)
	{
		QVariantList res;
		count = QHashToQVariantList(cur_opt_modules, res);

		return res;
	}

	/**
	 *	\brief Возврат списка тестируемых модулей и устройств
	 *	\param count - размер списка
	 *	\return Список тестируемых модулей и устройств
	 */
	QVariantList GetDepModules()
	{
		QVariantList res;
		QHashToQVariantList(cur_dep_modules, res); 
		return res;
	}
	void loadDepModules();
	bool needToAssign()
	{
		bool flag = false;
		for (MODULES_LIST::iterator itr = cur_list.begin(); itr!=cur_list.end();itr++)
		{
			if(flag = (itr.value().count() != 0))
				break;
		}
		return flag;
	}
	void switchInactive(QString _module, bool de_activate)
	{
		if(may_be_inactive_lst.contains(_module))
		{
			QTreeWidgetItem* root = ui.tests_tree->invisibleRootItem();
			for(int i = 0; i < root->childCount(); i++)
			{
				QTreeWidgetItem* item = root->child(i);
				if(!_module.compare(item->text(0)))
				{
					item->setDisabled(de_activate);
					if (de_activate)
					{
						item->setCheckState(0, Qt::Unchecked);
						checkItem(item, 0);
					}
					for(int j = 0; j < item->childCount(); j++)
					{
						item->child(j)->setDisabled(de_activate);
						if (de_activate)
						{
							item->child(j)->setCheckState(0, Qt::Unchecked);
							checkItem(item->child(j), 0);
						}
					}
				}
			}
		}
	}
private:
	/**
	 *	\brief Установка соответствующих состояний элементов дерева
	 *
	 *	Состояние элемента (вкл/выкл) зависит от содержимого #cur_modules, которое может быть восстановлено или взято из предварительных настроек
	 */
	void setTreeStates();
private:
	///Настройка графического интерфейса диалога
	testOptionsDlg_ui<testOptionsDialog> ui;
public slots:

	/**
	 *	\brief Сохранение текущего выбора тестируемых модулей
	 *
	 *	Сохраняется список отмеченных пользователем модулей и устройств (#cur_modules) для возможного последуего восстановления
	 */
	void SaveModules()
	{
		tmp_dep_modules = cur_dep_modules;
		tmp_opt_modules = cur_opt_modules;
		tmp_list = cur_list;

		dep_settings->clear();
		
		for (DEP_LIST::const_iterator itr = cur_dep_modules.begin(); itr!= cur_dep_modules.end(); itr++)
		{
			QVariantList tmp_list;
			QHashToQVariantList(itr.value(), tmp_list);
			dep_settings->setValue(itr.key(), tmp_list);
		}
		dep_settings->sync();

		accept();
	}
	/**
	 *	\brief Восстановление списка выбранных пользователем модулей и устройств
	 */
	void RestoreModules()
	{
		if(tmp_opt_modules.count()==0)
			return;
		cur_opt_modules = tmp_opt_modules;
		cur_dep_modules = tmp_dep_modules;
		cur_list = tmp_list;
		setTreeStates();
	}


	/**
	 *	\brief Обработчик события изменения состояния элемента дерева модулей
	 *
	 *	При изменении состояния дерева, новое состояние запоминается в списке состояний #cur_modules
	 *	\param item - укзатель на изменившийся элемент дерева
	 *	\column - номер столбца дерева, в котором произошло изменение
	 */
	void checkItem( QTreeWidgetItem * item, int column );
	/**
	 *	\brief Обработчик события нажатия кнопки "Отменить все"
	 *
	 *	Очищает список состояний модулей и устройств. Также отменят все выбранные элементы дерева
	 */
	void uncheckStates();
	 /**
	 *	\brief Обработчик события нажатия кнопки "Выбрать все"
	 *
	 *	Добавляет все модули в список состояний модулей и устройств. Также выбирает все выбранные элементы дерева
	 */
	void checkStates();

	void addedModule(QString _module)
	{
		switchInactive(_module, false);
	}
	void removedModule(QString _module)
	{
		switchInactive(_module, true);
	}

private:
	///Список состояний модулей и устройств
	MODULES_LIST cur_opt_modules;
	///Временный список состояний модулей и устройств, для возможности восстановления предыдущих состояний
	MODULES_LIST tmp_opt_modules;

	///Изначальный список состояний модулей и устройств
	MODULES_LIST init_list;
	///Список состояний модулей и устройств
	MODULES_LIST cur_list;

	MODULES_LIST tmp_list;


	///Список состояний модулей и устройств
	DEP_LIST cur_dep_modules;
	///Временный список состояний модулей и устройств, для возможности восстановления предыдущих состояний
	DEP_LIST tmp_dep_modules;
	int full;
	QSettings* dep_settings;
	QStringList may_be_inactive_lst;
};


class ComboDelegate : public QItemDelegate
{
    Q_OBJECT

public:
	ComboDelegate(QObject *parent, 	testOptionsDialog::MODULES_LIST &_cur_list, testOptionsDialog::DEP_LIST &_cur_modules, testOptionsDialog* _parent)
	    : QItemDelegate(parent), cur_list(_cur_list), cur_modules(_cur_modules), dialog_parent(_parent)
	{
	}
	/**
	*	\brief Функция создания редактора
	*	\param parent - указатель на родителя компонента
	*	\param option - стилевые опции отображения
	*	\param index - ссылка на индекс в модели средства отображения
	*	\return Редактор
	*/
    QWidget *createEditor(QWidget *parent, const QStyleOptionViewItem &option,
                          const QModelIndex &index) const
	{
		QComboBox *editor = new QComboBox(parent);
		editor->setToolTip("Выберите значение из списка");
		QStringList &tmp_list = cur_list[index.parent().data().toString()];
		editor->insertItem(0, index.data().toString());
		for (int i=0; i<tmp_list.count(); i++)
			editor->insertItem(i+1,tmp_list[i]);
		if (index.data().toString().compare("Не задано"))
			editor->insertItem(tmp_list.count()+1,"Не задано");
		return editor;
	}
	/**
	*	\brief Функция задания исходных данных редактору
	*	\param editor - указатель редактор
	*	\param index - ссылка на индекс в модели средства отображения
	*/
    void setEditorData(QWidget *editor, const QModelIndex &index) const
	{	
		QComboBox *combobox = static_cast<QComboBox*>(editor);
		combobox->setCurrentIndex(combobox->findText(index.data().toString()));
	}
	/**
	*	\brief Функция передачи данных в модель
	*	\param editor - указатель на редактор
	*	\param model - указатель на модель данных
	*	\param index - ссылка на индекс в модели средства отображения
	*/
    void setModelData(QWidget *editor, QAbstractItemModel *model,
                      const QModelIndex &index) const
	{
		QComboBox* combobox = static_cast<QComboBox*>(editor);
		if (index.data().toString().compare("Не задано"))
		{
			cur_list[index.parent().data().toString()].push_back(index.data().toString());
			dialog_parent->switchInactive(index.data().toString(), true);
		}

		if (combobox->currentText().compare("Не задано"))
		{
			cur_list[index.parent().data().toString()].removeOne(combobox->currentText());
			dialog_parent->switchInactive(combobox->currentText(), false);
		}

		model->setData(index,combobox->currentText(),Qt::EditRole);
		cur_modules[index.parent().data().toString()][index.sibling(index.row(), 0).data().toString()] = combobox->currentText();

	}
	/**
	*	\brief Функция стилевого отображения
	*	\param editor - указатель на редактор
	*	\param option - стилевые опции отображения
	*	\param index - ссылка на индекс в модели средства отображения
	*/
    void updateEditorGeometry(QWidget *editor,
        const QStyleOptionViewItem &option, const QModelIndex &index) const
	{
		editor->setGeometry(option.rect);
	}
private:
	testOptionsDialog::MODULES_LIST &cur_list;
	testOptionsDialog::DEP_LIST &cur_modules;
	testOptionsDialog* dialog_parent;
};


class DevDelegate : public QItemDelegate
{
    Q_OBJECT

public:
    DevDelegate(QObject *parent = 0)
	    : QItemDelegate(parent)
	{
	}

	QWidget *createEditor(QWidget *parent, const QStyleOptionViewItem &option,
                          const QModelIndex &index) const
	{
		return NULL;
	}

	void setEditorData(QWidget *editor, const QModelIndex &index) const
	{	
	}

	void setModelData(QWidget *editor, QAbstractItemModel *model,
                      const QModelIndex &index) const
	{
	}

    void updateEditorGeometry(QWidget *editor,
        const QStyleOptionViewItem &option, const QModelIndex &index) const
	{
	}
};


#endif