cmake_minimum_required(VERSION 3.16)
project(dde-phone-notify-plugin LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 COMPONENTS Widgets Core REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(DdeDockInterface REQUIRED dde-dock)

add_library(dde-phone-notify-plugin SHARED
    phonenotifyplugin.cpp
    phonenotifywidget.cpp
)

set_target_properties(dde-phone-notify-plugin PROPERTIES
    OUTPUT_NAME "dde-phone-notify-plugin"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/plugins"
)

target_include_directories(dde-phone-notify-plugin PRIVATE
    ${DdeDockInterface_INCLUDE_DIRS}
)

target_link_libraries(dde-phone-notify-plugin PRIVATE
    Qt6::Widgets
    Qt6::Core
)

install(TARGETS dde-phone-notify-plugin
    LIBRARY DESTINATION lib/dde-dock/plugins
)
