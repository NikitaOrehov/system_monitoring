cmake_minimum_required(VERSION 3.20)
project(server CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(nlohmann_json INTERFACE)
target_include_directories(nlohmann_json INTERFACE lib/nlohmann/include)

add_library(httplib INTERFACE)
target_include_directories(httplib INTERFACE lib/httplib)

add_executable(server
    src/main.cpp
    src/Collector.cpp
    src/HTTPServer.cpp
)

target_include_directories(server PRIVATE ${PROJECT_SOURCE_DIR}/include)
target_link_libraries(server PRIVATE httplib nlohmann_json pthread)

if(UNIX)
    target_compile_options(server PRIVATE -Wall -Wextra -O2)
endif()