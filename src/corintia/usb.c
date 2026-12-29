#include "corintia/usb.h"

#include <stddef.h>

#include "core/i18n.h"
#include "corintia/chrome.h"
#include "corintia/draw.h"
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

/* Lo que el motor cuenta mientras el aparato es del ordenador (o en cualquier otro momento
 * en que la aplicacion no pinta: una actualizacion, la bateria agotada). Ocupa la pantalla
 * entera, con el modo arriba y cada dato en su renglon. */
enum {
    STATUS_LINES = 7,
    STATUS_LINE = 22,
    SOUND_CARD_PARTS = 2, /* formato y volumen; lo demas es diagnostico del motor */
    SEPARATOR_BYTES = 4 /* " · " */
};

static struct {
    const char *title;
    bool sound_card;
    int count;
    int headline; /* renglones del primer dato, que se dice mas fuerte */
    char lines[STATUS_LINES][TEXT_LINE_BYTES];
} shown;

static bool separator_at(const char *text)
{
    return text[0] == ' ' && text[1] == '\xC2' && text[2] == '\xB7' && text[3] == ' ';
}

void usb_status_show(const char *title, const char *message)
{
    static char part[TEXT_LINE_BYTES * 2];
    /* Los titulos del motor son "USB DAC" y "USB..."; se dicen con los nombres del menu. */
    shown.sound_card = title[0] == 'U' && title[3] == ' ' && title[4] == 'D';
    shown.title = shown.sound_card ? tr("Tarjeta de sonido")
                  : title[0] == 'U' && title[1] == 'S' ? tr("Pasar archivos")
                                                       : title;
    shown.count = 0;
    shown.headline = 0;
    /* De la tarjeta de sonido se dice el formato y el volumen. Los contadores de la conexion
     * son para diagnosticar el motor, y la bateria ya esta en la cabecera. */
    int parts = shown.sound_card ? SOUND_CARD_PARTS : STATUS_LINES;
    while (message != NULL && message[0] != '\0' && shown.count < STATUS_LINES && parts-- > 0) {
        size_t length = 0;
        while (message[length] != '\0' && !separator_at(message + length) &&
               length < sizeof part - 1) {
            part[length] = message[length];
            length++;
        }
        part[length] = '\0';
        message += separator_at(message + length) ? length + SEPARATOR_BYTES : length;
        int room = STATUS_LINES - shown.count;
        text_wrap(shown.headline == 0 ? FONT_TITLE : FONT_BODY, part, SCREEN_WIDTH - 2 * MARGIN, shown.lines + shown.count, room);
        while (shown.count < STATUS_LINES && room-- > 0 && shown.lines[shown.count][0] != '\0') {
            shown.count++;
        }
        shown.headline = shown.headline == 0 ? shown.count : shown.headline;
    }
}

void usb_status_draw(Canvas *canvas)
{
    int top = CONTENT_TOP + (CONTENT_HEIGHT - shown.count * STATUS_LINE) / 2;
    canvas_clear(canvas, COLOR_VIEW);
    chrome_header(canvas, shown.title, false);
    for (int line = 0; line < shown.count; line++) {
        bool strong = line < shown.headline;
        draw_text_centred(canvas, strong ? FONT_TITLE : FONT_BODY,
                          strong ? COLOR_TEXT : COLOR_DIM, SCREEN_WIDTH / 2,
                          top + line * STATUS_LINE, shown.lines[line]);
    }
    chrome_footer(canvas, shown.sound_card ? tr("Atrás para salir") : NULL, NULL);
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
