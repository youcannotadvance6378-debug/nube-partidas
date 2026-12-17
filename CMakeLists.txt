cmake_minimum_required(VERSION 3.13)
project(nube-partidas CXX)
set(CMAKE_CXX_STANDARD 17)
include("${DEVKITPRO}/wut/share/wut.cmake" OPTIONAL)

find_package(ZLIB REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(CURL REQUIRED libcurl)
pkg_check_modules(SDL REQUIRED sdl2 SDL2_ttf)

add_executable(nube-partidas source/main.cpp source/drive.cpp source/backups.cpp source/catalog.cpp source/ui.cpp source/tga.cpp source/i18n.cpp)
target_include_directories(nube-partidas PRIVATE ${SDL_INCLUDE_DIRS} ${CURL_INCLUDE_DIRS})
target_link_libraries(nube-partidas ${SDL_STATIC_LIBRARIES} ${CURL_STATIC_LIBRARIES} brotlidec brotlicommon ZLIB::ZLIB)
target_compile_options(nube-partidas PRIVATE ${SDL_CFLAGS_OTHER} ${CURL_CFLAGS_OTHER})

# libmocha (lectura de los iconos) se instala en wut/usr
target_include_directories(nube-partidas PRIVATE ${DEVKITPRO}/wut/usr/include)
target_link_libraries(nube-partidas ${DEVKITPRO}/wut/usr/lib/libmocha.a)

wut_create_rpx(nube-partidas)
wut_create_wuhb(nube-partidas NAME "Nube Partidas" SHORTNAME "Nube" AUTHOR "Homebrew"
    ICON assets/icono.png
    TVSPLASH assets/carga_tv.png
    DRCSPLASH assets/carga_gamepad.png)
