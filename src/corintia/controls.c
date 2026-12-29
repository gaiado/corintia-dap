#include "corintia/controls.h"

#include "core/string_builder.h"
#include "corintia/lang.h"
#include "corintia/services.h"
#include "corintia/store.h"
#include "engine/player.h"
#include "settings/settings.h"

/* Cual es el de fabrica lo dice store.c; el orden de las tablas no se puede cambiar, porque
 * es el que tienen los archivos ya guardados. */
static const uint16_t HOLD_MS[CONTROL_TIME_COUNT] = {400, 600, 300};
static const uint16_t WAIT_MS[CONTROL_TIME_COUNT] = {1800, 2500, 1100};
/* Con nombres y no con segundos: lo que importa es si se quiere mas corto o mas largo. */
static const char *const HOLD_NAMES[CONTROL_TIME_COUNT] = {"Normal", "Largo", "Corto"};
static const char *const WAIT_NAMES[CONTROL_TIME_COUNT] = {"Normal", "Larga", "Corta"};

ControlGesture controls_back(void)
{
    return (ControlGesture)store.choices[STORE_BACK_GESTURE];
}

ControlGesture controls_actions(void)
{
    return (ControlGesture)store.choices[STORE_ACTIONS_GESTURE];
}

bool controls_ladder(void)
{
    return controls_back() == CONTROL_HOLD_OK && controls_actions() == CONTROL_HOLD_OK;
}

/* Cambia `mine`; si choca en Power con `other`, devuelve este a OK. */
static bool switch_gesture(StoreChoice mine, StoreChoice other)
{
    /* Atras solo alterna entre OK y Power; las acciones pasan ademas por «No». */
    uint8_t values = mine == STORE_ACTIONS_GESTURE ? CONTROL_GESTURE_COUNT : CONTROL_NONE;
    uint8_t wanted = (uint8_t)((store.choices[mine] + 1) % values);
    bool moved = wanted == CONTROL_POWER && store.choices[other] != CONTROL_HOLD_OK;
    if (moved) {
        store.choices[other] = CONTROL_HOLD_OK;
    }
    store_set_choice(mine, wanted);
    return moved;
}

bool controls_switch_back(void)
{
    return switch_gesture(STORE_BACK_GESTURE, STORE_ACTIONS_GESTURE);
}

bool controls_switch_actions(void)
{
    return switch_gesture(STORE_ACTIONS_GESTURE, STORE_BACK_GESTURE);
}

void controls_next_hold_time(void)
{
    store_set_choice(STORE_HOLD_TIME,
                     (uint8_t)((store.choices[STORE_HOLD_TIME] + 1) % CONTROL_TIME_COUNT));
}

void controls_next_actions_wait(void)
{
    store_set_choice(STORE_ACTIONS_WAIT,
                     (uint8_t)((store.choices[STORE_ACTIONS_WAIT] + 1) % CONTROL_TIME_COUNT));
}

ControlWheel controls_playing_wheel(void)
{
    return (ControlWheel)store.choices[STORE_PLAYING_WHEEL];
}

void controls_next_playing_wheel(void)
{
    store_set_choice(STORE_PLAYING_WHEEL,
                     (uint8_t)((store.choices[STORE_PLAYING_WHEEL] + 1) % CONTROL_WHEEL_COUNT));
}

const char *controls_playing_wheel_name(void)
{
    static const char *const NAMES[CONTROL_WHEEL_COUNT] = {"Acciones", "Avanzar", "Otra pista",
                                                           "Abrir cola"};
    return tr(NAMES[controls_playing_wheel()]);
}

const char *controls_gesture_name(ControlGesture gesture)
{
    return gesture == CONTROL_POWER ? "Power" : gesture == CONTROL_NONE ? tr("No") : tr("Mantener OK");
}

const char *controls_hold_time_name(void)
{
    return tr(HOLD_NAMES[store.choices[STORE_HOLD_TIME]]);
}

const char *controls_actions_wait_name(void)
{
    return controls_ladder() ? tr(WAIT_NAMES[store.choices[STORE_ACTIONS_WAIT]]) : "—";
}

void controls_actions_hint(char *text, size_t capacity, const char *what)
{
    StringBuilder builder = string_builder_make(text, capacity);
    string_builder_append(&builder,
                          controls_actions() == CONTROL_HOLD_OK ? tr("Mantén OK") : "Power");
    string_builder_append(&builder, what);
}

void controls_apply(Input *input)
{
    input_set_gestures(input,
                       (InputGestures){.back_on_hold = controls_back() == CONTROL_HOLD_OK,
                                       .actions_on_hold = controls_actions() == CONTROL_HOLD_OK,
                                       .power_tap = controls_back() == CONTROL_POWER ? INPUT_BACK
                                                    : controls_actions() == CONTROL_POWER
                                                        ? INPUT_ACTIONS
                                                        : INPUT_SCREEN_OFF,
                                       .hold_ms = HOLD_MS[store.choices[STORE_HOLD_TIME]],
                                       .wait_ms = WAIT_MS[store.choices[STORE_ACTIONS_WAIT]],
                                       .volume_skips = store.options[STORE_VOLUME_SKIPS]});
}

/* El volumen maximo: sin limite, o cuatro quintos, tres o dos de la escala. */
static const uint8_t VOLUME_LIMITS[] = {SETTINGS_VOLUME_MAX, 40, 30, 20};

uint8_t controls_volume_limit(void)
{
    return VOLUME_LIMITS[store.choices[STORE_VOLUME_LIMIT]];
}

void controls_next_volume_limit(void)
{
    enum {
        LIMIT_COUNT = sizeof(VOLUME_LIMITS) / sizeof(VOLUME_LIMITS[0])
    };
    store_set_choice(STORE_VOLUME_LIMIT,
                     (uint8_t)((store.choices[STORE_VOLUME_LIMIT] + 1) % LIMIT_COUNT));
    /* Si ya sonaba mas alto, baja hasta el limite nuevo. */
    int over = (int)player_status(&services.player).volume - controls_volume_limit();
    if (over > 0) {
        player_change_volume(&services.player, -over);
    }
}
