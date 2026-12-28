add_library(corintia_app STATIC
    app.c
    chrome.c
    draw.c
    fonts.c
    icons.c
    input.c
    lang.c
    list.c
    media.c
    nav.c
    notice.c
    page_bluetooth.c
    page_browse.c
    page_album_set.c
    page_clock.c
    page_equalizer.c
    page_favorite_tracks.c
    page_welcome.c
    page_home.c
    page_now_playing.c
    page_rest.c
    page_search.c
    page_settings.c
    page_track_info.c
    services.c
    sheet.c
    store.c
    strings_en.c
    sheet_actions.c
    sheet_letters.c
    sheet_seek.c
    text.c
    theme.c
    usb.c)
target_include_directories(corintia_app PUBLIC include)
target_compile_definitions(corintia_app PUBLIC CORINTIA_VERSION="${ECHO_FIRMWARE_VERSION}")
if(CMAKE_CROSSCOMPILING)
    target_compile_definitions(corintia_app PRIVATE ECHO_RESIDENT_TABLES ECHO_STARTUP_SECTIONS)
    # La busqueda compara con las claves de orden del motor, que en el aparato solo van
    # en el modulo que lee la tarjeta: se compilan tambien aqui. Sus tablas llevan otro
    # nombre porque el motor no admite que el programa y ese modulo compartan simbolos.
    set(CORINTIA_SORT_SOURCES
        ${PROJECT_SOURCE_DIR}/NeoDial/engine/src/library/sort_key.c
        ${PROJECT_SOURCE_DIR}/NeoDial/engine/src/library/sort_fold_table.c)
    target_sources(corintia_app PRIVATE ${CORINTIA_SORT_SOURCES})
    set_source_files_properties(${CORINTIA_SORT_SOURCES} PROPERTIES COMPILE_DEFINITIONS
        "SORT_FOLD_BYTES=CORINTIA_SORT_FOLD_BYTES;SORT_FOLD_RUNS=CORINTIA_SORT_FOLD_RUNS;SORT_FOLD_TEXTS=CORINTIA_SORT_FOLD_TEXTS")
endif()
target_link_libraries(corintia_app
    PUBLIC echo_engine echo_fonts echo_ui echo_gfx echo_hal
    PRIVATE echo_options echo_compact echo_lto
)
