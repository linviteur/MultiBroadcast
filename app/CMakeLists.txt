# MultiBroadcast application.
#
# This folder is copied into the OBS Studio source tree in place of OBS's own
# "frontend" folder (see scripts/prepare-obs.ps1). That way we reuse OBS's
# build system: its dependencies (Qt, FFmpeg...), its plugin deployment and
# its install layout. Only OBS's "frontend/api" folder is kept.

cmake_minimum_required(VERSION 3.28...3.30)

add_subdirectory(api)

find_package(Qt6 REQUIRED Widgets Network Svg)

if(NOT TARGET OBS::properties-view)
  add_subdirectory("${CMAKE_SOURCE_DIR}/shared/properties-view" "${CMAKE_BINARY_DIR}/shared/properties-view")
endif()

if(NOT MB_VERSION)
  set(MB_VERSION "0.0.0-dev")
endif()
string(REGEX MATCH "^([0-9]+)\\.([0-9]+)\\.([0-9]+)" _mb_ver "${MB_VERSION}")
set(MB_VERSION_MAJOR "${CMAKE_MATCH_1}")
set(MB_VERSION_MINOR "${CMAKE_MATCH_2}")
set(MB_VERSION_PATCH "${CMAKE_MATCH_3}")
if(MB_VERSION_MAJOR STREQUAL "")
  set(MB_VERSION_MAJOR 0)
  set(MB_VERSION_MINOR 0)
  set(MB_VERSION_PATCH 0)
endif()

# The target keeps OBS's name "obs-studio" so OBS's helpers bundle every
# dependency and plugin with it; the produced file is MultiBroadcast.exe.
add_executable(obs-studio)
add_executable(OBS::studio ALIAS obs-studio)

target_sources(
  obs-studio
  PRIVATE
    src/AppSettings.cpp
    src/AppSettings.hpp
    src/Chat.cpp
    src/Chat.hpp
    src/ChatPanel.cpp
    src/ChatPanel.hpp
    src/CheckDialog.cpp
    src/CheckDialog.hpp
    src/Dialogs.cpp
    src/Dialogs.hpp
    src/Ducking.cpp
    src/Ducking.hpp
    src/Engine.cpp
    src/Engine.hpp
    src/Health.cpp
    src/Health.hpp
    src/Hotkeys.cpp
    src/Hotkeys.hpp
    src/Lang.cpp
    src/Lang.hpp
    src/LiveDetails.cpp
    src/LiveDetails.hpp
    src/MainWindow.cpp
    src/MainWindow.hpp
    src/Panels.cpp
    src/Panels.hpp
    src/PreviewWidget.cpp
    src/PreviewWidget.hpp
    src/RemoteServer.cpp
    src/RemoteServer.hpp
    src/SceneModel.cpp
    src/SceneModel.hpp
    src/SettingsDialog.cpp
    src/SettingsDialog.hpp
    src/Soundboard.cpp
    src/Soundboard.hpp
    src/SourceFactory.cpp
    src/SourceFactory.hpp
    src/StreamManager.cpp
    src/StreamManager.hpp
    src/SystemCheck.cpp
    src/SystemCheck.hpp
    src/Theme.cpp
    src/Templates.cpp
    src/Templates.hpp
    src/Theme.hpp
    src/Timers.cpp
    src/Timers.hpp
    src/Updates.cpp
    src/Updates.hpp
    src/WebSocketClient.cpp
    src/WebSocketClient.hpp
    src/main.cpp
    src/third_party/qrcodegen.cpp
    src/third_party/qrcodegen.hpp
    resources/remote.qrc
)

target_link_libraries(
  obs-studio
  PRIVATE OBS::libobs OBS::frontend-api OBS::properties-view Qt::Widgets Qt::Network Qt::Svg
)

target_compile_definitions(obs-studio PRIVATE MB_VERSION="${MB_VERSION}")

foreach(graphics_library IN ITEMS opengl d3d11)
  string(TOUPPER ${graphics_library} graphics_library_U)
  if(TARGET OBS::libobs-${graphics_library})
    target_compile_definitions(
      obs-studio
      PRIVATE
        DL_${graphics_library_U}="$<$<IF:$<PLATFORM_ID:Windows>,TARGET_FILE_NAME,TARGET_SONAME_FILE_NAME>:OBS::libobs-${graphics_library}>"
    )
  endif()
endforeach()

set_target_properties(obs-studio PROPERTIES AUTOMOC TRUE AUTOUIC TRUE AUTORCC TRUE)

# Third-party code (MIT): built as is, without our strict warning rules.
if(MSVC)
  set_source_files_properties(src/third_party/qrcodegen.cpp PROPERTIES COMPILE_OPTIONS "/W0;/WX-")
else()
  set_source_files_properties(src/third_party/qrcodegen.cpp PROPERTIES COMPILE_OPTIONS "-w")
endif()

if(OS_WINDOWS)
  configure_file(resources/MultiBroadcast.rc.in MultiBroadcast.rc)
  target_sources(obs-studio PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/MultiBroadcast.rc" resources/MultiBroadcast.manifest)
  target_link_libraries(obs-studio PRIVATE crypt32)
  target_link_options(obs-studio PRIVATE /IGNORE:4099)
  set_target_properties(obs-studio PROPERTIES WIN32_EXECUTABLE TRUE)
endif()

set_target_properties_obs(obs-studio PROPERTIES FOLDER frontend OUTPUT_NAME MultiBroadcast)
