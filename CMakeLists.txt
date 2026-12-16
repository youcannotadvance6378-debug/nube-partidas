cmake_minimum_required(VERSION 3.13)
project(nube-partidas CXX)
set(CMAKE_CXX_STANDARD 17)
include("${DEVKITPRO}/wut/share/wut.cmake" OPTIONAL)

find_package(ZLIB REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(CURL REQUIRED libcurl)

add_executable(nube-partidas source/main.cpp source/drive.cpp source/backups.cpp)
target_include_directories(nube-partidas PRIVATE ${CURL_INCLUDE_DIRS})
target_link_libraries(nube-partidas ${CURL_STATIC_LIBRARIES} brotlidec brotlicommon ZLIB::ZLIB)
target_compile_options(nube-partidas PRIVATE ${CURL_CFLAGS_OTHER})

wut_create_rpx(nube-partidas)
wut_create_wuhb(nube-partidas NAME "Nube Partidas" SHORTNAME "Nube" AUTHOR "Homebrew")
