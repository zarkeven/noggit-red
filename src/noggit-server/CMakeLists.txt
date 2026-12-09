# noggit-server: Live Session server (VPS mode).
#
# Two ways to build it:
#  1. With the editor: the root CMakeLists.txt adds this folder, and building `noggit` also
#     builds `noggit-server` with the same build number.
#  2. On its own, e.g. on an Ubuntu VPS (needs only CMake, a C++17 compiler and Qt Core +
#     Network, Qt 5.15 or Qt 6):
#       sudo apt install build-essential cmake qtbase5-dev        # or qt6-base-dev
#       cmake -S src/noggit-server -B build-server -DCMAKE_BUILD_TYPE=Release
#       cmake --build build-server -j
#     Optional: -DNOGGIT_SERVER_BUILD_NUMBER=4031 to report the same build number as the editors.

cmake_minimum_required(VERSION 3.16)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  project(noggit-server LANGUAGES CXX)
  set(CMAKE_CXX_STANDARD 17)
  set(CMAKE_CXX_STANDARD_REQUIRED ON)
  set(NOGGIT_SERVER_STANDALONE ON)
  if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
  endif()
endif()

set(_noggit_src_dir "${CMAKE_CURRENT_SOURCE_DIR}/..")

if(NOGGIT_SERVER_STANDALONE)
  find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Core Network)
  find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Core Network)
  set(_noggit_server_qt Qt${QT_VERSION_MAJOR}::Core Qt${QT_VERSION_MAJOR}::Network)

  # The editor build stamps the number via tools/auto-build.ps1; standalone builds take it
  # from this option (0 = dev build).
  set(NOGGIT_SERVER_BUILD_NUMBER 0 CACHE STRING "Build number reported by noggit-server")
  set(_noggit_server_bn_dir "${CMAKE_CURRENT_BINARY_DIR}/build_number_output")
  file(WRITE "${_noggit_server_bn_dir}/noggit_build_number.h.tmp"
       "#pragma once\n#define NOGGIT_BUILD_NUMBER ${NOGGIT_SERVER_BUILD_NUMBER}\n")
  configure_file("${_noggit_server_bn_dir}/noggit_build_number.h.tmp"
                 "${_noggit_server_bn_dir}/noggit_build_number.h" COPYONLY)
else()
  set(_noggit_server_qt Qt5::Core Qt5::Network)
endif()

add_executable(noggit-server
  main.cpp
  MapStore.cpp
  MapStore.hpp
  SessionServer.cpp
  CheckoutStore.cpp
  CheckoutStore.hpp
  SessionServer.hpp
  ${_noggit_src_dir}/noggit/collab/CollabProtocol.cpp
  ${_noggit_src_dir}/noggit/collab/CollabProtocol.hpp
)
target_include_directories(noggit-server PRIVATE "${_noggit_src_dir}")
target_link_libraries(noggit-server PRIVATE ${_noggit_server_qt})
set_target_properties(noggit-server PROPERTIES AUTOMOC ON)

if(NOGGIT_SERVER_STANDALONE)
  target_include_directories(noggit-server PRIVATE "${_noggit_server_bn_dir}")
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(noggit-server PRIVATE -Wall -Wextra)
  endif()
  include(GNUInstallDirs)
  install(TARGETS noggit-server RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
endif()

# Windows: make the server's folder self-contained (its Qt DLLs, Setup Server.bat,
# Start Server.bat and ServerConfig/ next to it).
if(WIN32)
  set(_noggit_server_dlls)
  foreach(_lib IN LISTS _noggit_server_qt)
    list(APPEND _noggit_server_dlls $<TARGET_FILE:${_lib}>)
  endforeach()
  add_custom_command(TARGET noggit-server POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${_noggit_server_dlls} $<TARGET_FILE_DIR:noggit-server>
    COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:noggit-server>/ServerConfig
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_CURRENT_SOURCE_DIR}/deploy/Setup Server.bat"
            "${CMAKE_CURRENT_SOURCE_DIR}/deploy/Start Server.bat"
            $<TARGET_FILE_DIR:noggit-server>
    COMMENT "Copying Qt DLLs and the setup / start scripts into the server folder")
  if(NOGGIT_SERVER_OLD_EXE)
    # the editor build used to put the server next to noggit.exe
    add_custom_command(TARGET noggit-server POST_BUILD
      COMMAND ${CMAKE_COMMAND} -E remove -f "${NOGGIT_SERVER_OLD_EXE}")
  endif()
endif()
