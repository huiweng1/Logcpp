cmake_minimum_required(VERSION 3.14)
project(Logcpp)

set(CMAKE_CXX_STANDARD 14)

set(INC_DIR /home/wenghui/ClionProjects/Logcpp/src/include)
set(LINK_DIR /home/wenghui/ClionProjects/Logcpp/src/lib)
message(${INC_DIR})

include_directories(${INC_DIR})
link_directories(${LINK_DIR})

add_executable(Logcpp main.cpp log.cpp log.h asldef.h utils.h thread.h time.h thread.cpp utils_inc.h time.cpp utils.cpp config_file.h config_file.cpp flags.h flags.cpp file.h file.cpp logapi.cpp logapi.h)

target_link_libraries(Logcpp libyaml-cpp.a libpthread.so)
