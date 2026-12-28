#include <stddef.h>

#include "corintia/chrome.h"
#include "corintia/controls.h"
#include "corintia/lang.h"
#include "corintia/notice.h"
#include "corintia/page.h"
#include "corintia/services.h"
#include "corintia/text.h"
#include "corintia/theme.h"
#include "hal/bluetooth.h"

/* Bluetooth: encender, los auriculares guardados, buscar y los que aparecen cerca.
 * OK en uno guardado conecta o desconecta; OK en uno nuevo lo empareja; mantener OK en
 * uno guardado lo olvida. La conexion la lleva el motor (bluetooth_link). */
typedef enum BluetoothRowKind {
    BLUETOOTH_ROW_POWER,
    BLUETOOTH_ROW_SAVED,
    BLUETOOTH_ROW_SEARCH,
    BLUETOOTH_ROW_FOUND
} BluetoothRowKind;

typedef struct BluetoothRow {
    BluetoothRowKind kind;
    int index; /* en los guardados o en los encontrados */
} BluetoothRow;

static BluetoothLink *link(void)
{
    return &services.bluetooth;
}

static bool is_new(int found)
{
    return !bluetooth_link_knows(link(), &hal_bluetooth_status()->devices[found]);
}

static int new_devices(void)
{
    int count = 0;
    for (int found = 0; !link()->connected && found < hal_bluetooth_status()->device_count;
         found++) {
        count += is_new(found);
    }
    return count;
}

static int bluetooth_count(const void *context)
{
    (void)context;
    return link()->saved.enabled ? 2 + link()->saved.count + new_devices() : 1;
}

static BluetoothRow row_at(int index)
{
    int saved = link()->saved.count;
    if (index == 0) {
        return (BluetoothRow){BLUETOOTH_ROW_POWER, 0};
    }
    if (index <= saved) {
        return (BluetoothRow){BLUETOOTH_ROW_SAVED, index - 1};
    }
    if (index == saved + 1) {
        return (BluetoothRow){BLUETOOTH_ROW_SEARCH, 0};
    }
    int wanted = index - saved - 2;
    for (int found = 0; found < hal_bluetooth_status()->device_count; found++) {
        if (is_new(found) && wanted-- == 0) {
            return (BluetoothRow){BLUETOOTH_ROW_FOUND, found};
        }
    }
    return (BluetoothRow){BLUETOOTH_ROW_SEARCH, 0};
}

static const char *saved_state(int index)
{
    switch (bluetooth_link_device_state(link(), index)) {
    case BLUETOOTH_DEVICE_PLAYING:
        return tr("Sonando");
    case BLUETOOTH_DEVICE_CONNECTED:
        return tr("Conectado");
    case BLUETOOTH_DEVICE_CONNECTING:
        return tr("Conectando…");
    case BLUETOOTH_DEVICE_IDLE:
        break;
    }
    return bluetooth_link_nearby(link(), index) ? tr("Cerca") : "";
}

static void bluetooth_row(const void *context, int index, Row *row)
{
    (void)context;
    BluetoothRow at = row_at(index);
    *row = row_blank(at.kind == BLUETOOTH_ROW_POWER ? ROW_TOGGLE : ROW_SIMPLE);
    switch (at.kind) {
    case BLUETOOTH_ROW_POWER:
        text_copy(row->label, sizeof row->label, "Bluetooth");
        row->on = link()->saved.enabled;
        break;
    case BLUETOOTH_ROW_SAVED:
        text_copy(row->label, sizeof row->label, link()->saved.devices[at.index].name);
        text_copy(row->value, sizeof row->value, saved_state(at.index));
        row->has_icon = true;
        row->icon = ICON_BLUETOOTH;
        break;
    case BLUETOOTH_ROW_SEARCH:
        text_copy(row->label, sizeof row->label, tr("Buscar más"));
        text_copy(row->value, sizeof row->value,
                  bluetooth_link_searching(link()) ? tr("Buscando…") : "");
        row->has_icon = true;
        row->icon = ICON_SEARCH;
        row->divider = true;
        break;
    case BLUETOOTH_ROW_FOUND:
        text_copy(row->label, sizeof row->label, hal_bluetooth_status()->devices[at.index].name);
        text_copy(row->value, sizeof row->value, tr("Nuevo"));
        break;
    }
}

static const ListModel MODEL = {bluetooth_count, bluetooth_row, NULL};

const char *bluetooth_summary(void)
{
    if (!link()->saved.enabled) {
        return tr("No");
    }
    return link()->connected ? link()->linked.name : tr("Sin conectar");
}

static void bluetooth_enter(PageState *state)
{
    list_reset(&state->list, MODEL);
}

static void bluetooth_prepare(PageState *state, PageView *view)
{
    Rect area = {0, CONTENT_TOP, SCREEN_WIDTH, CONTENT_HEIGHT};
    list_prepare(&view->list, &state->list, MODEL, area);
    const char *hint = "";
    if (hal_bluetooth_status()->state == HAL_BLUETOOTH_NO_REPLY) {
        hint = tr("El Bluetooth no responde");
    } else if (row_at(state->list.cursor).kind == BLUETOOTH_ROW_SAVED) {
        controls_actions_hint(view->footer, sizeof view->footer, tr(": olvidar"));
        return;
    }
    text_copy(view->footer, sizeof view->footer, hint);
}

static void press(BluetoothRow at)
{
    switch (at.kind) {
    case BLUETOOTH_ROW_POWER:
        bluetooth_link_set_enabled(link(), !link()->saved.enabled, services.now_ms);
        bluetooth_link_browse(link(), true, services.now_ms);
        break;
    case BLUETOOTH_ROW_SAVED:
        bluetooth_link_choose(link(), at.index, services.now_ms);
        break;
    case BLUETOOTH_ROW_SEARCH:
        bluetooth_link_search(link(), services.now_ms);
        break;
    case BLUETOOTH_ROW_FOUND:
        bluetooth_link_pair(link(), &hal_bluetooth_status()->devices[at.index], services.now_ms);
        break;
    }
}

static void bluetooth_input(PageState *state, InputAction action)
{
    BluetoothRow at = row_at(state->list.cursor);
    switch (action.kind) {
    case INPUT_TURN:
        list_move(&state->list, MODEL, action.direction);
        break;
    case INPUT_OK:
        press(at);
        break;
    case INPUT_ACTIONS:
        if (at.kind == BLUETOOTH_ROW_SAVED) {
            bluetooth_link_forget(link(), at.index);
            notice_show(tr("Dispositivo olvidado"));
        }
        break;
    case INPUT_BACK:
        (void)nav_back();
        break;
    default:
        break;
    }
}

static void bluetooth_draw(const PageState *state, const PageView *view, Canvas *canvas)
{
    (void)state;
    chrome_header(canvas, "Bluetooth", true);
    list_draw(&view->list, canvas);
    chrome_footer(canvas, view->footer, NULL);
}

const PageClass PAGE_BLUETOOTH = {bluetooth_enter, bluetooth_prepare, bluetooth_input,
                                  bluetooth_draw};
