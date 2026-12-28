#include "corintia/controls.h"

#include "core/string_builder.h"
#include "corintia/lang.h"
#include "corintia/store.h"

/* El primer valor de cada tabla es el de fabrica, que es el que se guarda como cero. */
static const uint16_t HOLD_MS[CONTROL_TIME_COUNT] = {400, 600, 300};
static const uint16_t WAIT_MS[CONTROL_TIME_COUNT] = {1800, 2500, 1100};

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
    uint8_t wanted = store.choices[mine] == CONTROL_HOLD_OK ? CONTROL_POWER : CONTROL_HOLD_OK;
    bool moved = wanted == CONTROL_POWER && store.choices[other] == CONTROL_POWER;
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

const char *controls_gesture_name(ControlGesture gesture)
{
    return gesture == CONTROL_POWER ? "Power" : tr("Mantener OK");
}

/* «0,4 s», con punto en ingles. */
static const char *seconds_name(uint16_t ms)
{
    enum {
        MS_PER_SECOND = 1000,
        MS_PER_TENTH = 100
    };
    static char text[8];
    StringBuilder builder = string_builder_make(text, sizeof text);
    string_builder_append_unsigned(&builder, ms / MS_PER_SECOND);
    string_builder_append_char(&builder, lang_is_english() ? '.' : ',');
    string_builder_append_unsigned(&builder, ms % MS_PER_SECOND / MS_PER_TENTH);
    string_builder_append(&builder, " s");
    return text;
}

const char *controls_hold_time_name(void)
{
    return seconds_name(HOLD_MS[store.choices[STORE_HOLD_TIME]]);
}

const char *controls_actions_wait_name(void)
{
    return controls_ladder() ? seconds_name(WAIT_MS[store.choices[STORE_ACTIONS_WAIT]]) : "—";
}

void controls_actions_hint(char *text, size_t capacity, const char *what)
{
    StringBuilder builder = string_builder_make(text, capacity);
    string_builder_append(&builder,
                          controls_actions() == CONTROL_POWER ? "Power" : tr("Mantén OK"));
    string_builder_append(&builder, what);
}

void controls_apply(Input *input)
{
    input_set_gestures(input,
                       (InputGestures){.back_on_hold = controls_back() == CONTROL_HOLD_OK,
                                       .actions_on_hold = controls_actions() == CONTROL_HOLD_OK,
                                       .hold_ms = HOLD_MS[store.choices[STORE_HOLD_TIME]],
                                       .wait_ms = WAIT_MS[store.choices[STORE_ACTIONS_WAIT]]});
}
