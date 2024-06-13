project(Client)
cmake_minimum_required(VERSION 2.8)

enable_language(CXX)
add_definitions(-DUNICODE -D_UNICODE -DWIN32 -D_SCL_SECURE_NO_WARNINGS -D_CRT_SECURE_NO_WARNINGS)


if (NOT DEFINED SPO_BUILD_PATH)
	SET(SPO_BUILD_PATH ${PROJECT_BINARY_DIR})
endif()

#SET(SERVERS_FILES ${SPO_BUILD_PATH}/TLB)

SET (CMAKE_RUNTIME_OUTPUT_DIRECTORY ${SPO_BUILD_PATH}/bin) 
SET (CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${SPO_BUILD_PATH}/lib)
SET (CMAKE_LIBRARY_OUTPUT_DIRECTORY ${SPO_BUILD_PATH}/lib)

include_directories(${Boost_INCLUDE_DIRS}  $ENV{LOKI_HOME}/include)# ${SERVERS_FILES})

find_package (Qt5Core)
find_package (Qt5Network)
find_package (Qt5Gui)
find_package (Qt5Script)
find_package (Qt5ScriptTools)
find_package (Qt5SQL)
find_package (Qt5PrintSupport)

SET(CMAKE_AUTOMOC ON)

include_directories(${Qt5Core_INCLUDES})
include_directories(${Qt5Gui_INCLUDES})
include_directories(${Qt5Widgets_INCLUDES})
include_directories(${Qt5SQL_INCLUDES})
include_directories(${Qt5Script_INCLUDES})
include_directories(${Qt5PrintSupport_INCLUDES})
include_directories(${QT_QTSCRIPTTOOLS_INCLUDE_DIR})

#target_link_libraries(${QT_QTSCRIPTTOOLS_LIBRARY})

#include (${QT_USE_FILE})

include ("recurse_source_find.txt")
build_project_recursively("*.h;*.hpp;*.cpp;*.c" "./")

add_definitions(${Qt5Core_DEFINITIONS})
add_definitions(${Qt5Widgets_DEFINITIONS})
add_definitions(${Qt5SQL_DEFINITIONS})
add_definitions(-DLOKI_CLASS_LEVEL_THREADING -DWINDOWS -D_WINDOWS)
add_definitions(-DWIN32_LEAN_AND_MEAN)
add_definitions(-DNOMINMAX)

SET(RPC_SOURCES 		${PROJECT_SOURCE_DIR}/../ServerSide/Server/Srv1/comapp1_rpc.h
						${PROJECT_SOURCE_DIR}/../ServerSide/Server/Srv1/comapp1_rpc.cpp
						${PROJECT_SOURCE_DIR}/../ServerSide/Server/Srv2/comapp2_rpc.h
						${PROJECT_SOURCE_DIR}/../ServerSide/Server/Srv2/comapp2_rpc.cpp
						${PROJECT_SOURCE_DIR}/../ServerSide/Server/FrameSrv/comappFrame_rpc.h
						${PROJECT_SOURCE_DIR}/../ServerSide/Server/FrameSrv/comappFrame_rpc.cpp
						${PROJECT_SOURCE_DIR}/../ServerSide/Server/KPA_MCH1/kpa_mch1_rpc.h
						${PROJECT_SOURCE_DIR}/../ServerSide/Server/KPA_MCH1/kpa_mch1_rpc.cpp
						${PROJECT_SOURCE_DIR}/../ServerSide/Server/KPA_MCH2/kpa_mch2_rpc.h
						${PROJECT_SOURCE_DIR}/../ServerSide/Server/KPA_MCH2/kpa_mch2_rpc.cpp
						${PROJECT_SOURCE_DIR}/../ServerSide/Server/TEST1003srv/test1003srv_rpc.h
						${PROJECT_SOURCE_DIR}/../ServerSide/Server/TEST1003srv/test1003srv_rpc.cpp
						${PROJECT_SOURCE_DIR}/../ServerSide/Server/PK_SEP/pk_sep_rpc.h
						${PROJECT_SOURCE_DIR}/../ServerSide/Server/PK_SEP/pk_sep_rpc.cpp

						${PROJECT_SOURCE_DIR}/../ServerSide/Server/ASN/asn_server_rpc.h
						${PROJECT_SOURCE_DIR}/../ServerSide/Server/ASN/asn_server_rpc.cpp
						${PROJECT_SOURCE_DIR}/../ServerSide/Server/KPRDM/kprdm_server_rpc.h
						${PROJECT_SOURCE_DIR}/../ServerSide/Server/KPRDM/kprdm_server_rpc.cpp
						${PROJECT_SOURCE_DIR}/../ServerSide/Server/mbk04/mbk04_rpc.h
						${PROJECT_SOURCE_DIR}/../ServerSide/Server/mbk04/mbk04_rpc.cpp
						${PROJECT_SOURCE_DIR}/../ServerSide/Server/mbk02/mbk02_rpc.h
						${PROJECT_SOURCE_DIR}/../ServerSide/Server/mbk02/mbk02_rpc.cpp
						${PROJECT_SOURCE_DIR}/../ServerSide/Server/KsoiBkoi1/bkoi1_rpc.h
						${PROJECT_SOURCE_DIR}/../ServerSide/Server/KsoiBkoi1/bkoi1_rpc.cpp
						${PROJECT_SOURCE_DIR}/../ServerSide/Server/KsoiBkoi2/bkoi2_rpc.h
						${PROJECT_SOURCE_DIR}/../ServerSide/Server/KsoiBkoi2/bkoi2_rpc.cpp
						${PROJECT_SOURCE_DIR}/../ServerSide/Server/KsoiBkoi3/bkoi3_rpc.h
						${PROJECT_SOURCE_DIR}/../ServerSide/Server/KsoiBkoi3/bkoi3_rpc.cpp
						${PROJECT_SOURCE_DIR}/../ServerSide/COMMonitor/monitor_rpc.h
			            ${PROJECT_SOURCE_DIR}/../ServerSide/COMMonitor/monitor_rpc.cpp
						${PROJECT_SOURCE_DIR}/client_kika_socket_rpc.h
						${PROJECT_SOURCE_DIR}/client_kika_socket_rpc.cpp
					)

#SET(SERVERS_SOURCES ${SERVERS_FILES}/common.cpp ${SERVERS_FILES}/comapp1.cpp ${SERVERS_FILES}/comapp2.cpp ${SERVERS_FILES}/mbk04.cpp ${SERVERS_FILES}/comappFrame.cpp ${SERVERS_FILES}/kpa_mch2.cpp)
#SET(SERVERS_HEADERS ${SERVERS_FILES}/common.h ${SERVERS_FILES}/comapp1.h ${SERVERS_FILES}/comapp2.h ${SERVERS_FILES}/mbk04.h ${SERVERS_FILES}/comappFrame.h ${SERVERS_FILES}/kpa_mch2.h)
	
SET(CLIENT_SOURCES client_options.cpp main.cpp MKPA_state.cpp AppServer.cpp)
SET(CLIENT_HEADERS client_options.h scriptExecutor.h MKPA_state.h AppServer.h log_message.hpp logindialog.h qtservice.h qtservice_p.h scriptExecutor.h)
ADD_CLIENT_COMPONENTS(additional_thread common_functions common_widgets DBMS delegates Ibep js_description logs main_page mod_testing 
                              pages searchwindow start_image tmp xmlreader)

include_directories( ${CLIENT_COMPONENTS_INCLUDE} ${PROJECT_BINARY_DIR}	${PROJECT_SOURCE_DIR} ${PROJECT_SOURCE_DIR}/../vendor/breakpad/src ${PROJECT_SOURCE_DIR}/../vendor/QScintilla/core/Qt4 ${PROJECT_SOURCE_DIR}/../lib/mongo_ctrl ${PROJECT_SOURCE_DIR}/../lib/mongo_ctrl_v3 ${PROJECT_SOURCE_DIR}/../lib/db_ctrl ${PROJECT_SOURCE_DIR}/../lib/socket_rpc/include ${PROJECT_SOURCE_DIR}/../lib/common_functions)
###
#if (NOT CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
#    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -Werror")
#endif()
find_package(libmongocxx REQUIRED)
include_directories(${LIBMONGOCXX_INCLUDE_DIRS})
###


link_directories(${QT_LIBRARY_DIR} ${Boost_LIBRARY_DIRS} $ENV{MONGO_HOME}/lib ${PROJECT_SOURCE_DIR}/../vendor/breakpad/src/client/windows/${CMAKE_BUILD_TYPE}/lib ${PROJECT_SOURCE_DIR}/../vendor/crashlib ${SPO_BUILD_PATH}/qscintilla ${CMAKE_LIBRARY_OUTPUT_DIRECTORY})

#qt4_wrap_cpp (MOC_SOURCES  ${CLIENT_COMPONENTS_SOURCES} ${CLIENT_HEADERS} ${SERVERS_HEADERS})

QT5_ADD_RESOURCES(CONFIG_RESOURCES configdialog.qrc)

#set_source_files_properties({SERVERS_SOURCES}  ${SERVERS_HEADERS} PROPERTIES GENERATED TRUE)

add_executable(client WIN32 ${RPC_SOURCES} ${CLIENT_COMPONENTS_SOURCES}  ${CONFIG_RESOURCES} ${CLIENT_SOURCES} ${CLIENT_HEADERS})

set_target_properties(client PROPERTIES COMPILE_FLAGS "/MP /EHa /Zc:wchar_t /wd\"4503\"" )
target_link_libraries (client ${QT_LIBRARIES} ${Boost_LIBRARIES} socket_rpc common.lib crash_generation_client.lib exception_handler.lib qscintilla ws2_32 mongo_controller_v3  db_ctrl ${LIBMONGOCXX_LIBRARIES})#logging.lib)

qt5_use_modules(client Core Widgets Gui Network Sql Script ScriptTools PrintSupport)

ADD_CUSTOM_COMMAND(TARGET client
	PRE_BUILD
	COMMAND rpc_parser ${PROJECT_SOURCE_DIR}/AppServer.h ${PROJECT_SOURCE_DIR} client_kika
)