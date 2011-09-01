TEMPLATE = app

QT += core
QT += script
QT += gui
QT += scripttools

CONFIG += qaxcontainer

TYPELIBS = Server/Debug/comapp.tlb
TYPELIBS += COMMonitor/Debug/common.tlb
HEADERS  = 	AppServer.h \
			MKPA_state.h \
			additional_thread/execThread.h \
			startimage.h \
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
			common_functions/instruments.h \
			delegates/time_edit_delegate.h \
			delegates/multi_delegate.h \
			delegates/table_for_delegate.h \
			delegates/MultiComboBox.h \
			logs/logs_model.h \
			logs/logwidget_ui.h \
			logs/proxy.h \
			omnibus_libary/omnibus.h \
			omnibus_libary/defines.h \
			omnibus_libary/OMNI_monitor.h \
			omnibus_libary/OMNI_controller.h \
			omnibus_libary/OMNI_abonent.h \
			omnibus_libary/BTICARD.h \
			omnibus_libary/BTI1553.h \
			monitor/mko_monitor.h \
			pages/autopage.h \
			pages/AutoPage_ui.h \
			pages/editorpage.h \
			pages/EditorPage_ui.h \
			logs/ProtocolDialog.h \
			searchwindow/searchwindow.h \
			js_description/js_io.h \
			js_description/js_desc_widget.h
SOURCES  = 	main.cpp \
			MKPA_state.cpp \
			additional_thread/execThread.cpp \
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
			common_functions/instruments.cpp \
			delegates/time_edit_delegate.cpp \
			delegates/multi_delegate.cpp \
			delegates/table_for_delegate.cpp \
			logs/logs_model.cpp \
			logs/logwidget_ui.cpp \
			logs/proxy.cpp \
			omnibus_libary/OMNI_monitor.cpp \
			omnibus_libary/OMNI_controller.cpp \
			omnibus_libary/OMNI_abonent.cpp \
			omnibus_libary/omnibus.cpp \
			monitor/mko_monitor.cpp \
			delegates/MultiComboBox.cpp \
			pages/autopage.cpp \
			pages/AutoPage_ui.cpp \
			pages/editorpage.cpp \
			pages/EditorPage_ui.cpp \
			logs/ProtocolDialog.cpp \
			searchwindow/searchwindow.cpp \
			js_description/js_io.cpp

RESOURCES   += configdialog.qrc
INCLUDEPATH += ../QScintilla/Qt4
INCLUDEPATH += $$(BOOST_HOME)
INCLUDEPATH += $$(LOKI_HOME)/include

RC_FILE = icon.rc

INCLUDEPATH += $$(OMNIBUS_HOME)/INCLUDE
LIBS += -lqscintilla2
LIBS += -l$$(OMNIBUS_HOME)/LIB/BTI1553
LIBS += -l$$(OMNIBUS_HOME)/LIB/BTICARD
