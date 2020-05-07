cmake_minimum_required(VERSION 3.6)
project(Logcpp41)

set(CMAKE_CXX_STANDARD 14)

#set(INC_DIR /home/wenghui/ClionProjects/Logcpp41/src/include)
set(LINK_DIR /home/wenghui/ClionProjects/Logcpp41/src/lib)
#message(${INC_DIR})

include_directories(${INC_DIR})
link_directories(${LINK_DIR})


add_executable(Logcpp41 main.cpp log.cpp log.h  utils.h thread.h time.h thread.cpp utils_inc.h time.cpp utils.cpp  file.h file.cpp logapi.cpp logapi.h)

#aux_source_directory(. SRC_LIST)
#add_library(Logcpp STATIC ${SRC_LIST}) #STATIC or SHARED

target_link_libraries(Logcpp41 libpthread.so)
