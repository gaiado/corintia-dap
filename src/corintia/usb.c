#include "corintia/usb.h"

#include <stddef.h>

#include "core/i18n.h"
#include "corintia/chrome.h"
#include "corintia/lang.h"
#include "corintia/list.h"
#include "corintia/text.h"
#include "corintia/theme.h"
#include "hal/clock.h"

/* El motor espera cinco segundos sin actividad y, si no se elige, sigue con el modo de la
 * ultima vez. Para que no sea una sorpresa, el pie cuenta lo que queda y, un poco antes de
 * que el motor se canse, se elige lo que este resaltado. Cada gesto vuelve a empezar la
 * cuenta, aqui y en el motor (app_choice_step le devuelve APP_CHOICE_ACTIVE). */
enum {
    CHOICE_MS = 4700,
    MS_PER_SECOND = 1000
};

static struct {
    const StringId *options;
    int count;
    int current;
    int result;
    uint32_t opened_ms; /* cuando se abrio o, despues, el ultimo gesto */
    ListView view;
    ListFrame frame;
} choice;

static int choice_count(const void *context)
{
    (void)context;
    return choice.count;
}

/* Las opciones llegan como textos del motor, que solo estan completos en ingles: las que
 * se conocen se dicen con palabras propias. */
static const char *option_text(StringId option)
{
    switch (option) {
    case STR_SETTINGS_STORAGE:
        return tr("Pasar archivos");
    case STR_SETTINGS_DAC:
        return tr("Tarjeta de sonido");
    case STR_USB_CHARGE_ONLY:
        return tr("Solo cargar");
    default:
        return i18n_text(option);
    }
}

static void choice_row(const void *context, int index, Row *row)
{
    (void)context;
    *row = row_blank(ROW_SIMPLE);
    text_copy(row->label, sizeof row->label, option_text(choice.options[index]));
    row->has_icon = index == choice.current;
    row->icon = ICON_CHECK;
}

static const ListModel MODEL = {choice_count, choice_row, NULL};

void usb_choice_open(const char *title, const StringId *options, int count, int current)
{
    /* El titulo del motor viene en ingles; se dice lo mismo con texto propio. */
    (void)title;
    choice.options = options;
    choice.count = count;
    choice.current = current;
    choice.result = -1;
    choice.opened_ms = hal_clock_milliseconds();
    list_reset(&choice.view, MODEL);
    list_jump(&choice.view, MODEL, current);
}

void usb_choice_input(InputAction action)
{
    if (choice.result >= 0) {
        return;
    }
    choice.opened_ms = hal_clock_milliseconds();
    if (action.kind == INPUT_TURN) {
        list_move(&choice.view, MODEL, action.direction);
    } else if (action.kind == INPUT_OK) {
        choice.result = choice.view.cursor;
    } else if (action.kind == INPUT_BACK) {
        /* Atras deja lo que ya estaba elegido. */
        choice.result = choice.current;
    }
}

int usb_choice_result(void)
{
    return choice.result;
}

void usb_choice_prepare(void)
{
    if (choice.result < 0 && hal_clock_milliseconds() - choice.opened_ms >= CHOICE_MS) {
        choice.result = choice.view.cursor;
    }
    Rect area = {0, CONTENT_TOP, SCREEN_WIDTH, CONTENT_HEIGHT};
    list_prepare(&choice.frame, &choice.view, MODEL, area);
}

void usb_choice_draw(Canvas *canvas)
{
    chrome_header(canvas, tr("Ordenador conectado"), false);
    list_draw(&choice.frame, canvas);
    char left[] = "0 s";
    uint32_t spent = hal_clock_milliseconds() - choice.opened_ms;
    left[0] = (char)('0' + (spent < CHOICE_MS ? (CHOICE_MS - spent) / MS_PER_SECOND + 1 : 0));
    chrome_footer(canvas, tr("OK elige"), left);
}

AppDacKey usb_dac_key(InputAction action)
{
    switch (action.kind) {
    case INPUT_TURN:
    case INPUT_VOLUME:
        return action.direction > 0 ? APP_DAC_KEY_VOLUME_UP : APP_DAC_KEY_VOLUME_DOWN;
    case INPUT_VOLUME_HOLD:
        return action.direction > 0 ? APP_DAC_KEY_NEXT : APP_DAC_KEY_PREVIOUS;
    case INPUT_OK:
        return APP_DAC_KEY_PLAY_PAUSE;
    case INPUT_BACK:
        return APP_DAC_KEY_LEAVE;
    case INPUT_POWER_MENU:
    case INPUT_SCREEN_OFF:
        return APP_DAC_KEY_SCREEN;
    default:
        return APP_DAC_KEY_NONE;
    }
}
