cmake_minimum_required(VERSION 3.21)

project(BloxBackClient VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)

find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets)

set(BLOXBACK_SOURCES
    src/main.cpp
    src/Theme.h
    src/Theme.cpp
    src/I18n.h
    src/I18n.cpp
    src/Store.h
    src/Store.cpp
    src/Widgets.h
    src/Widgets.cpp
    src/Dialogs.h
    src/Dialogs.cpp
    src/AuthWindow.h
    src/AuthWindow.cpp
    src/Pages.h
    src/Pages.cpp
    src/SocialPages.cpp
    src/SettingsPage.cpp
    src/MainWindow.h
    src/MainWindow.cpp
    resources.qrc
)

qt_add_executable(BloxBackClient
    WIN32
    ${BLOXBACK_SOURCES}
)

set_target_properties(BloxBackClient PROPERTIES
    OUTPUT_NAME "BloxBack"
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE FALSE
)

target_link_libraries(BloxBackClient PRIVATE Qt6::Widgets)

target_compile_definitions(BloxBackClient PRIVATE
    BLOXBACK_VERSION="1.0.0"
    BLOXBACK_BUILD_LABEL="PRERELEASE BUILD v1"
)

if(MSVC)
    target_compile_options(BloxBackClient PRIVATE /W3 /utf-8 /permissive-)
    target_compile_definitions(BloxBackClient PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN _CRT_SECURE_NO_WARNINGS)
else()
    target_compile_options(BloxBackClient PRIVATE -Wall -Wextra -Wno-unused-parameter)
endif()

if(WIN32)
    configure_file(packaging/app.rc.in "${CMAKE_BINARY_DIR}/app.rc" @ONLY)
    target_sources(BloxBackClient PRIVATE "${CMAKE_BINARY_DIR}/app.rc")
endif()

include(GNUInstallDirs)

install(TARGETS BloxBackClient
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

install(FILES "assets/images/logo.png"
    DESTINATION "${CMAKE_INSTALL_DATADIR}/icons/hicolor/512x512/apps"
    RENAME "bloxback.png"
)

install(FILES "packaging/bloxback.desktop"
    DESTINATION "${CMAKE_INSTALL_DATADIR}/applications"
)

install(FILES README.md LICENSE
    DESTINATION "${CMAKE_INSTALL_DATADIR}/doc/bloxback-client"
)

install(FILES assets/fonts/OFL.txt
    DESTINATION "${CMAKE_INSTALL_DATADIR}/doc/bloxback-client"
    RENAME OFL-SourceSans3.txt
)
