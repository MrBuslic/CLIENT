TEMPLATE = app

QT += core
QT += script
QT += gui
QT += scripttools

CONFIG += qaxcontainer

message("Start")
!system("cd Server&&make_tlb.bat debug"): error("Не удалось получить файл TLB")
message("end")

TYPELIBS = Server/Debug/comapp.tlb
HEADERS  = 	AppServer.h \
			MKPA_state.h \
			main_page/confdlg_ui.h \
			main_page/configdialog.h \
			mod_testing/init_dialog.h \
			mod_testing/init_dlg_ui.h \
			mod_testing/testOptionsDialog.h \
			mod_testing/testOptionsDlg_ui.h \
			common_widgets/status_group.h \
			common_widgets/control_group.h \
			pages/dialogpage.h \
			pages/DialogPage_ui.h \
			pages/base_page.h \
			xmlreader/myxmlreader.h \
			tmp/modcompar.h \
			delegates/time_edit_delegate.h \
			delegates/multi_delegate.h \
			delegates/table_for_delegate.h \
			logs/logs_model.h \
			logs/logwidget_ui.h

SOURCES  = 	main.cpp \
			MKPA_state.cpp \
			main_page/confdlg_ui.cpp \
			main_page/configdialog.cpp \
			mod_testing/init_dialog.cpp \
			mod_testing/init_dlg_ui.cpp \
			mod_testing/testOptionsDialog.cpp \
			common_widgets/status_group.cpp \
			common_widgets/control_group.cpp \
			pages/dialogpage.cpp \
			pages/DialogPage_ui.cpp \
			pages/base_page.cpp \
			xmlreader/myxmlreader.cpp \
			delegates/time_edit_delegate.cpp \
			delegates/multi_delegate.cpp \
			delegates/table_for_delegate.cpp \
			logs/logs_model.cpp \
			logs/logwidget_ui.cpp

RESOURCES   += configdialog.qrc
INCLUDEPATH += ../QScintilla/Qt4
INCLUDEPATH += e:/boost_1_44_0
INCLUDEPATH += e:/loki/include
LIBS += -lqscintilla2
