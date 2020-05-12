cmake_minimum_required(VERSION 3.6)
project(Logcpp)

set(CMAKE_CXX_STANDARD 14)

#add_executable(Logcpp41 main.cpp log.cpp log.h  utils.h thread.h time.h thread.cpp utils_inc.h time.cpp utils.cpp  file.h file.cpp logapi.cpp logapi.h)

aux_source_directory(. SRC_LIST)
message (${SRC_LIST})
add_library(Logcpp STATIC ${SRC_LIST}) #STATIC or SHARED


target_link_libraries(Logcpp libpthread.so)
