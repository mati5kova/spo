cmake_minimum_required(VERSION 3.24)
project(sicxe_sim CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(ftxui
    GIT_REPOSITORY https://github.com/ArthurSonzogni/FTXUI
    GIT_TAG v7.0.3
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(ftxui)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS src/*.cpp)
add_executable(sicxe_sim ${SOURCES})
target_include_directories(sicxe_sim PRIVATE inc)
target_link_libraries(sicxe_sim PRIVATE ftxui::screen ftxui::dom ftxui::component)
