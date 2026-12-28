cmake_minimum_required(VERSION 3.20)

project(lyapunov VERSION 2.0.0 LANGUAGES CXX)

# Default to Release build if no build type is specified.
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

if(NOT (WIN32 AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU"))
    find_package(OpenMP REQUIRED)
endif()

if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra)
endif()

set(CMAKE_CXX_FLAGS_DEBUG "-ggdb")

option(LYAPUNOV_BUILD_FLTK_GUI "Build the optional FLTK preview GUI" OFF)

if(WIN32 AND NOT MSVC)
    # Statically link GCC's standard libraries, but allow shared runtimes such as OpenMP.
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -static-libgcc -static-libstdc++")

    # Prefer static variations (.a) over dynamic (.dll.a) when finding third-party libraries
    set(CMAKE_FIND_LIBRARY_SUFFIXES ".a")
    set(BUILD_SHARED_LIBS OFF)
endif()

# The library with the fractal computation, usable by the CLI and by GUI programs.
add_library(lyapunovlib STATIC
        fractal_params.cc
        fractal_type.cc
        grid.cc
        file_writer.cc
        render.cc
        draw-rgb.cc
        fonts/fonts.cc
        fractal_params.hh
        fractal_type.hh
        grid.hh
        file_writer.hh
        render.hh
        render.hxx
        draw.hh
        draw.hxx
        rgb.hh
        string_case.hh)
target_include_directories(lyapunovlib PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/lyapunov>)
set_target_properties(lyapunovlib PROPERTIES EXPORT_NAME lyapunovlib)

add_executable(lyapunov lyapunov.cc)
target_link_libraries(lyapunov PRIVATE lyapunovlib)

if(WIN32 AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    target_compile_options(lyapunovlib PRIVATE -fopenmp)
    target_link_options(lyapunovlib INTERFACE -fopenmp)
else()
    target_link_libraries(lyapunovlib PUBLIC OpenMP::OpenMP_CXX)
endif()

add_executable(gen-ab-sequences gen-ab-sequences.cc)

add_executable(gen_zoom gen_zoom.cc)

add_executable(gen_poses gen_poses.cc)
target_link_libraries(gen_poses PRIVATE lyapunovlib)

add_executable(generate_font generate_font.cc)

add_executable(lissa_overview lissajous.cc lissa_overview.cc)

if(LYAPUNOV_BUILD_FLTK_GUI)
    add_subdirectory(gui/fltk)
endif()

install(TARGETS lyapunov gen_zoom gen-ab-sequences gen_poses generate_font lissa_overview
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

# The library for external consumers (e.g. GUI programs): static archive
# plus the public headers (the *.hxx template definitions are internal).
install(TARGETS lyapunovlib
    EXPORT LyapunovTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    COMPONENT Development)
install(FILES fractal_params.hh fractal_type.hh grid.hh file_writer.hh
        render.hh draw.hh rgb.hh
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/lyapunov
        COMPONENT Development)

set(LYAPUNOV_CMAKE_INSTALL_DIR "${CMAKE_INSTALL_LIBDIR}/cmake/Lyapunov")
configure_package_config_file(
    cmake/LyapunovConfig.cmake.in
    "${CMAKE_CURRENT_BINARY_DIR}/LyapunovConfig.cmake"
    INSTALL_DESTINATION "${LYAPUNOV_CMAKE_INSTALL_DIR}")
write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/LyapunovConfigVersion.cmake"
    VERSION "${PROJECT_VERSION}"
    COMPATIBILITY SameMajorVersion)
install(EXPORT LyapunovTargets
    FILE LyapunovTargets.cmake
    NAMESPACE Lyapunov::
    DESTINATION "${LYAPUNOV_CMAKE_INSTALL_DIR}"
    COMPONENT Development)
install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/LyapunovConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/LyapunovConfigVersion.cmake"
    DESTINATION "${LYAPUNOV_CMAKE_INSTALL_DIR}"
    COMPONENT Development)
