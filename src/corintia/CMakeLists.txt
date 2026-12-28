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
    page_browse.c
    page_album_set.c
    page_clock.c
    page_equalizer.c
    page_welcome.c
    page_home.c
    page_now_playing.c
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
    theme.c)
target_include_directories(corintia_app PUBLIC include)
target_compile_definitions(corintia_app PUBLIC CORINTIA_VERSION="${ECHO_FIRMWARE_VERSION}")
if(CMAKE_CROSSCOMPILING)
    target_compile_definitions(corintia_app PRIVATE ECHO_RESIDENT_TABLES ECHO_STARTUP_SECTIONS)
endif()
target_link_libraries(corintia_app
    PUBLIC echo_engine echo_fonts echo_ui echo_gfx echo_hal
    PRIVATE echo_options echo_compact echo_lto
)
