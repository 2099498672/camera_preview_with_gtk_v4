cmake_minimum_required(VERSION 3.10)
project(camera_preview LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(PkgConfig REQUIRED)
pkg_check_modules(GTKMM REQUIRED gtkmm-3.0 cairomm-1.0)

add_executable(camera_preview
    main.cpp
    main_window.cpp
    preview_window.cpp
    v4l2_capture_image.cpp
    capture_worker.cpp
    camera_info_v4.cpp
)

target_include_directories(camera_preview PRIVATE ${GTKMM_INCLUDE_DIRS})
target_link_libraries(camera_preview ${GTKMM_LIBRARIES} pthread)
add_definitions(${GTKMM_CFLAGS_OTHER})
