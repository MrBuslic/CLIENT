#include "configdialog.h"

ConfigDialog::ConfigDialog(QWidget* parent) : QWidget(parent), ui(this)
{
	ui.setUpDialog();
}

void ConfigDialog::changePage(QListWidgetItem *current, QListWidgetItem *previous)
{
    if (!current)
        current = previous;

	ui.SetPage(current);
}

