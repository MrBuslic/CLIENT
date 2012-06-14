TEMPLATE = app

QT += core
QT += script
QT += gui
QT += scripttools
QT += sql

CONFIG += qaxcontainer


TYPELIBS = ServerSide/Build/TLB/comapp1.tlb \
		   ServerSide/Build/TLB/comapp2.tlb

DEFINES += _UNICODE
DEFINES += _SCL_SECURE_NO_WARNINGS
DEFINES += _CRT_SECURE_NO_WARNINGS

HEADERS  = 	AppServer.h \
			MKPA_state.h \
			additional_thread/execThread.h \
			additional_thread/autoThread.h \
			additional_thread/mainThread.h \
			start_image/startimage.h \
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
			pages/optionspage.h \
			xmlreader/myxmlreader.h \
			tmp/modcompar.h \
			common_functions/instruments.h \
			delegates/time_edit_delegate.h \
			delegates/multi_delegate.h \
			delegates/table_for_delegate.h \
			delegates/MultiComboBox.h \
			delegates/html_delegate.h \
			logs/logs_model.h \
			logs/logwidget_ui.h \
			logs/proxy.h \
			pages/autopage.h \
			pages/AutoPage_ui.h \
			pages/editorpage.h \
			pages/EditorPage_ui.h \
			logs/ProtocolDialog.h \
			searchwindow/searchwindow.h \
			js_description/js_io.h \
			js_description/js_desc_widget.h \
			pages/archivepage.h \
			pages/ArchivePage_ui.h \
			DBMS/DBMClass.h \
			common_widgets/rowDDTableView.h \
			scriptExecutor.h \
			client_options.h \
			common_widgets/QtCheckHeaderView.h \
			start_image/QProgressIndicator.h
SOURCES  = 	main.cpp \
			MKPA_state.cpp \
			additional_thread/execThread.cpp \
			additional_thread/autoThread.cpp \
			additional_thread/mainThread.cpp \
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
			pages/optionspage.cpp \
			xmlreader/myxmlreader.cpp \
			common_functions/instruments.cpp \
			delegates/time_edit_delegate.cpp \
			delegates/multi_delegate.cpp \
			delegates/table_for_delegate.cpp \
			logs/logs_model.cpp \
			logs/logwidget_ui.cpp \
			logs/proxy.cpp \
			delegates/MultiComboBox.cpp \
			pages/autopage.cpp \
			pages/AutoPage_ui.cpp \
			pages/editorpage.cpp \
			pages/EditorPage_ui.cpp \
			logs/ProtocolDialog.cpp \
			searchwindow/searchwindow.cpp \
			js_description/js_io.cpp \
			pages/archivepage.cpp \
			pages/ArchivePage_ui.cpp \
			DBMS/DBMClass.cpp \
			../mongodb/client/mongo_client_lib.cpp \
			client_options.cpp \
			common_widgets/QtCheckHeaderView.cpp \
			start_image/QProgressIndicator.cpp \
			common_widgets/rowDDTableView.cpp

RESOURCES   += configdialog.qrc
INCLUDEPATH += ../QScintilla/Qt4
INCLUDEPATH += $$(BOOST_HOME)
INCLUDEPATH += $$(LOKI_HOME)/include
INCLUDEPATH += ../mongodb
INCLUDEPATH += ../mongodb/third_party/pcre-7.4

RC_FILE = icon.rc

INCLUDEPATH += $$(OMNIBUS_HOME)/INCLUDE
LIBS += -lqscintilla2
LIBS += -L"$$(BOOST_HOME)/stage/lib"
LIBS += -lws2_32
