cmake_minimum_required(VERSION 3.31)
project(Notes_Manager)

set(CMAKE_CXX_STANDARD 20)

set(CMAKE_PREFIX_PATH "/opt/homebrew/opt/qt")

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_executable(Notes_Manager main.cpp)

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    target_compile_options(Notes_Manager PRIVATE -fexec-charset=UTF-8 -finput-charset=UTF-8)
elseif(MSVC)
    target_compile_options(Notes_Manager PRIVATE /utf-8)
endif()



include_directories(/opt/homebrew/Cellar/nlohmann-json/3.12.0/include)

target_link_libraries(Notes_Manager PRIVATE Qt6::Widgets)