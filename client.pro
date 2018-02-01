TEMPLATE = app

QT += core
QT += script
QT += gui
QT += scripttools
QT += sql
QT += network

CONFIG += qaxcontainer qaxserver

win32-msvc* {
    QMAKE_CXXFLAGS += /Od /MP 
}

DEFINES += _UNICODE
DEFINES += _SCL_SECURE_NO_WARNINGS
DEFINES += _CRT_SECURE_NO_WARNINGS


HEADERS  = 	AppServer.h \
			comapp1.h \
			comapp2.h \
			comappFrame.h \
			log_message.hpp \
			kpa_mch2.h \
			common.h \
			MKPA_state.h \
			additional_thread/itc_object.h \
			additional_thread/exec_thread.h \
			additional_thread/srvcontroller.h \
			additional_thread/exec_params.h \
			additional_thread/monitor_thread.h \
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
			xmlreader/bitStrVal.h \
			logindialog.h \
			logs/FilterText.hpp \
			logs/strtk.hpp \
			../ServerSide/src/qtservice/qtservice.h \
			../ServerSide/src/qtservice/qtservice_p.h \
			Ibep/IbepClass.h \
			Ibep/MyTcpController.hpp \
			Ibep/IbepController.hpp \
			Ibep/UIController.hpp \
			Ibep/NewIbepController.h \
			Ibep/NewUIController.h \
			Ibep/Old_ibep_controller.h \
			Ibep/Old_UIController.h
				
SOURCES  = 	main.cpp \
			AppServer.cpp \
			comapp1.cpp \
			comapp2.cpp \
			comappFrame.cpp \
			kpa_mch2.cpp \
			common.cpp \
			MKPA_state.cpp \
			additional_thread/itc_object.cpp \
			additional_thread/exec_thread.cpp \
			additional_thread/srvcontroller.cpp \
			additional_thread/monitor_thread.cpp \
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
			client_options.cpp \
			common_widgets/QtCheckHeaderView.cpp \
			common_widgets/rowDDTableView.cpp \
			../ServerSide/src/qtservice/qtservice.cpp \
			../ServerSide/src/qtservice/qtservice_win.cpp \
			Ibep/IbepClass.cpp \
  		Ibep/NewIbepController.cpp \
  		Ibep/NewUIController.cpp \
  		Ibep/Old_ibep_controller.cpp \
  		Ibep/Old_UIController.cpp

RESOURCES   += configdialog.qrc
INCLUDEPATH += ../vendor/QScintilla/Qt4
INCLUDEPATH += ../vendor/breakpad/src
INCLUDEPATH += $$(BOOST_HOME)
INCLUDEPATH += $$(LOKI_HOME)/include

RC_FILE = icon.rc

LIBS += -lqscintilla2
LIBS += -L"$$(BOOST_HOME)/stage/lib"
LIBS += -L"$$_PRO_FILE_PWD_/../vendor/breakpad/src/client/windows/Debug/lib"
LIBS += -lcommon
LIBS += -lcrash_generation_client
LIBS += -lexception_handler
LIBS += -lws2_32
LIBS += -l"$$_PRO_FILE_PWD_/../vendor/crashlib/logging"
