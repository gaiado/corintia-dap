add_library(corintia_app STATIC
    app.c
    input.c
)
target_include_directories(corintia_app PUBLIC include)
target_compile_definitions(corintia_app PUBLIC CORINTIA_VERSION="${ECHO_FIRMWARE_VERSION}")
if(CMAKE_CROSSCOMPILING)
    target_compile_definitions(corintia_app PRIVATE ECHO_RESIDENT_TABLES ECHO_STARTUP_SECTIONS)
endif()
target_link_libraries(corintia_app
    PUBLIC echo_engine echo_fonts echo_ui echo_gfx echo_hal
    PRIVATE echo_options echo_compact echo_lto
)
