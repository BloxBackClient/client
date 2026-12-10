cmake_minimum_required(VERSION 3.21)

project(BloxBackClient VERSION 1.0.2 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_C_STANDARD 99)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)

find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets)

# Embedded Lua 5.4 interpreter (MIT) used by the BloxBack engine.
set(LUA_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/lua")
file(GLOB LUA_SOURCES CONFIGURE_DEPENDS "${LUA_DIR}/*.c")
add_library(bloxback_lua STATIC ${LUA_SOURCES})
target_include_directories(bloxback_lua PUBLIC "${LUA_DIR}")
if(MSVC)
    target_compile_definitions(bloxback_lua PRIVATE _CRT_SECURE_NO_WARNINGS)
    target_compile_options(bloxback_lua PRIVATE /W1)
endif()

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
    src/LuaEngine.h
    src/LuaEngine.cpp
    src/GameView.h
    src/GameView.cpp
    src/GameWindow.h
    src/GameWindow.cpp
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

target_link_libraries(BloxBackClient PRIVATE Qt6::Widgets bloxback_lua)

target_compile_definitions(BloxBackClient PRIVATE
    BLOXBACK_VERSION="1.0.2"
    BLOXBACK_ENGINE_VERSION="1.0.0"
    BLOXBACK_BUILD_LABEL="BUILD v1.0.2"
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
