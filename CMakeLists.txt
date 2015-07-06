project(Client)
cmake_minimum_required(VERSION 2.8)

enable_language(CXX)
add_definitions(-DUNICODE -D_UNICODE -DWIN32 -D_SCL_SECURE_NO_WARNINGS -D_CRT_SECURE_NO_WARNINGS)

SET (CMAKE_RUNTIME_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/bin) 
SET (CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/lib)
SET (CMAKE_LIBRARY_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/lib)

set (Boost_USE_STATIC_LIBS ON)
set (Boost_USE_MULTITHREADED ON)
find_package (Boost 1.47.0 REQUIRED)

include_directories(${Boost_INCLUDE_DIRS} $ENV{LOKI_HOME}/include ${PROJECT_BINARY_DIR})

find_package (Qt4 COMPONENTS QtCore QtNetwork QtGui QtScript QtScriptTools QtSQL QAxContainer QAxServer REQUIRED)
include (${QT_USE_FILE})

include ("recurse_source_find.txt")
build_project_recursively("*.h;*.hpp;*.cpp;*.c" "./")

add_definitions(-DLOKI_CLASS_LEVEL_THREADING -DWINDOWS -D_WINDOWS)

SET(SOURCES comapp1.cpp comapp2.cpp comappFrame.cpp common.cpp kpa_mch2.cpp)
SET(HEADERS comapp1.h comapp2.h comappFrame.h common.h kpa_mch2.h)

SET(CLIENT_SOURCES client_options.cpp main.cpp MKPA_state.cpp AppServer.cpp qtservice.cpp qtservice_win.cpp)
SET(CLIENT_HEADERS client_options.h scriptExecutor.h MKPA_state.h AppServer.h log_message.hpp logindialog.h qtservice.h qtservice_p.h scriptExecutor.h)
ADD_CLIENT_COMPONENTS(additional_thread common_functions common_widgets DBMS delegates Ibep js_description logs main_page mod_testing 
                              pages searchwindow start_image tmp xmlreader)

include_directories(${CLIENT_COMPONENTS_INCLUDE} ${PROJECT_BINARY_DIR}	${PROJECT_SOURCE_DIR} ${PROJECT_SOURCE_DIR}/../vendor/breakpad/src ${PROJECT_SOURCE_DIR}/../vendor/QScintilla/Qt4)
link_directories(${QT_LIBRARY_DIR} ${Boost_LIBRARY_DIRS} ${PROJECT_SOURCE_DIR}/../vendor/breakpad/src/client/windows/${CMAKE_BUILD_TYPE}/lib ${PROJECT_SOURCE_DIR}/../vendor/crashlib)

qt4_wrap_cpp (MOC_SOURCES  ${CLIENT_COMPONENTS_SOURCES} ${CLIENT_HEADERS} ${HEADERS})
QT4_GENERATE_MOC(qtservice.cpp qtservice.moc)
QT4_GENERATE_MOC(qtservice_win.cpp qtservice_win.moc)
QT4_ADD_RESOURCES(CONFIG_RESOURCES configdialog.qrc)

add_executable(client WIN32 ${SOURCES} ${HEADERS} ${MOC_SOURCES} ${CLIENT_COMPONENTS_SOURCES}  ${CONFIG_RESOURCES} ${CLIENT_SOURCES} ${CLIENT_HEADERS} qtservice.moc qtservice_win.moc)
set_target_properties(client PROPERTIES COMPILE_FLAGS "/MP /EHa /Zc:wchar_t- /wd\"4503\"" )
target_link_libraries (client ${QT_LIBRARIES} ${Boost_LIBRARIES} common.lib crash_generation_client.lib exception_handler.lib qscintilla2 ws2_32 logging.lib)

set_source_files_properties(comapp1.h comapp1.cpp comapp2.h comapp2.cpp comappFrame.h comappFrame.cpp common.h common.cpp kpa_mch2.h kpa_mch2.cpp PROPERTIES GENERATED TRUE)

add_custom_command(OUTPUT ${COMMON_PR_DIR}\\comapp1.cpp ${COMMON_PR_DIR}\\comapp1.h ${COMMON_PR_DIR}\\comapp2.cpp ${COMMON_PR_DIR}\\comapp2.h
									 COMMAND copy ARGS ${COMMON_PR_DIR}\\ServerSide\\Build\\TLB\\comapp1.cpp 		${COMMON_PR_DIR}\\comapp1.cpp
									 COMMAND copy ARGS ${COMMON_PR_DIR}\\ServerSide\\Build\\TLB\\comapp1.h 			${COMMON_PR_DIR}\\comapp1.h
                   					 COMMAND copy ARGS ${COMMON_PR_DIR}\\ServerSide\\Build\\TLB\\comapp2.cpp 		${COMMON_PR_DIR}\\comapp2.cpp
									 COMMAND copy ARGS ${COMMON_PR_DIR}\\ServerSide\\Build\\TLB\\comapp2.h 			${COMMON_PR_DIR}\\comapp2.h)