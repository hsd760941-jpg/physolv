# Configure with [fxsdk build-cg], which provides the toolchain file and
# module path of the fxSDK for the Casio fx-CG50.
cmake_minimum_required(VERSION 3.15)
project(PHYSOLV C)

include(GenerateG3A)
include(Fxconv)
find_package(Gint 2.9 REQUIRED)

set(SOURCES
    src/main.c
    src/utf8.c
    src/arabic.c
    src/render.c
    src/numfmt.c
    src/formulas.c
    src/units.c
    src/cards.c
    src/calc_launcher.c
)

set(ASSETS_cg
    assets/cards/p1_matter_waves.png
    assets/cards/p2_sound_light.png
    assets/cards/p3_mirrors.png
    assets/cards/p4_refraction_lenses.png
    assets/cards/p5_interference_static.png
    assets/cards/p6_electric_fields.png
)

fxconv_declare_assets(${ASSETS_cg} WITH_METADATA)

add_executable(physolv ${SOURCES} ${ASSETS_cg})

target_include_directories(physolv PRIVATE src)
target_compile_options(physolv PRIVATE -std=c11 -Wall -Wextra -Os -Wstack-usage=512 -Werror -fstack-usage)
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
