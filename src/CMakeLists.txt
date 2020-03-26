cmake_minimum_required(VERSION 3.14)
project(log318)

set(CMAKE_CXX_STANDARD 14)

set(INC_DIR /home/wenghui/ClionProjects/log318/include)
set(LINK_DIR /home/wenghui/ClionProjects/log318/lib)
message(${INC_DIR})

include_directories(${INC_DIR})
link_directories(${LINK_DIR})

add_executable(log318 main.cpp log.cpp log.h asldef.h utils.h thread.h time.h thread.cpp utils_inc.h time.cpp utils.cpp config_file.h config_file.cpp flags.h flags.cpp file.h file.cpp text.h text.cpp)

target_link_libraries(log318 libyaml-cpp.a libpthread.so)
