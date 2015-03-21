#ifndef TESTOPTIONS_DLG_H
#define TESTOPTIONS_DLG_H

#include "testOptionsDlg_ui.h"
#include "../additional_thread/itc_object.h"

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
	///Тип хранилища данных для списка тестируемых модулей
	typedef QHash<QString, QStringList> MODULES_LIST;
	///Тип хранилища данных для общего массива модулей
	typedef QHash<QString, ModuleT> MODULE_LIST;
	/**
	* \brief Обновление списка модулей
	* \param _full - если true, то формируется полный список с возможностью выбора модулей для тестирования, иначе - только не проставленные зависимости
	*/
	void refreshTree(bool _full)
	{
		try
		{
			full = _full;

			ui.makeTree(ITCObject::Instance().getModulesAsVariantList(), full);
			RestoreModules();
			setTreeStates();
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
		CATCH_EXCEPTION("testOptionsDialog::refreshTree()");
	}
	///Преобразование хэша строк в массив
	void QHashToQVariantList(const QHash <QString, QString>& _hash, QVariantList& m_list)
	{
		try
		{
			for (QHash <QString, QString>::const_iterator itr2=_hash.begin(); itr2!= _hash.end(); itr2++)
			{
				QStringList tmp_list;
				tmp_list.append(itr2.key());
				tmp_list.append(itr2.value());
				m_list.append(tmp_list);
			}
		}
		CATCH_EXCEPTION("testOptionsDialog::QHashToQVariantList(const QHash <QString, QString>& _hash, QVariantList& m_list)");
	}
	/**
	* \brief Получение списка зависимостей из общего списка модулей
	* \param m_list - входной список модулей
	* \param v_list = выходной список зависимостей
	*/
	void QHashToQVariantList(const MODULE_LIST& m_list, QVariantList& v_list)
	{
		try
		{
			v_list.clear();
			for(MODULE_LIST::const_iterator itr = m_list.begin(); itr != m_list.end(); itr++)
			{
				QVariantList tmp_list;
				tmp_list.push_back(itr.key());
				QVariantList h_list;
				QHashToQVariantList(itr.value().assigned_modules, h_list);
				tmp_list.push_back(QVariant(h_list));

				v_list.push_back(QVariant(tmp_list));
			}
		}
		CATCH_EXCEPTION("testOptionsDialog::QHashToQVariantList(const MODULE_LIST& m_list, QVariantList& v_list)");
	}
	/**
	* \brief Преобразование списка тестируемых модулей в массив
	* \param m_map - входной список модулей
	* \param v_list = выходной массив
	*/
	int QHashToQVariantList(const MODULES_LIST& m_map, QVariantList& v_list)
	{
		try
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
		CATCH_EXCEPTION("testOptionsDialog::QHashToQVariantList(const MODULES_LIST& m_map, QVariantList& v_list)");
		return 0;
	}
	///Преобразование массива в хэш строк
	void QVariantListToQHash(const QVariantList& v_list, QHash <QString, QString>& _hash)
	{
		try
		{
			for(QVariantList::const_iterator itr = v_list.begin(); itr!= v_list.end(); itr++)
			{
				QStringList tmp_list = itr->toStringList();
				_hash[tmp_list.at(0)] = tmp_list.at(1);
			}
		}
		CATCH_EXCEPTION("testOptionsDialog::QVariantListToQHash()");
	}

	
	/**
	*	\brief Конструктор класса testOptionsDialog
	*	\param parent - родительский графический объект
	*   \param _full - режим работы
	*/
	testOptionsDialog(QWidget* parent = 0, bool _full = true);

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
		QHashToQVariantList(modules_list, res); 
		return res;
	}
	///Загрузка зависимостей из файла
	void loadDepModules();
	///Определение необходимости задания зависимостей
	bool needToAssign()
	{
		try
		{
			bool flag = false;
			for (MODULE_LIST::iterator itr = modules_list.begin(); itr!=modules_list.end();itr++)
			{
				if(flag = (itr.value().dep_list.count() != 0))
					break;
			}
			return flag;
		}
		CATCH_EXCEPTION("testOptionsDialog::needToAssign()");
		return false;
	}
	/**
	* \brief Обработчик изменения зависимости
	* \param _module - имя модуля
	* \param _device - имя устройства
	* \param _option - выбранная опция
	* \param added - признак добавлено/удалено
	*/
	void depChanged(QString _module, QString _device, QString _option, bool added);
	bool compareDepWithEtalon(QString& result);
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
	void checkDependences(bool show_msg_without_dep = true);
	void saveDevEtalons();
	void saveDependanceEtalons();
	/**
	 *	\brief Сохранение текущего выбора тестируемых модулей
	 *
	 *	Сохраняется список отмеченных пользователем модулей и устройств (#cur_modules) для возможного последуего восстановления
	 */
	void SaveModules()
	{
		try
		{
			tmp_opt_modules = cur_opt_modules;
			//dep_settings.clear();

			for (MODULE_LIST::iterator itr = modules_list.begin(); itr!= modules_list.end(); itr++)
			{
				itr.value().tmp_dep_list = itr.value().dep_list;
				itr.value().tmp_assigned_modules = itr.value().assigned_modules;
				QVariantList tmp_list;
				QHashToQVariantList(itr.value().assigned_modules, tmp_list);
				if(itr.key().isEmpty())
					QMessageBox::critical(0, "ОШИБКА!", "пустое имя параметра в функции testOptionsDialog::SaveModules()");
				dep_settings.setValue(itr.key(), tmp_list);
			}
		
			dep_settings.sync();

			accept();
		}
		CATCH_EXCEPTION("testOptionsDialog::SaveModules()");
		reject();
	}
	/**
	 *	\brief Восстановление списка выбранных пользователем модулей и устройств
	 */
	void RestoreModules()
	{
		try
		{
			if(tmp_opt_modules.count() == 0)
				return;
		
			for (MODULE_LIST::iterator itr = modules_list.begin(); itr!= modules_list.end(); itr++)
			{
				itr.value().dep_list = itr.value().tmp_dep_list;
				itr.value().assigned_modules = itr.value().tmp_assigned_modules;
				for (DEVICE_LIST::iterator dev_itr = itr.value().device_list.begin(); dev_itr != itr.value().device_list.end(); dev_itr++)
				{
					dev_itr->still_wanted_list = dev_itr->wanted_list;
				}
			}
			QTreeWidgetItem* root = ui.tests_tree->invisibleRootItem();
			for(int i = 0; i < root->childCount(); i++)
			{
				QTreeWidgetItem* item = root->child(i);
				int active_items = item->childCount();
				for(int j = 0; j < item->childCount(); j++)
				{
					if(!modules_list[item->text(0)].device_list[item->child(j)->text(0)].wanted_list.isEmpty())
					{
						item->child(j)->setDisabled(true);
						--active_items;
					}
				}
				if(!active_items)
					item->setDisabled(true);
			}
			cur_opt_modules = tmp_opt_modules;

			setTreeStates();
		}
		CATCH_EXCEPTION("testOptionsDialog::RestoreModules()");
	}
	/**
	 *	\brief Обработчик события изменения состояния элемента дерева модулей
	 *
	 *	При изменении состояния дерева, новое состояние запоминается в списке состояний #cur_modules
	 *	\param item - укзатель на изменившийся элемент дерева
	 *	\column - номер столбца дерева, в котором произошло изменение
	 */
	void checkItem( QTreeWidgetItem * item, int column);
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
private:
	bool compareDevicesListWithEtalon(QVariantList vals, QVariantList etalons, QString& result);
	const QString et_key_name;
	const QString et_dep_key_name;
	///Список состояний модулей и устройств
	MODULES_LIST cur_opt_modules;
	///Временный список состояний модулей и устройств, для возможности восстановления предыдущих состояний
	MODULES_LIST tmp_opt_modules;
	///полный список модулей, сформированный на основе массива от сервера
	MODULE_LIST modules_list;
	///флаг, используемый для определения режима работы: полный или только недостающие зависимости
	bool full;
	///указатель на объект с сохраненными в файле зависимостями
	QSettings dep_settings;
	QSettings et_settings;
	///список устройств, которым необходимы другие для возможности тестирования
	QStringList may_be_inactive_lst;
};

/**
* \class ComboDelegate
* \brief Редактор зависимостей в виде выпадающего списка
*
*/
class ComboDelegate : public QItemDelegate
{
    Q_OBJECT

public:
	/**
	*	\brief Конструктор класса ComboDelegate
	*	\param parent - родительский графический объект
	*   \param _modules_list - список модулей
	*   \param _parent - указатель на объект родительского окна
	*/
	ComboDelegate(QObject *parent, 	testOptionsDialog::MODULE_LIST &_modules_list, testOptionsDialog* _parent)
	    : QItemDelegate(parent), modules_list(_modules_list), dialog_parent(_parent)
	{}
	/**
	*	\brief Функция создания редактора
	*	\param parent - указатель на родителя компонента
	*	\param option - стилевые опции отображения
	*	\param index - ссылка на индекс в модели средства отображения
	*	\return Редактор
	*/
    QWidget *createEditor(QWidget *parent, const QStyleOptionViewItem &/*option*/,
                          const QModelIndex &/*index*/) const
	{
		try
		{
			QComboBox *editor = new QComboBox(parent);
			editor->setToolTip("Выберите значение из списка");
			return editor;
		}
		CATCH_EXCEPTION("ComboDelegate::createEditor()");
		return 0;
	}
	/**
	*	\brief Функция задания исходных данных редактору
	*	\param editor - указатель редактор
	*	\param index - ссылка на индекс в модели средства отображения
	*/
    void setEditorData(QWidget *editor, const QModelIndex &index) const
	{	
		try
		{
			QComboBox *combobox = static_cast<QComboBox*>(editor);
			
			QStringList &tmp_list = modules_list[index.parent().data().toString()].dep_list;
			combobox->insertItem(0, index.data().toString());
			combobox->insertItems(0,tmp_list);
			if (index.data().toString().compare("Не задано"))
				combobox->insertItem(tmp_list.count()+1,"Не задано");
			combobox->setCurrentIndex(combobox->findText(index.data().toString()));
		}
		CATCH_EXCEPTION("ComboDelegate::setEditorData()");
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
		try
		{
			QComboBox* combobox = static_cast<QComboBox*>(editor);
			if (index.data().toString().compare("Не задано"))
			{
				modules_list[index.parent().data().toString()].dep_list.push_back(index.data().toString());
				dialog_parent->depChanged(index.parent().data().toString(), index.sibling(index.row(), 0).data().toString(), index.data().toString(), false);
			}

			if (combobox->currentText().compare("Не задано"))
			{
				modules_list[index.parent().data().toString()].dep_list.removeOne(combobox->currentText());
				dialog_parent->depChanged(index.parent().data().toString(), index.sibling(index.row(), 0).data().toString(), combobox->currentText(), true);
			}

			model->setData(index,combobox->currentText(),Qt::EditRole);
		}
		CATCH_EXCEPTION("ComboDelegate::setModelData()");
	}
	/**
	*	\brief Функция стилевого отображения
	*	\param editor - указатель на редактор
	*	\param option - стилевые опции отображения
	*	\param index - ссылка на индекс в модели средства отображения
	*/
    void updateEditorGeometry(QWidget *editor,
        const QStyleOptionViewItem &option, const QModelIndex& /*index*/) const
	{
		try
		{
			QComboBox *combobox = static_cast<QComboBox*>(editor);
			combobox->setSizeAdjustPolicy(QComboBox::AdjustToContents);
			combobox->setMinimumWidth(option.rect.width());
			editor->setGeometry(option.rect);
		}
		CATCH_EXCEPTION("ComboDelegate::updateEditorGeometry()");
	}
private:
	///Список модулей
	testOptionsDialog::MODULE_LIST &modules_list;
	///Родительский графический объект
	testOptionsDialog* dialog_parent;
};

/**
* \class DevDelegate
* \brief Заглушка редактора для нередактируемых элементов таблицы
*/
class DevDelegate : public QItemDelegate
{
    Q_OBJECT

public:
	/**
	*	\brief Конструктор класса DevDelegate
	*	\param parent - родительский графический объект
	*/
    DevDelegate(QObject *parent = 0)
	    : QItemDelegate(parent)
	{}
	/**
	*	\brief Функция создания редактора
	*	\param parent - указатель на родителя компонента
	*	\param option - стилевые опции отображения
	*	\param index - ссылка на индекс в модели средства отображения
	*	\return Редактор
	*/
	QWidget *createEditor(QWidget* /*parent*/, const QStyleOptionViewItem& /*option*/,
                          const QModelIndex& /*index*/) const
	{
		return NULL;
	}
	/**
	*	\brief Функция задания исходных данных редактору
	*	\param editor - указатель редактор
	*	\param index - ссылка на индекс в модели средства отображения
	*/
	void setEditorData(QWidget* /*editor*/, const QModelIndex& /*index*/) const
	{}
	/**
	*	\brief Функция передачи данных в модель
	*	\param editor - указатель на редактор
	*	\param model - указатель на модель данных
	*	\param index - ссылка на индекс в модели средства отображения
	*/
	void setModelData(QWidget* /*editor*/, QAbstractItemModel* /*model*/,
                      const QModelIndex & /*index*/) const
	{}
	/**
	*	\brief Функция стилевого отображения
	*	\param editor - указатель на редактор
	*	\param option - стилевые опции отображения
	*	\param index - ссылка на индекс в модели средства отображения
	*/
    void updateEditorGeometry(QWidget* /*editor*/,
        const QStyleOptionViewItem& /*option*/, const QModelIndex& /*index*/) const
	{}
};


#endif