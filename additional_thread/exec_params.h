#ifndef EXE_PARAMS_H
#define EXE_PARAMS_H
#include <QtCore>

/**
 *!\class ExecParams
 */
struct ExecParams
{
public:
	enum threadMode {AM = 0, DM, ED};
	/**
	 *	\brief Конструктор класса ExecParams
	 *	\param name - имя
	 *	\param head - заголовок
	 *	\param values - значения параметров
	 *	\param show_values - отображаемые значения параметров
	 *	\param logging - флаг протоколирования
	 */
	ExecParams(QString _name = "", QString _header= "", threadMode _mode = AM, QVariantList _values = QVariantList(), QStringList show_values = QStringList(), bool _logging = false, bool unblock_gui = false) :
		name(_name), header(_header), mode(_mode), values(_values), showValues(show_values), logging(_logging), unblockGui(unblock_gui)
	{}
	QString name;
	QString header;
	threadMode mode;
	QVariantList values;
	QStringList showValues;
	bool logging;
	bool unblockGui;
};

#endif