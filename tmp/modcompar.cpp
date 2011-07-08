#include "modcompar.h"

QString instruments::variantListToString(const QVariantList& list)
{
	QString ret_str;
	ret_str="[";
	for(int i=0;i<list.count();i++)
	{
		if(list.at(i).toList().count()>0)
			ret_str+=variantListToString(list.at(i).toList());
		else
			if(list.at(i).toMap().count()>0)
			{
				ret_str+="["+list.at(i).toMap().keys().at(0)+",";
				if(list.at(i).toList().count()>0)
					ret_str+=variantListToString(list.at(i).toList());
				else
					ret_str+=list.at(i).toMap().values().at(0).toString();
			}
			else
				ret_str+=list.at(i).toString();
		ret_str+=",";
	}
	if(list.count()>0)
		ret_str.chop(1);
	ret_str+="]";
	return ret_str;
};