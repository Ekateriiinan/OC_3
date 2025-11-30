cmake_minimum_required(VERSION 3.10)
project(ProcessCommunication)

set(CMAKE_CXX_STANDARD 11)

if(WIN32)
    add_executable(parent parent.cpp common.cpp)
    add_executable(child child.cpp common.cpp)
else()
    add_executable(parent parent.cpp common.cpp)
    add_executable(child child.cpp common.cpp)
    target_link_libraries(parent pthread rt)
    target_link_libraries(child pthread rt)
endif()