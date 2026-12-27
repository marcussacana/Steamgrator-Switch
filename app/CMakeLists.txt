# Built by ../build.sh or ../build.ps1, see BUILDING.md.
# romfs/cacert.pem comes from Python certifi 2025.08.03.
cmake_minimum_required(VERSION 3.20)
project(steamgrator_app LANGUAGES C CXX)
if(NOT NINTENDO_SWITCH2)
  message(FATAL_ERROR "configure with libounce's toolchain (switch2vars.sh)")
endif()
set(CMAKE_CXX_STANDARD 17)
# Keeps local paths out of the NRO.
string(REPLACE "-g " "" CMAKE_C_FLAGS_RELEASE "${CMAKE_C_FLAGS_RELEASE}")
string(REPLACE "-g " "" CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE}")
get_filename_component(ROOT ${CMAKE_CURRENT_SOURCE_DIR}/.. ABSOLUTE)
add_compile_options(-ffile-prefix-map=${ROOT}/=)

set(SG ${ROOT}/steamgrator)
add_library(steamcore STATIC IMPORTED)
set_target_properties(steamcore PROPERTIES IMPORTED_LOCATION ${SG}/lib/libsteamcore.a)
# The app also uses the core's internal API.
target_include_directories(steamcore INTERFACE ${SG}/include ${SG}/include/internal)
target_compile_definitions(steamcore INTERFACE MBEDTLS_USER_CONFIG_FILE="${SG}/include/mbedtls_switch2.h")

set(TP ${CMAKE_CURRENT_SOURCE_DIR}/third_party)
if(NOT EXISTS ${TP}/rmlui/CMakeLists.txt OR NOT EXISTS ${TP}/stb/stb_image.h)
  message(FATAL_ERROR "app/third_party is missing: run  ./build.sh deps  (Windows: .\\build.ps1 deps)")
endif()
set(PORTLIBS_SWITCH $ENV{DEVKITPRO}/portlibs/switch)
set(FREETYPE_INCLUDE_DIR_ft2build ${PORTLIBS_SWITCH}/include/freetype2 CACHE PATH "" FORCE)
set(FREETYPE_INCLUDE_DIR_freetype2 ${PORTLIBS_SWITCH}/include/freetype2 CACHE PATH "" FORCE)
set(FREETYPE_LIBRARY ${PORTLIBS_SWITCH}/lib/libfreetype.a CACHE FILEPATH "" FORCE)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(RMLUI_SAMPLES OFF CACHE BOOL "" FORCE)
set(RMLUI_FONT_ENGINE "freetype" CACHE STRING "" FORCE)
set(RMLUI_PRECOMPILED_HEADERS OFF CACHE BOOL "" FORCE)
set(RMLUI_LUA_BINDINGS OFF CACHE BOOL "" FORCE)
set(RMLUI_SVG_PLUGIN OFF CACHE BOOL "" FORCE)
set(RMLUI_LOTTIE_PLUGIN OFF CACHE BOOL "" FORCE)
set(BUILD_TESTING OFF CACHE BOOL "" FORCE)
add_subdirectory(${TP}/rmlui rmlui EXCLUDE_FROM_ALL)
# The group is needed because FreeType and harfbuzz depend on each other.
set(FT_DEPS -Wl,--start-group ${PORTLIBS_SWITCH}/lib/libfreetype.a ${PORTLIBS_SWITCH}/lib/libharfbuzz.a
  ${PORTLIBS_SWITCH}/lib/libpng.a ${PORTLIBS_SWITCH}/lib/libbz2.a ${PORTLIBS_SWITCH}/lib/libz.a -Wl,--end-group)

# Don't link libouncevk.a as well, libouncevk-gl.a already has the driver.
set(PORTLIBS_SWITCH2 $ENV{DEVKITPRO}/portlibs/switch2)
if(NOT EXISTS ${PORTLIBS_SWITCH2}/lib/libouncevk-gl.a)
  message(FATAL_ERROR "OunceVK is missing (${PORTLIBS_SWITCH2}/lib/libouncevk-gl.a): install the ouncevk package")
endif()

add_executable(steamgrator source/main.cpp source/steam.cpp source/saves.cpp source/qr.cpp source/image.cpp source/rml_cpu.cpp
  source/rml_gles.cpp source/store.cpp source/ui.cpp source/i18n.cpp source/cdn_http.cpp source/update.cpp
  source/achievements.cpp source/ach_io.cpp source/pc.cpp source/dlc.cpp)
target_include_directories(steamgrator PRIVATE ${TP}/stb ${PORTLIBS_SWITCH2}/include)
target_compile_options(steamgrator PRIVATE -Wall -fno-exceptions)
set(SG_PROXY "" CACHE STRING "ip:port of the proxy built into the app; empty: only sdmc:/steamgrator/proxy.txt")
# Fallbacks for version.txt and update_url.txt on the SD.
set(SG_VERSION "1.0" CACHE STRING "MAJOR.sub[.fix] of this build")
set(SG_UPDATE_URL "" CACHE STRING "URL of the update manifest (.ini)")
target_compile_definitions(steamgrator PRIVATE SG_PROXY="${SG_PROXY}" SG_VERSION="${SG_VERSION}")
if(SG_UPDATE_URL)
  target_compile_definitions(steamgrator PRIVATE SG_UPDATE_MANIFEST_URL="${SG_UPDATE_URL}")
endif()
target_link_libraries(steamgrator PRIVATE steamcore RmlUi::Core ${FT_DEPS} ${PORTLIBS_SWITCH2}/lib/libouncevk-gl.a stdc++ m)
nx_generate_nacp(steamgrator.nacp NAME "Steamgrator" AUTHOR "Steamgrator" VERSION "0.2.0")
# icon: 256x256 JPEG, drawn by app/tools/make_icon.py
nx_create_nro(steamgrator NACP steamgrator.nacp ICON ${CMAKE_CURRENT_SOURCE_DIR}/icon.jpg ROMFS ${CMAKE_CURRENT_SOURCE_DIR}/romfs)
