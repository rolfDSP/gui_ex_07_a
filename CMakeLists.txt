cmake_minimum_required(VERSION 3.21)

project(WxGuiExample
    VERSION 0.1.0
    DESCRIPTION "Basic wxWidgets (wxFrame) GUI example"
    LANGUAGES CXX)

# Product metadata - used for the .exe version info (res/app.rc)
set(APP_DISPLAY_NAME "wxWidgets GUI Example")
set(APP_PUBLISHER    "WxGuiExample")
set(APP_COPYRIGHT    "(C) 2026")

if(WIN32)
    enable_language(RC)   # icon, manifest and version info (res/app.rc)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ---------------------------------------------------------------------------
# Build configurations: only Debug and Release
# ---------------------------------------------------------------------------
get_property(IS_MULTI_CONFIG GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
if(IS_MULTI_CONFIG)
    set(CMAKE_CONFIGURATION_TYPES "Debug;Release" CACHE STRING "" FORCE)
else()
    if(NOT CMAKE_BUILD_TYPE)
        set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
    endif()
    set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS Debug Release)
endif()

# ---------------------------------------------------------------------------
# Output folder:  <project>/exe/<OSType>/<Debug|Release>
# ---------------------------------------------------------------------------
if(WIN32)
    set(EXE_OS_TYPE "Windows")      # native Windows build or MinGW cross-compile
elseif(UNIX AND NOT APPLE)
    set(EXE_OS_TYPE "Linux")
else()
    set(EXE_OS_TYPE "${CMAKE_SYSTEM_NAME}")
endif()

# A generator expression in the path stops multi-config generators from
# appending their own per-config subfolder.
set(EXE_OUTPUT_DIR "${PROJECT_SOURCE_DIR}/exe/${EXE_OS_TYPE}/$<CONFIG>")

# ---------------------------------------------------------------------------
# wxWidgets
#   Linux:   uses wx-config (e.g. apt install libwxgtk3.2-dev)
#   Windows: MinGW cross-compile from Linux/WSL with a prebuilt wxWidgets
#            that ships a CMake config (see WX_MINGW_ROOT in
#            cmake/mingw-w64-x86_64.cmake)
# ---------------------------------------------------------------------------
if(WIN32)
    find_package(wxWidgets 3.2 CONFIG REQUIRED COMPONENTS core base)
    message(STATUS "Using prebuilt wxWidgets from ${wxWidgets_DIR}")
    set(WX_LIBS wx::core wx::base)

    # The prebuilt wxWidgets may contain only the release build (lib/*/mswu).
    # Its targets still point Debug builds at the debug headers (mswud), so
    # fall back to the release headers. The libraries need no fix: CMake
    # uses the Release libraries automatically when no Debug ones exist.
    get_directory_property(_wx_targets IMPORTED_TARGETS)
    foreach(_tgt IN LISTS _wx_targets)
        if(_tgt MATCHES "^wx::")
            get_target_property(_inc ${_tgt} INTERFACE_INCLUDE_DIRECTORIES)
            if(_inc AND _inc MATCHES "mswu\\$<\\$<CONFIG:Debug>:d>")
                string(REGEX MATCH "[^;]*/mswu" _mswu_dir "${_inc}")
                if(NOT IS_DIRECTORY "${_mswu_dir}d")
                    string(REPLACE "$<$<CONFIG:Debug>:d>" "" _inc "${_inc}")
                    set_target_properties(${_tgt} PROPERTIES INTERFACE_INCLUDE_DIRECTORIES "${_inc}")
                endif()
            endif()
        endif()
    endforeach()
else()
    find_package(wxWidgets 3.0 REQUIRED COMPONENTS core base)
    include(${wxWidgets_USE_FILE})
    set(WX_LIBS ${wxWidgets_LIBRARIES})
endif()

configure_file(res/version.h.in ${CMAKE_BINARY_DIR}/generated/version.h @ONLY)

# ---------------------------------------------------------------------------
# Executable
# ---------------------------------------------------------------------------
set(APP_SOURCES
    src/App.cpp
    src/App.h
    src/MainFrame.cpp
    src/MainFrame.h
    src/KnobDemoDialog.cpp
    src/KnobDemoDialog.h
    # Custom controls
    src/controls/KnobCtrl.cpp
    src/controls/KnobCtrl.h
)

add_executable(${PROJECT_NAME} ${APP_SOURCES})

target_include_directories(${PROJECT_NAME} PRIVATE
    ${PROJECT_SOURCE_DIR}/src
    ${CMAKE_BINARY_DIR}/generated)
target_link_libraries(${PROJECT_NAME} PRIVATE ${WX_LIBS})

target_compile_definitions(${PROJECT_NAME} PRIVATE
    APP_VERSION="${PROJECT_VERSION}"
    $<$<CONFIG:Debug>:APP_DEBUG_BUILD>
)

if(WIN32)
    target_sources(${PROJECT_NAME} PRIVATE res/app.rc)
    # let the resource compiler find app.ico / app.manifest
    target_include_directories(${PROJECT_NAME} PRIVATE
        $<$<COMPILE_LANGUAGE:RC>:${PROJECT_SOURCE_DIR}/res>)
endif()

# Windows: a GUI-subsystem .exe has no console, so std::cout output is lost.
# Debug builds (or -DAPP_WIN_CONSOLE=ON) are built as console programs
# instead: the main window opens as usual plus a console showing std::cout.
option(APP_WIN_CONSOLE "Windows: show a console window for std::cout output" OFF)
if(CMAKE_BUILD_TYPE STREQUAL "Debug" OR APP_WIN_CONSOLE)
    set(APP_GUI_SUBSYSTEM FALSE)
else()
    set(APP_GUI_SUBSYSTEM TRUE)      # no console window on Windows
endif()

set_target_properties(${PROJECT_NAME} PROPERTIES
    WIN32_EXECUTABLE ${APP_GUI_SUBSYSTEM}
    RUNTIME_OUTPUT_DIRECTORY "${EXE_OUTPUT_DIR}"
)

if(MINGW)
    # Link the GCC runtime statically so the .exe runs on Windows
    # without extra DLLs (libstdc++, libgcc, libwinpthread)
    target_link_options(${PROJECT_NAME} PRIVATE -static -static-libgcc -static-libstdc++
                                                $<$<CONFIG:Release>:-s>)   # strip release builds
endif()

if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE /W4 /utf-8)
    # The manifest is embedded via res/app.rc
    target_link_options(${PROJECT_NAME} PRIVATE /MANIFEST:NO)
else()
    target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra -Wpedantic)
endif()

message(STATUS "Executable output folder: ${PROJECT_SOURCE_DIR}/exe/${EXE_OS_TYPE}/<Debug|Release>")
