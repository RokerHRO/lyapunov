set(FLTK_SKIP_OPENGL TRUE)
set(FLTK_SKIP_FORMS TRUE)
set(FLTK_SKIP_IMAGES TRUE)
set(FLTK_SKIP_FLUID TRUE)
find_package(FLTK REQUIRED)

add_executable(lyapunov-fltk main.cc)
target_include_directories(lyapunov-fltk PRIVATE ${PROJECT_SOURCE_DIR} ${FLTK_INCLUDE_DIR})
target_link_libraries(lyapunov-fltk PRIVATE lyapunovlib ${FLTK_LIBRARIES})
