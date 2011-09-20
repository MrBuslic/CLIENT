#ifndef ASSIGNDEP_DLG_H
#define ASSIGNDEP_DLG_H

#include "assignDepDlg_ui.h"

/**
 *	\brief Диалог настройки списка тестируемых устройств
 *
 *	Диалог предназначен для настройки выборочного тестирования модулей и устройств МКПА.
 */
class assignDepDialog : public QDialog
{
	Q_OBJECT
private:
	friend assignDepDlg_ui<assignDepDialog>;
public:
	///Тип хранилища данных модулях и устройствах внутри модулей
	typedef QHash<QString, QStringList> MODULES_LIST;
	typedef QHash<QString, QHash<QString, QString> > DEP_LIST;

	void QHashToQVariantList(const DEP_LIST& m_map, QVariantList& v_list)
	{
		v_list.clear();
		for(DEP_LIST::const_iterator itr = m_map.begin(); itr != m_map.end(); itr++)
		{
			QVariantList m_list;
			m_list.append(itr.key());
			
			for (QHash <QString, QString>::const_iterator itr2=itr.value().begin(); itr2!= itr.value().end(); itr2++)
			{
				QStringList tmp_list;
				tmp_list.append(itr2.key());
				tmp_list.append(itr2.value());
				m_list.append(tmp_list);
			}

			v_list.push_back(m_list);
		}
	}


	assignDepDialog(QWidget* parent = 0);

	/**
	 *	\brief Возвращение списка тестируемых модулей и устройств
	 *	\param count - размер списка
	 *	\return Список тестируемых модулей и устройств
	 */
	QVariantList GetDepModules()
	{
		QVariantList res;
		QHashToQVariantList(cur_modules, res); 
		return res;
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
	assignDepDlg_ui<assignDepDialog> ui;
public slots:
		/**
	 *	\brief Сохранение текущего выбора тестируемых модулей
	 *
	 *	Сохраняется список отмеченных пользователем модулей и устройств (#cur_modules) для возможного последуего восстановления
	 */
	void SaveModules()
	{
		tmp_modules = cur_modules;
	}
	/**
	 *	\brief Восстановление списка выбранных пользователем модулей и устройств
	 */
	void RestoreModules()
	{
		if(tmp_modules.count()==0)
			return;
		cur_modules = tmp_modules;
		cur_list = init_list;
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
private:
	///Изначальный список состояний модулей и устройств
	MODULES_LIST init_list;
	///Список состояний модулей и устройств
	MODULES_LIST cur_list;

	///Список состояний модулей и устройств
	DEP_LIST cur_modules;
	///Временный список состояний модулей и устройств, для возможности восстановления предыдущих состояний
	DEP_LIST tmp_modules;
};


class ComboDelegate : public QItemDelegate
{
    Q_OBJECT

public:
    ComboDelegate(QObject *parent, 	assignDepDialog::MODULES_LIST &_cur_list, assignDepDialog::DEP_LIST &_cur_modules)
	    : QItemDelegate(parent), cur_list(_cur_list), cur_modules(_cur_modules)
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
			cur_list[index.parent().data().toString()].push_back(index.data().toString());

		if (combobox->currentText().compare("Не задано"))
			cur_list[index.parent().data().toString()].removeOne(combobox->currentText());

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
	assignDepDialog::MODULES_LIST &cur_list;
	assignDepDialog::DEP_LIST &cur_modules;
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


