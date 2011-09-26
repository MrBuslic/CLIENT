#ifndef ARCHIVEPAGE_H
#define ARCHIVEPAGE_H
#include "ArchivePage_ui.h"
#include "base_page.h"

class ArchivePage: public base_page
{
	Q_OBJECT
public:
	ArchivePage(QWidget* parent=0);
private:
	ArchivePage_ui ui;
};

#endif