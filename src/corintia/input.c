#include "corintia/input.h"

static const KeyConfig KEY_CONFIG = {
    .timing = {.long_press_ms = INPUT_POWER_HOLD_MS},
    .behaviors =
        {
            [KEY_VOLUME_UP] = KEY_BEHAVIOR_PRESS,
            [KEY_VOLUME_DOWN] = KEY_BEHAVIOR_PRESS,
            [KEY_PLAY] = KEY_BEHAVIOR_TAP_OR_HOLD,
            [KEY_MENU] = KEY_BEHAVIOR_TAP_OR_HOLD,
            [KEY_BACK] = KEY_BEHAVIOR_TAP_OR_HOLD,
            [KEY_POWER] = KEY_BEHAVIOR_TAP_OR_HOLD,
            [KEY_WHEEL_UP] = KEY_BEHAVIOR_PRESS,
            [KEY_WHEEL_DOWN] = KEY_BEHAVIOR_PRESS,
        },
    .long_press_ms =
        {
            [KEY_POWER] = INPUT_POWER_HOLD_MS,
        },
};

void input_init(Input *input)
{
    *input = (Input){0};
    key_tracker_init(&input->keys, &KEY_CONFIG);
    wheel_speed_init(&input->wheel, INPUT_FAST_CLICKS, INPUT_FAST_WINDOW_MS);
}

void input_set_easy_fast(Input *input, bool easy)
{
    wheel_speed_init(&input->wheel, easy ? INPUT_EASY_FAST_CLICKS : INPUT_FAST_CLICKS,
                     easy ? INPUT_EASY_FAST_WINDOW_MS : INPUT_FAST_WINDOW_MS);
}

static void queue(Input *input, InputKind kind, uint32_t time_ms)
{
    if (input->pending_count < INPUT_PENDING) {
        input->pending[input->pending_count++] =
            (InputAction){.kind = kind, .direction = input->side_direction, .time_ms = time_ms};
    }
}

static void side_key(Input *input, HalKeyTransition transition)
{
    int direction = transition.key == KEY_VOLUME_UP ? 1 : -1;
    if (transition.pressed) {
        input->side_down = true;
        input->side_held = false;
        input->side_direction = direction;
        input->side_down_ms = transition.time_ms;
        if (!input->gestures.volume_skips) {
            input->side_held = true;
            input->side_down_ms += INPUT_VOLUME_REPEAT_WAIT_MS;
            queue(input, INPUT_VOLUME, transition.time_ms);
        }
        return;
    }
    if (!input->side_down || input->side_direction != direction) {
        return;
    }
    input->side_down = false;
    if (!input->side_held) {
        queue(input, INPUT_VOLUME, transition.time_ms);
    }
}

void input_set_gestures(Input *input, InputGestures gestures)
{
    input->gestures = gestures;
}

/* OK se sigue aqui y no en el rastreador del motor porque un mismo boton puede dar tres
 * gestos segun cuanto se mantenga, y dos de ellos se deciden al soltar. */
enum {
    OK_FRESH, /* aun es un toque */
    OK_HELD,  /* soltar ahora es atras */
    OK_SPENT  /* ya dio acciones: soltar no hace nada */
};

static void queue_soft_back(Input *input, uint32_t time_ms)
{
    if (input->pending_count < INPUT_PENDING) {
        queue(input, INPUT_BACK, time_ms);
        input->pending[input->pending_count - 1].soft = true;
    }
}

static void ok_key(Input *input, HalKeyTransition transition)
{
    if (transition.pressed) {
        input->ok_down = true;
        input->ok_stage = OK_FRESH;
        input->ok_down_ms = transition.time_ms;
        return;
    }
    if (!input->ok_down) {
        return;
    }
    input->ok_down = false;
    if (input->ok_stage == OK_FRESH) {
        queue(input, INPUT_OK, transition.time_ms);
    } else if (input->ok_stage == OK_HELD) {
        queue_soft_back(input, transition.time_ms);
    }
}

static void ok_hold(Input *input, uint32_t now_ms)
{
    InputGestures gestures = input->gestures;
    uint32_t held_ms = now_ms - input->ok_down_ms;
    if (!input->ok_down || input->ok_stage == OK_SPENT) {
        return;
    }
    if (input->ok_stage == OK_HELD) {
        if (held_ms >= gestures.wait_ms) {
            input->ok_stage = OK_SPENT;
            queue(input, INPUT_ACTIONS, now_ms);
        }
    } else if (held_ms >= gestures.hold_ms) {
        if (gestures.back_on_hold && gestures.actions_on_hold) {
            input->ok_stage = OK_HELD;
            queue(input, INPUT_HOLDING, now_ms);
            return;
        }
        input->ok_stage = OK_SPENT;
        if (gestures.back_on_hold) {
            queue_soft_back(input, now_ms);
        } else if (gestures.actions_on_hold) {
            queue(input, INPUT_ACTIONS, now_ms);
        }
    }
}

void input_key(Input *input, HalKeyTransition transition)
{
    if (transition.key == KEY_VOLUME_UP || transition.key == KEY_VOLUME_DOWN) {
        side_key(input, transition);
        return;
    }
    if (transition.key == KEY_PLAY) {
        ok_key(input, transition);
        return;
    }
    if (transition.pressed) {
        key_tracker_key_down(&input->keys, transition.key, transition.time_ms);
    } else {
        key_tracker_key_up(&input->keys, transition.key, transition.time_ms);
    }
}

void input_update(Input *input, uint32_t now_ms)
{
    key_tracker_update(&input->keys, now_ms);
    ok_hold(input, now_ms);
    if (!input->side_down) {
        return;
    }
    if (!input->gestures.volume_skips) {
        if ((int32_t)(now_ms - input->side_down_ms) >= 0) {
            input->side_down_ms = now_ms + INPUT_VOLUME_REPEAT_MS;
            queue(input, INPUT_VOLUME, now_ms);
        }
    } else if (!input->side_held && now_ms - input->side_down_ms >= INPUT_VOLUME_HOLD_MS) {
        input->side_held = true;
        queue(input, INPUT_VOLUME_HOLD, now_ms);
    }
}

static bool action_of(Input *input, KeyEvent event, uint32_t time_ms, InputAction *action)
{
    bool held = event.gesture == KEY_GESTURE_LONG_PRESS;
    switch (event.key) {
    case KEY_WHEEL_UP:
    case KEY_WHEEL_DOWN:
        *action = (InputAction){.kind = INPUT_TURN,
                                .direction = event.key == KEY_WHEEL_DOWN ? 1 : -1,
                                .fast = wheel_speed_click(&input->wheel, time_ms),
                                .time_ms = time_ms};
        return true;
    case KEY_POWER:
        /* El toque de Power abre las acciones si se eligio asi; si no, vuelve atras. */
        *action = (InputAction){.kind = held                              ? INPUT_POWER_MENU
                                        : input->gestures.actions_on_hold ? INPUT_BACK
                                                                          : INPUT_ACTIONS,
                                .time_ms = time_ms};
        return true;
    case KEY_PLAY:
    case KEY_VOLUME_UP:
    case KEY_VOLUME_DOWN:
    case KEY_MENU:
    case KEY_BACK:
        return false;
    }
    return false;
}

bool input_next(Input *input, InputAction *action)
{
    if (input->pending_count > 0) {
        *action = input->pending[0];
        input->pending_count--;
        for (int index = 0; index < input->pending_count; index++) {
            input->pending[index] = input->pending[index + 1];
        }
        return true;
    }
    KeyEvent event;
    uint32_t time_ms = 0;
    while (key_tracker_next_timed_event(&input->keys, &event, &time_ms)) {
        if (action_of(input, event, time_ms, action)) {
            return true;
        }
    }
    return false;
}
