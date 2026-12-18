cmake_minimum_required(VERSION 3.20)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(lyapunov-fltk LANGUAGES CXX)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(TARGET lyapunovlib)
    set(LYAPUNOV_TARGET lyapunovlib)
else()
    find_package(Lyapunov CONFIG REQUIRED)
    set(LYAPUNOV_TARGET Lyapunov::lyapunovlib)
endif()

set(FLTK_SKIP_OPENGL TRUE)
set(FLTK_SKIP_FORMS TRUE)
set(FLTK_SKIP_IMAGES TRUE)
set(FLTK_SKIP_FLUID TRUE)
find_package(FLTK REQUIRED)

add_executable(lyapunov-fltk main.cc)
if(FLTK_INCLUDE_DIRS)
    target_include_directories(lyapunov-fltk PRIVATE ${FLTK_INCLUDE_DIRS})
else()
    target_include_directories(lyapunov-fltk PRIVATE ${FLTK_INCLUDE_DIR})
endif()
target_link_libraries(lyapunov-fltk PRIVATE ${LYAPUNOV_TARGET} ${FLTK_LIBRARIES})
