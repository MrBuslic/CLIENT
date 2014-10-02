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

find_package (Qt4 COMPONENTS QtCore QtGui QtScript QtScriptTools QtSQL QAxContainer REQUIRED)
include (${QT_USE_FILE})

include ("recurse_source_find.txt")
build_project_recursively("*.h;*.hpp;*.cpp;*.c" "./")

add_definitions(-DLOKI_CLASS_LEVEL_THREADING -DWINDOWS -D_WINDOWS)

SET(SOURCES comapp1.cpp comapp2.cpp)
SET(HEADERS comapp1.h comapp2.h)

SET(CLIENT_SOURCES client_options.cpp main.cpp MKPA_state.cpp)
SET(CLIENT_HEADERS client_options.h scriptExecutor.h MKPA_state.h AppServer.h)
ADD_CLIENT_COMPONENTS(additional_thread common_functions common_widgets DBMS delegates js_description logs main_page mod_testing monitor 
                              pages searchwindow start_image tmp xmlreader)

include_directories(${CLIENT_COMPONENTS_INCLUDE} ${PROJECT_BINARY_DIR}	${PROJECT_SOURCE_DIR})

qt4_wrap_cpp (MOC_SOURCES  ${CLIENT_COMPONENTS_SOURCES} ${CLIENT_HEADERS})

add_executable(client WIN32 ${SOURCES} ${HEADERS} ${MOC_SOURCES} ${CLIENT_COMPONENTS_SOURCES} ${CLIENT_SOURCES} ${CLIENT_HEADERS})
target_link_libraries (client ${QT_LIBRARIES} ${Boost_LIBRARIES})

set_source_files_properties(comapp1.h comapp1.cpp comapp2.h comapp2.cpp comapp3.h comapp3.cpp kpa_mch2.h kpa_mch2.cpp bto_srv.h bto_srv.cpp PROPERTIES GENERATED TRUE)

add_custom_command(OUTPUT ${COMMON_PR_DIR}\\comapp1.cpp ${COMMON_PR_DIR}\\comapp1.h ${COMMON_PR_DIR}\\comapp2.cpp ${COMMON_PR_DIR}\\comapp2.h
									 COMMAND copy ARGS ${COMMON_PR_DIR}\\ServerSide\\Build\\TLB\\comapp1.cpp 		${COMMON_PR_DIR}\\comapp1.cpp
									 COMMAND copy ARGS ${COMMON_PR_DIR}\\ServerSide\\Build\\TLB\\comapp1.h 			${COMMON_PR_DIR}\\comapp1.h
                   COMMAND copy ARGS ${COMMON_PR_DIR}\\ServerSide\\Build\\TLB\\comapp2.cpp 		${COMMON_PR_DIR}\\comapp2.cpp
									 COMMAND copy ARGS ${COMMON_PR_DIR}\\ServerSide\\Build\\TLB\\comapp2.h 			${COMMON_PR_DIR}\\comapp2.h)