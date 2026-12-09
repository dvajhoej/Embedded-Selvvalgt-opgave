# MPLAB beholder denne fil, når de øvrige CMake-filer gendannes.
target_sources(opgave_selvvalg_default_default_XC8_compile PRIVATE
    "${CMAKE_CURRENT_LIST_DIR}/../../../led.c"
    "${CMAKE_CURRENT_LIST_DIR}/../../../rx433.c"
    "${CMAKE_CURRENT_LIST_DIR}/../../../scoreboard.c"
    "${CMAKE_CURRENT_LIST_DIR}/../../../oled.c")
