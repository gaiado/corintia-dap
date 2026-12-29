#include "corintia/services.h"

#include "corintia/lang.h"
#include "corintia/theme.h"

#include <stddef.h>

#include "core/i18n.h"
#include "core/resident.h"
#include "engine/card_files.h"
#include "engine/library_rescan.h"
#include "hal/audio.h"
#include "hal/bluetooth.h"
#include "hal/clock.h"
#include "hal/language.h"
#include "hal/power.h"
#include "hal/system.h"

Services services;
Status status;

/* El orden sigue el de start_engine en src/neodial/app.c de NeoDial (GPL-3.0-or-later). */
ECHO_STARTUP_CODE void services_start(void (*show)(StartStep step))
{
    services.now_ms = hal_clock_milliseconds();
    show(START_CARD);
    (void)card_files_prepare(NULL);
    settings_store_load(&services.settings);
    /* El Neo solo tiene salida de 3,5 mm: no se ofrece elegirla, y una eleccion guardada
     * por una version anterior no debe dejarlo mudo. */
    services.settings.settings.output = OUTPUT_AUTO;
    /* Con «Encender manteniendo», un toque suelto no arranca: se apaga aqui mismo. */
    hal_power_confirm_start(services.settings.settings.options[OPTION_POWER_ON] == POWER_ON_HOLD);
    /* El tema y el idioma, en cuanto se saben: el resto del arranque ya se ve con ellos.
     * Sin ajustes guardados (primer arranque) se empieza en espanol; la bienvenida pregunta. */
    theme_use_light(services.settings.settings.options[OPTION_THEME] == THEME_LIGHT);
    if (!services.settings.has_saved) {
        services.settings.settings.language = LANGUAGE_SPANISH;
    }
    lang_load();
    show(START_LIBRARY);
    clock_store_start(&services.clock, &services.settings.settings, services.now_ms);
    equalizer_store_load(&services.equalizer);
    library_store_open(&services.library);
    show(START_PLAYBACK);
    player_init(&services.player, library());
    settings_store_restore_playback(&services.settings, &services.player, hal_clock_microseconds());
    player_restore(&services.player);
    settings_store_apply_hardware(&services.settings.settings);
    equalizer_store_apply(&services.equalizer);
    cover_cache_open(&services.covers, library());
    favorites_store_load(&services.favorites, library());
    bluetooth_link_start(&services.bluetooth, NULL, services.now_ms);
#ifdef CORINTIA_AMP_OFF
    hal_system_set_power_savings(HAL_SAVINGS_DEFAULT | HAL_SAVING_AMP_OFF);
#endif
    services_refresh_status();
}

void services_step(void)
{
    hal_audio_service();
    hal_bluetooth_service();
    services.now_ms = hal_clock_milliseconds();
    player_update(&services.player, services.now_ms);
    bluetooth_link_step(&services.bluetooth, &services.player, services.now_ms);
    clock_store_step(&services.clock, services.now_ms);
}

void services_apply_settings(void)
{
    Settings *settings = &services.settings.settings;
    theme_use_light(settings->options[OPTION_THEME] == THEME_LIGHT);
    settings_store_apply_hardware(settings);
    (void)settings_store_save(&services.settings);
}

void services_reset_settings(void)
{
    Settings *settings = &services.settings.settings;
    Settings fresh = settings_defaults();
    fresh.language = settings->language;
    fresh.volume = settings->volume;
    fresh.dac_volume = settings->dac_volume;
    fresh.shuffle = settings->shuffle;
    fresh.repeat = settings->repeat;
    fresh.orientation = settings->orientation;
    fresh.start_screen = settings->start_screen;
    *settings = fresh;
    services_apply_settings();
}

void services_stop(void)
{
    settings_store_capture(&services.settings, player_status(&services.player));
    (void)settings_store_save(&services.settings);
    (void)player_save(&services.player);
}

static void two_digits(char *text, unsigned value)
{
    text[0] = (char)('0' + value / 10 % 10);
    text[1] = (char)('0' + value % 10);
}

void services_refresh_status(void)
{
    status.playback = player_status(&services.player);
    status.bluetooth = hal_bluetooth_status()->state == HAL_BLUETOOTH_CONNECTED;
    HalBattery battery = hal_power_battery();
    status.battery_known = battery.known;
    status.battery_percent = battery.percent;
    status.battery_millivolts = battery.millivolts;
    status.charging = battery.charging;
    status.usb_power = battery.usb_power;
    WallCivil civil;
    status.clock[0] = '\0';
    if (clock_store_now(&services.clock, services.now_ms, &civil)) {
        two_digits(status.clock, civil.hour);
        status.clock[2] = ':';
        two_digits(status.clock + 3, civil.minute);
        status.clock[5] = '\0';
    }
}

enum {
    FAST_CLOCK_MHZ = 200, /* los valores que usa NeoDial */
    IDLE_CLOCK_MHZ = 96
};

void services_use_clock(bool fast)
{
    uint32_t wanted = fast ? FAST_CLOCK_MHZ : IDLE_CLOCK_MHZ;
    hal_audio_allow_slow_clock(!fast);
    if (hal_audio_status().idle && hal_system_clock_mhz() != wanted) {
        (void)hal_system_set_clock_mhz(wanted);
    }
    if (!fast) {
        /* Lo que de verdad corre con la pantalla apagada: lo ensena Senal. */
        status.dark_mhz = (uint16_t)hal_system_clock_mhz();
    }
}

void services_rescan(void (*tracks)(uint32_t files, uint32_t tracks),
                     void (*covers)(uint32_t done, uint32_t total))
{
    player_release_output(&services.player);
    cover_cache_close(&services.covers);
    library_store_close(&services.library);
    services_use_clock(true);
    (void)library_rescan_run((RescanProgress){tracks, covers});
}
