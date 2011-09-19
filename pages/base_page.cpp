#include "base_page.h"

base_page::base_page(QWidget* parent) : QWidget(parent)
{
}

base_page::~base_page()
{
	///Че-то еррорит иногда
	foreach(WIDGETS_POS p, w_list)
		delete Loki::Field<0>(p);
}

void base_page::AddWidgetsToPanel()
{
	ConfigDialog* main_page = dynamic_cast<ConfigDialog*>(parentWidget()->parent()->parent());
	if(main_page)
	{
		for(int i = 0; i<w_list.count(); i++)
			main_page->ui.InsertPanelWidget(Loki::Field<0>(w_list[i]), Loki::Field<1>(w_list[i]));
	}
}
void base_page::RemoveWidgetsFromPanel()
{
	ConfigDialog* main_page = dynamic_cast<ConfigDialog*>(parentWidget()->parent()->parent());
	if(main_page)
		for(int i = w_list.count()-1; i>=0; i--)
			main_page->ui.RemovePanelWidget(Loki::Field<1>(w_list[i]));
}