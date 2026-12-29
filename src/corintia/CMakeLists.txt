add_library(corintia_app STATIC
    app.c
    chrome.c
    draw.c
    format_tag.c
    fonts.c
    icons.c
    input.c
    lang.c
    list.c
    lrc.c
    media.c
    nav.c
    notice.c
    page_about.c
    page_bluetooth.c
    page_browse.c
    page_album_set.c
    page_clock.c
    page_equalizer.c
    page_favorite_tracks.c
    page_filter.c
    page_most_played.c
    plays.c
    page_welcome.c
    page_home.c
    page_now_playing.c
    page_rest.c
    page_search.c
    page_settings.c
    page_signal.c
    page_track_info.c
    services.c
    sheet.c
    controls.c
    store.c
    strings_keys.c
    sheet_actions.c
    sheet_letters.c
    sheet_seek.c
    text.c
    theme.c
    usb.c)
target_include_directories(corintia_app PUBLIC include)
target_compile_definitions(corintia_app PUBLIC CORINTIA_VERSION="${ECHO_FIRMWARE_VERSION}")
if(CMAKE_CROSSCOMPILING)
    target_compile_definitions(corintia_app PRIVATE
        ECHO_RESIDENT_TABLES ECHO_STARTUP_SECTIONS CORINTIA_LRC_IN_FACES)
    # La busqueda y el indice de letras comparan con las claves de orden del motor, que en
    # el aparato solo van en el modulo que lee la tarjeta: se compilan tambien aqui. Todo lo
    # suyo lleva otro nombre porque el motor no admite que el programa y ese modulo
    # compartan simbolos.
    # La tabla de plegado, que es lo que mas ocupa, no va en la ventana de codigo: vive en
    # la de las caras de Reproduciendo (faces.c) y se pide con corintia_fold_table.
    target_sources(corintia_app PRIVATE
        ${PROJECT_SOURCE_DIR}/NeoDial/engine/src/library/sort_key.c)
    target_include_directories(corintia_app PRIVATE
        ${PROJECT_SOURCE_DIR}/NeoDial/engine/src/library)
    target_compile_definitions(corintia_app PRIVATE
        sort_key_make=corintia_sort_key_make
        ECHO_SORT_FOLD_LOADER=corintia_fold_table)
    add_library(corintia_faces STATIC faces.c lrc_reader.c)
    target_include_directories(corintia_faces PRIVATE
        include ${PROJECT_SOURCE_DIR}/NeoDial/engine/src/library)
    target_compile_definitions(corintia_faces PRIVATE
        ECHO_NP_FACES_SECTIONS
        SORT_FOLD_BYTES=CORINTIA_SORT_FOLD_BYTES
        SORT_FOLD_RUNS=CORINTIA_SORT_FOLD_RUNS
        SORT_FOLD_TEXTS=CORINTIA_SORT_FOLD_TEXTS)
    target_link_libraries(corintia_faces PRIVATE
        echo_core echo_hal echo_options echo_compact echo_lto)
else()
    target_sources(corintia_app PRIVATE lrc_reader.c)
endif()
target_link_libraries(corintia_app
    PUBLIC echo_engine echo_fonts echo_ui echo_gfx echo_hal
    PRIVATE echo_options echo_compact echo_lto
)

# De que codigo sale esta compilacion, para «Acerca de». Se rehace en cada compilacion.
set(CORINTIA_GENERATED ${CMAKE_CURRENT_BINARY_DIR}/generated)
add_custom_target(corintia_build_info
  COMMAND ${CMAKE_COMMAND} -DROOT=${CMAKE_SOURCE_DIR}
          -DOUT=${CORINTIA_GENERATED}/corintia/build_info.h
          -P ${CMAKE_SOURCE_DIR}/cmake/build_info.cmake
  BYPRODUCTS ${CORINTIA_GENERATED}/corintia/build_info.h
  VERBATIM)
add_dependencies(corintia_app corintia_build_info)
target_include_directories(corintia_app PRIVATE ${CORINTIA_GENERATED})
