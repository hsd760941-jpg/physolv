# Configure with [fxsdk build-cg], which provides the toolchain file and
# module path of the fxSDK for the Casio fx-CG50.
cmake_minimum_required(VERSION 3.15)
project(PHYSOLV C)

include(GenerateG3A)
find_package(Gint 2.9 REQUIRED)

set(SOURCES
    src/main.c
    src/utf8.c
    src/arabic.c
    src/render.c
    src/numfmt.c
    src/formulas.c
)

add_executable(physolv ${SOURCES})

target_include_directories(physolv PRIVATE src)
target_compile_options(physolv PRIVATE -std=c11 -Wall -Wextra -Os)
target_link_libraries(physolv Gint::Gint m)

if("${FXSDK_PLATFORM_LONG}" STREQUAL "fxCG50")
    generate_g3a(
        TARGET physolv
        OUTPUT "PHYSOLV.g3a"
        NAME "PHYSOLV"
        ICONS assets-cg/icon-uns.png assets-cg/icon-sel.png
    )
else()
    message(FATAL_ERROR "This project targets fx-CG50. Build with: fxsdk build-cg")
endif()
