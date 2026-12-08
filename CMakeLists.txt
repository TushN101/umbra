cmake_minimum_required(VERSION 3.16)

project(Umbra VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(UMBRA_ENABLE_LTO "Enable Link-Time Optimization for Release builds" ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

set(UMBRA_SOURCES
    main.cpp
    src/theme.h
    src/icons.h
    src/icons.cpp
    src/canvas.h
    src/canvas.cpp
    src/color_popover.h
    src/color_popover.cpp
    src/floating_dock.h
    src/floating_dock.cpp
    src/hud_toast.h
    src/hud_toast.cpp
    src/context_menu.h
    src/context_menu.cpp
    src/umbra.h
    src/umbra.cpp
    src/icons.qrc
)

if(WIN32 AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/packaging/umbra.rc")
    list(APPEND UMBRA_SOURCES packaging/umbra.rc)
endif()

if(QT_VERSION_MAJOR GREATER_EQUAL 6)
    qt_add_executable(Umbra
        MANUAL_FINALIZATION
        ${UMBRA_SOURCES}
    )
else()
    add_executable(Umbra ${UMBRA_SOURCES})
endif()

target_include_directories(Umbra PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

target_compile_definitions(Umbra PRIVATE
    UMBRA_VERSION_STRING="${PROJECT_VERSION}"
    QT_NO_CAST_FROM_ASCII
)

target_link_libraries(Umbra PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)

# Compiler warnings & lean Release codegen for minimal binary size
if(MSVC)
    target_compile_options(Umbra PRIVATE
        /W4
        /permissive-
        /utf-8
        $<$<CONFIG:Release>:/O2 /Gy /Gw>
    )
    target_link_options(Umbra PRIVATE
        $<$<CONFIG:Release>:/OPT:REF /OPT:ICF>
    )
else()
    target_compile_options(Umbra PRIVATE
        -Wall
        -Wextra
        -Wpedantic
        $<$<CONFIG:Release>:-O2 -ffunction-sections -fdata-sections -fvisibility=hidden>
    )
    if(UNIX AND NOT APPLE)
        target_link_options(Umbra PRIVATE
            $<$<CONFIG:Release>:-Wl,--gc-sections -Wl,--as-needed>
        )
    endif()
endif()

# Enable LTO/IPO safely when supported by the toolchain
if(UMBRA_ENABLE_LTO)
    include(CheckIPOSupported)
    check_ipo_supported(RESULT UMBRA_IPO_SUPPORTED OUTPUT UMBRA_IPO_ERROR)
    if(UMBRA_IPO_SUPPORTED)
        set_target_properties(Umbra PROPERTIES
            INTERPROCEDURAL_OPTIMIZATION_RELEASE TRUE
            INTERPROCEDURAL_OPTIMIZATION_MINSIZEREL TRUE
        )
    endif()
endif()

if(QT_VERSION VERSION_LESS 6.1.0)
    set(BUNDLE_ID_OPTION MACOSX_BUNDLE_GUI_IDENTIFIER com.norzoman.Umbra)
endif()

set_target_properties(Umbra PROPERTIES
    ${BUNDLE_ID_OPTION}
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

include(GNUInstallDirs)

install(TARGETS Umbra
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

if(UNIX AND NOT APPLE)
    install(FILES packaging/umbra.desktop
        DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/applications
    )
    install(FILES packaging/icons/umbra.png
        DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/icons/hicolor/256x256/apps
    )
endif()

if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(Umbra)
endif()
