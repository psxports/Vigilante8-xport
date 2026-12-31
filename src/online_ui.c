#include "online_ui.h"

#if USE_NET

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include "game.h"
    #include "dll/shell.h"
    #include "online.h"
    #include "online_game.h"
    #include "text.h"
    #include "hd.h"
    #include "video.h"
    #include "transition.h"
    #include "psx_gpu.h"
    #if defined(AP_WEB)
        #include <emscripten.h>
    #endif

typedef struct ONLINE_PANEL
{
    FONT *font, *title;
    HD_CLOCK clock;
    sint32 frame_open;
} ONLINE_PANEL;

static struct
{
    NET_SESSION *session;
    ONLINE_BROWSER browser;
    sint32 browsing, ready;
    NET_SESSION_SETTINGS settings;
    TEXT_EDIT edit;
    char name[33], password[33], saved[33], chat[33], error[64], joining_name[49];
    uint32 key, lower;
    uint32 field, action, car, edit_done, remembered, remembered_connection;
    char remembered_room[37];
    uint64 reservation_end;
    sint32 creating, canceled, replace_name, mouse_down, chat_key, chat_down;
    sint32 form, editing, password_changed, cancel_car_on_start, failed, leaving_game;
} online_ui;

#if defined(AP_WEB)
// clang-format off
EM_JS(void, online_web_chat_capture, (sint32 active), {
    const canvas = Module['canvas'];
    canvas.v8ChatPressed = false;
    canvas.v8ChatKeys = active ? [] : null;
    if (active) canvas.focus({preventScroll:true});
});

EM_JS(sint32, online_web_chat_key, (void), {
    const keys = Module['canvas'].v8ChatKeys;
    return keys && keys.length ? keys.shift() : 0;
});
// clang-format on
#endif

static void online_edit_character(char key)
{
    TEXT_EDIT *edit = &online_ui.edit;
    if (online_ui.replace_name)
    {
        edit->length = 0;
        online_ui.replace_name = 0;
    }
    if (key == '\b')
    {
        if (edit->length)
            --edit->length;
    }
    else if (edit->length + 1 < edit->capacity)
        edit->text[edit->length++] = key;
    edit->text[edit->length] = 0;
    online_ui.error[0] = 0;
}

static void online_edit_end(uint32 action)
{
    if (action == XPORT_TEXT_ACCEPT && online_ui.edit.text == online_ui.name && !online_ui.name[strspn(online_ui.name, " ")])
    {
        snprintf(online_ui.error, sizeof(online_ui.error), "Enter a server name");
        return;
    }
    online_ui.error[0] = 0;
    if (action == XPORT_TEXT_CANCEL)
        memcpy(online_ui.edit.text, online_ui.saved, online_ui.edit.capacity);
    else if (action == XPORT_TEXT_ACCEPT && online_ui.form && online_ui.edit.text == online_ui.password)
        online_ui.password_changed = 1;
    online_ui.edit_done = action;
    online_ui.editing = 0;
#if defined(AP_WEB)
    if (online_ui.edit.text == online_ui.chat)
        online_web_chat_capture(0);
#endif
    xport_text_capture(0);
}

static void online_edit_begin(char *text, uint32 capacity)
{
    online_ui.error[0] = 0;
    online_ui.replace_name = text == online_ui.name;
    online_ui.key = online_ui.lower = 0;
    memcpy(online_ui.saved, text, capacity);
    online_ui.edit = (TEXT_EDIT){text, (uint32)strlen(text), capacity, 0};
    online_ui.edit_done = 0;
    online_ui.editing = 1;
    xport_text_capture(1);
    online_ui.edit.serial = xport_text.serial;
#if defined(AP_WEB)
    if (text == online_ui.chat)
        online_web_chat_capture(1);
#endif
}

void online_ui_poll(void)
{
    uint32 action;
    if (online_ui.session == NULL)
        return;
    if (online_ui.browsing)
    {
        online_browser_poll(&online_ui.browser);
        online_ui.session = online_ui.browser.directory ? online_ui.browser.directory : online_ui.browser.local;
    }
    else
        net_session_poll(online_ui.session);
    if (online_ui.editing)
    {
#if defined(AP_WEB)
        // keep chat keys across extra platform polls during presentation
        if (online_ui.edit.text == online_ui.chat)
        {
            sint32 key;
            while ((key = online_web_chat_key()) != 0)
            {
                if (key == '\r' || key == 27)
                {
                    online_edit_end(key == '\r' ? XPORT_TEXT_ACCEPT : XPORT_TEXT_CANCEL);
                    break;
                }
                online_edit_character((char)key);
            }
            return;
        }
#endif
        if (online_ui.replace_name && online_ui.edit.serial != xport_text.serial && (xport_text.text[0] || xport_text.erase[0]))
        {
            online_ui.replace_name = 0;
            online_ui.edit.length = 0;
            online_ui.name[0] = 0;
        }
        action = text_edit_apply(&online_ui.edit);
        if (action)
            online_edit_end(action);
    }
}

sint32 online_ui_location(void)
{
    return online_ui.form;
}

sint32 online_ui_car_abort(void)
{
    if (online_ui.session == NULL)
        return 0;
    const NET_SESSION_VIEW *view = net_session_view(online_ui.session);
    if (online_ui.reservation_end && (!view->admitted || xport_frame() >= online_ui.reservation_end))
        return 1;
    return online_ui.cancel_car_on_start && (!view->admitted || view->room.directory.playing);
}

enum
{
    UI_BG = 0x19130F,
    UI_ROW = 0x2B211A,
    UI_FOCUS = 0x423323,
    UI_GOLD = 0x45B6FF,
    UI_WHITE = 0x808080,
    UI_MUTED = 0x706154,
    UI_ACCENT = 0x25A0FF,
    UI_GREEN = 0x65BB63
};

#if defined(AP_WEB)
// clang-format off
EM_JS(sint32, online_web_click, (sint32 mode), {
    const canvas = Module['canvas'];
    if (mode === 1 && !canvas.v8Click) {
        canvas.v8Click = e => {
            if (e.button !== 0 || !e.isPrimary) return;
            const r = canvas.getBoundingClientRect();
            const scale = Math.min(r.width / 640, r.height / 480);
            const x = Math.floor((e.clientX - r.left - r.width / 2) / scale + 320);
            const y = Math.floor((e.clientY - r.top - r.height / 2) / scale + 240);
            if (x >= 0 && x < 640 && y >= 0 && y < 480) canvas.v8Point = y * 640 + x + 1;
        };
        canvas.v8Chat = e => {
            if (e.altKey || e.ctrlKey || e.metaKey || e.isComposing) return;
            const keys = canvas.v8ChatKeys;
            if (!keys) {
                if (e.code === 'KeyT' && !e.repeat) canvas.v8ChatPressed = true;
                return;
            }
            const key = e.key === 'Enter' ? 13 : e.key === 'Escape' ? 27 :
                e.key === 'Backspace' ? 8 : /^[A-Za-z0-9 ]$/.test(e.key) ? e.key.charCodeAt(0) : 0;
            if (!key) return;
            e.preventDefault();
            if (keys.length < 128 || key === 13 || key === 27) keys.push(key);
        };
        window.addEventListener('keydown', canvas.v8Chat, true);
        canvas.addEventListener('pointerdown', canvas.v8Click);
    } else if (mode === 0 && canvas.v8Click) {
        canvas.removeEventListener('pointerdown', canvas.v8Click);
        window.removeEventListener('keydown', canvas.v8Chat, true);
        delete canvas.v8Chat;
        delete canvas.v8Click;
    }
    const point = canvas.v8Point || 0;
    canvas.v8Point = 0;
    const chat = canvas.v8ChatPressed;
    canvas.v8ChatPressed = false;
    return point | (chat ? 0x80000 : 0);
});
// clang-format on
#endif

static void online_pointer(sint32 active)
{
#if defined(AP_WEB)
    online_web_click(active);
#elif defined(AP_WIN)
    XportDesktopInput mouse;
    online_ui.mouse_down = active && xport_desktop_input(&mouse) && mouse.keys[1];
#else
    (void)active;
#endif
}

static sint32 online_click(sint32 *x, sint32 *y)
{
#if defined(AP_WEB)
    sint32 event = online_web_click(2);
    online_ui.chat_key = (event & 0x80000) != 0;
    sint32 point = (event & 0x7FFFF) - 1;
    if (point < 0)
        return 0;
    *x = point % 640;
    *y = point / 640;
    return 1;
#elif defined(AP_WIN)
    XportDesktopInput mouse;
    sint32 w, h, down;
    if (!xport_desktop_input(&mouse))
        return 0;
    online_ui.chat_key = mouse.keys['T'] && !online_ui.chat_down;
    online_ui.chat_down = mouse.keys['T'];
    down = mouse.keys[1] && !online_ui.mouse_down;
    online_ui.mouse_down = mouse.keys[1];
    if (!down || mouse.width <= 0 || mouse.height <= 0)
        return 0;
    w = mouse.width;
    h = mouse.height;
    if (w * 3 > h * 4)
        w = h * 4 / 3;
    else
        h = w * 3 / 4;
    if (!w || !h)
        return 0;
    *x = (mouse.x - (mouse.width - w) / 2) * 640 / w;
    *y = (mouse.y - (mouse.height - h) / 2) * 480 / h;
    return *x >= 0 && *x < 640 && *y >= 0 && *y < 480;
#else
    return 0;
#endif
}

static void online_box(sint32 x, sint32 y, sint32 w, sint32 h, uint32 color)
{
    PSX_RECT rect = {(sint16)x, (sint16)y, (sint16)w, (sint16)h};
    video_draw_solid_rect(&rect, color);
}

static void online_label(FONT *font, const char *text, sint32 x, sint32 y, sint32 width, uint32 color, uint32 align)
{
    PSX_RECT area = {(sint16)x, (sint16)(y - 5), (sint16)width, (sint16)(font->line_height + 2)};
    char clipped[128];
    if (font_measure(font, (const uint8 *)text) > (uint32)width)
    {
        size_t length = strlen(text);
        if (length > sizeof(clipped) - 4)
            length = sizeof(clipped) - 4;
        memcpy(clipped, text, length);
        do
        {
            memcpy(clipped + --length, "...", 4);
        } while (length && font_measure(font, (const uint8 *)clipped) > (uint32)width);
        text = clipped;
    }
    font->tint.rgbc = (font->tint.rgbc & 0xFF000000) | color;
    font_draw_aligned(font, (const uint8 *)text, &area, align, 0, 0);
}

static void online_button(FONT *font, const char *text, sint32 x, sint32 y, sint32 w, sint32 focus)
{
    online_box(x, y, w, 30, focus ? UI_FOCUS : UI_ROW);
    if (focus)
        online_box(x, y + 27, w, 3, UI_GOLD);
    online_label(font, text, x + 4, y + 6, w - 8, focus ? UI_ACCENT : UI_WHITE, 2);
}

static void online_entry(FONT *font, const char *text, sint32 x, sint32 y, sint32 w)
{
    while (*text && font_measure(font, (const uint8 *)text) > (uint32)(w - 5))
    {
        ++text;
    }
    sint32 length = (sint32)font_measure(font, (const uint8 *)text);
    if (online_ui.replace_name)
        online_box(x - 2, y, length + 4, 19, 0x935221);
    online_label(font, text, x, y, w, UI_WHITE, 0);
    online_box(x + length + 2, y, 2, 17, UI_GOLD);
}

static char online_key_character(uint32 key)
{
    char letter = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"[key];
    return online_ui.lower && letter >= 'A' ? (char)(letter + 'a' - 'A') : letter;
}

static void online_keyboard(FONT *font)
{
    TEXT_EDIT *edit = &online_ui.edit;
    sint32 form = online_ui.form, left = form ? 17 : 140;
    sint32 width = form ? 342 : 360, step = width / 9;
    char mask[33] = {0}, count[16];
    const char *label = edit->text == online_ui.chat ? "MESSAGE" : edit->text == online_ui.name ? "SERVER NAME" : "PASSWORD";
    const char *accept = form ? "START  Save" : edit->text == online_ui.chat ? "START  Send" : "START  Join";
    if (edit->text == online_ui.password)
        memset(mask, '*', edit->length);
    online_label(font, label, left, 86, width - 80, UI_ACCENT, 0);
    snprintf(count, sizeof(count), "%u/32", edit->length);
    online_label(font, count, left + width - 80, 86, 80, UI_MUTED, 1);
    online_box(left, 113, width, 34, UI_FOCUS);
    online_entry(font, edit->text == online_ui.password ? mask : edit->text, left + 8, 121, width - 16);
    for (uint32 i = 0; i < 36; ++i)
    {
        char text[2] = {online_key_character(i), 0};
        online_button(font, text, left + (sint32)(i % 9) * step, 163 + (sint32)(i / 9) * 35, step - 3, online_ui.key == i);
    }
    online_button(font, "\200 Space", left, 312, step * 3 - 3, 0);
    online_button(font, "\201 Erase", left + step * 3, 312, step * 3 - 3, 0);
    online_button(font, online_ui.lower ? "L1 ABC" : "L1 abc", left + step * 6, 312, step * 3 - 3, 0);
    if (online_ui.error[0] || online_ui.replace_name)
        online_label(font, online_ui.error[0] ? online_ui.error : "Type to replace name", left, 365, width, UI_WHITE, 2);
    online_box(8, 422, 624, 46, UI_BG);
    online_button(font, accept, 24, 431, 284, 0);
    online_button(font, "\203  Cancel", 320, 431, 296, 0);
}

static void online_keyboard_input(uint32 input, sint32 click, sint32 x, sint32 y)
{
    uint32 pad = input >> 16;
    sint32 left = online_ui.form ? 17 : 140, step = online_ui.form ? 38 : 40;
    if (click)
    {
        if (y >= 431 && y < 461 && x >= 24 && x < 616)
            pad = x < 315 ? PADstart : PADRup;
        else if (x >= left && x < left + 9 * step)
        {
            if (y >= 163 && y < 303)
            {
                online_ui.key = (uint32)((y - 163) / 35 * 9 + (x - left) / step);
                pad = PADRdown;
            }
            else if (y >= 312 && y < 342)
                pad = x < left + step * 3 ? PADRright : x < left + step * 6 ? PADRleft : PADL1;
        }
    }
    if (pad & (PADRup | PADstart))
    {
        online_edit_end(pad & PADRup ? XPORT_TEXT_CANCEL : XPORT_TEXT_ACCEPT);
        return;
    }
    if (pad & PADLup)
        online_ui.key = (online_ui.key + 27) % 36;
    if (pad & PADLdown)
        online_ui.key = (online_ui.key + 9) % 36;
    if (pad & (PADLleft | PADLright))
        online_ui.key = online_ui.key / 9 * 9 + (online_ui.key + (pad & PADLleft ? 8 : 1)) % 9;
    if (pad & PADL1)
        online_ui.lower ^= 1;
    if (!(pad & (PADRdown | PADRleft | PADRright)))
        return;
    online_edit_character(pad & PADRleft ? '\b' : pad & PADRright ? ' ' : online_key_character(online_ui.key));
}

static const sint32 online_rows[] = {50, 96, 144, 174, 204, 234, 264, 294, 324, 378};

void online_ui_location_draw(FONT *font, const char *location)
{
    static const char *const labels[] = {"Server name", "Password", "Players", "Bots", "Frag limit", "Time limit", "Late join", "Reset rules", "Map"};
    char values[9][48] = {{0}};
    sint32 x = 16, w = 344;
    online_box(8, 10, 360, 406, UI_BG);
    online_box(8, 10, 5, 33, UI_GOLD);
    online_label(font, online_ui.creating ? "CREATE SERVER" : "SERVER SETTINGS", 23, 18, 328, UI_ACCENT, 0);
    if (online_ui.editing)
    {
        online_keyboard(font);
        return;
    }
    snprintf(values[0], sizeof(values[0]), "%s", online_ui.name);
    memset(values[1], '*', strlen(online_ui.password));
    if (!values[1][0])
        snprintf(values[1], sizeof(values[1]), "%s", online_ui.password_changed ? "Open" : "Unchanged");
    snprintf(values[2], sizeof(values[2]), "%u", online_ui.settings.maximum);
    snprintf(values[3], sizeof(values[3]), "%s", online_ui.settings.fill_bots ? "On" : "Off");
    snprintf(values[4], sizeof(values[4]), "%u", online_ui.settings.score_limit);
    snprintf(values[5], sizeof(values[5]), "%u min", online_ui.settings.minutes);
    if (!online_ui.settings.score_limit)
        strcpy(values[4], "Unlimited");
    if (!online_ui.settings.minutes)
        strcpy(values[5], "Unlimited");
    snprintf(values[6], sizeof(values[6]), "%s", online_ui.settings.join_in_progress ? "On" : "Off");
    snprintf(values[8], sizeof(values[8]), "%s", location);
    for (uint32 i = 0; i < 9; ++i)
    {
        sint32 y = online_rows[i], focus = online_ui.field == i;
        sint32 h = i < 2 || i == 8 ? 44 : 28;
        online_box(x, y, w, h, focus ? UI_FOCUS : UI_ROW);
        if (focus)
            online_box(x, y, 4, h, UI_GOLD);
        online_label(font, labels[i], 26, y + 4, 160, focus ? UI_ACCENT : UI_MUTED, 0);
        if (i < 2)
        {
            online_label(font, values[i], 26, y + 23, 319, UI_WHITE, 0);
        }
        else if (i != 7)
        {
            online_label(font, "-", 184, y + 4, 24, UI_ACCENT, 2);
            online_label(font, "+", 328, y + 4, 24, UI_ACCENT, 2);
            online_label(font, values[i], i == 8 ? 26 : 208, y + (i == 8 ? 23 : 4), i == 8 ? 322 : 120, UI_WHITE, i == 8 ? 0 : 2);
        }
    }
    online_button(font, online_ui.creating ? "Choose car" : "Save settings", x, 378, w, online_ui.field == 9);
    online_box(8, 422, 624, 48, UI_BG);
    const char *hint = online_ui.field < 2 ? "\202  Edit" : online_ui.field == 7 || online_ui.field == 9 ? "\202  Select" : "\205  Change";
    online_label(font, hint, 20, 436, 280, UI_WHITE, 0);
    online_button(font, "\203  Back", 485, 431, 137, 0);
}

uint32 online_ui_location_input(uint32 input)
{
    sint32 x = 0, y = 0, click = online_click(&x, &y);
    if (online_ui.editing)
    {
        online_keyboard_input(input, click, x, y);
        return 0;
    }
    if (click)
    {
        if (y >= 425 && x >= 485)
            input = 0x00100000;
        else if (x >= 16 && x < 360 && y >= 50 && y < 408)
        {
            uint32 i = 9;
            while (i && y < online_rows[i])
            {
                --i;
            }
            online_ui.field = i;
            input = i < 2 || i == 7 || i == 9 ? 0x00400000 : x < 208 ? 0x80000000 : 0x20000000;
        }
    }
    sint32 direction = (input & 0x20000000) ? 1 : (input & 0x80000000) ? -1 : 0;
    if (online_ui.edit_done)
    {
        online_ui.edit_done = 0;
        return 0;
    }
    if (input & 0x00100000)
    {
        online_ui.canceled = 1;
        return 0x00100000;
    }
    if (input & 0x10000000)
        online_ui.field = (online_ui.field + 9) % 10;
    else if (input & 0x40000000)
        online_ui.field = (online_ui.field + 1) % 10;
    if ((input & 0x08400000) && online_ui.field >= 2 && online_ui.field != 7 && online_ui.field != 9)
        direction = 1;
    if (direction)
    {
        uint32 *number = online_ui.field == 2 ? &online_ui.settings.maximum : online_ui.field == 4 ? &online_ui.settings.score_limit : online_ui.field == 5 ? &online_ui.settings.minutes : NULL;
        if (number != NULL)
        {
            uint32 minimum = online_ui.field == 2 ? 1 : 0;
            uint32 maximum = online_ui.field == 2 ? 8 : 65535;
            if (online_ui.field == 2 && net_session_view(online_ui.session)->admitted)
                minimum = net_session_view(online_ui.session)->room.directory.players;
            if (direction > 0 && *number < maximum)
                ++*number;
            else if (direction < 0 && *number > minimum)
                --*number;
        }
        else if (online_ui.field == 3)
            online_ui.settings.fill_bots = !online_ui.settings.fill_bots;
        else if (online_ui.field == 6)
            online_ui.settings.join_in_progress = !online_ui.settings.join_in_progress;
        else if (online_ui.field == 8)
            return direction > 0 ? 0x40000000 : 0x10000000;
    }
    if (input & 0x08400000)
    {
        if (online_ui.field < 2)
        {
            online_edit_begin(online_ui.field == 0 ? online_ui.name : online_ui.password, 33);
        }
        else if (online_ui.field == 7)
        {
            uint32 location = online_ui.settings.stage;
            online_defaults(&online_ui.settings);
            online_ui.settings.stage = location;
        }
        else if (online_ui.field == 9)
        {
            if (online_ui.name[0])
                return 0x00400000;
            online_ui.field = 0;
        }
    }
    return 0;
}

static void online_panel_begin(ONLINE_PANEL *panel)
{
    memset(panel, 0, sizeof(*panel));
    if (online_ui.failed)
        return;
    transition_stop(0);
    SetDispMask(0);
    video_setup_bitmap_disp(0);
    if (!hd_menu_begin(shell_session.background, shell_session.background_bytes))
    {
        online_ui.failed = 1;
        XASSERT(0);
        return;
    }
    online_pointer(1);
    panel->font = shell_font_create(SHELL_FONT_MENU, 1);
    panel->title = shell_font_create(SHELL_FONT_TITLE, 1);
    if (panel->font == NULL || panel->title == NULL)
    {
        online_ui.failed = 1;
        XASSERT(0);
        return;
    }
    SetDispMask(1);
    hd_clock_reset(&panel->clock, xport_frame(), 1);
}

static void online_panel_end(ONLINE_PANEL *panel)
{
    online_pointer(0);
    if (panel->frame_open)
    {
        gpu_frame_end();
        panel->frame_open = 0;
    }
    if (!online_ui.failed && !hd_menu_transition_source())
    {
        online_ui.failed = 1;
        XASSERT(0);
    }
    hd_menu_end();
    if (panel->font)
        font_destroy(panel->font);
    if (panel->title)
        font_destroy(panel->title);
    video_select_buffer(video_state.ot_buffer_idx);
    if (!online_ui.failed)
        transition_start(1);
}

static uint32 online_panel_input(ONLINE_PANEL *panel)
{
    uint32 due, step, input = 0;
    sint32 reset;
    xport_poll();
    online_ui_poll();
    if (hd_menu_mode())
        hd_clock_reset(&panel->clock, xport_frame(), 1);
    due = hd_clock_due(&panel->clock, xport_frame(), &reset);
    for (step = 0; step < due; ++step)
    {
        hd_clock_step(&panel->clock);
        input_poll();
        input |= input_buttons.pad[0] | input_buttons.pad[1];
    }
    gpu_frame_begin();
    panel->frame_open = 1;
    if (!hd_menu_ui_begin())
    {
        online_ui.failed = 1;
        XASSERT(0);
    }
    else
    {
        online_box(8, 12, 624, 456, UI_BG);
        online_box(8, 12, 6, 48, UI_GOLD);
        online_box(24, 66, 592, 2, UI_FOCUS);
    }
    return input;
}

static const char *online_status(const char *error)
{
    static const struct
    {
        const char *code, *text;
    } messages[] = {
        {"transport_error",   "Cannot reach room directory"            },
        {"wrong_password",    "Incorrect password"                     },
        {"room_full",         "Server is full"                         },
        {"stale_room",        "Room changed. Please try again"         },
        {"match_in_progress", "This match does not allow new players"  },
        {"member_not_found",  "Your place in this room has expired"    },
        {"already_connected", "This player is already connected"       },
        {"host_required",     "Only the host can change these settings"},
        {"not_found",         "Server is no longer available"          },
        {"room_not_found",    "Server is no longer available"          },
        {"admission_expired", "Your place in this room has expired"    },
        {"stale_connection",  "This connection has expired"            },
        {"identity_limit",    "Server player history is full"          },
        {"join_denied",       "Server refused admission"               },
        {"directory_full",    "Server list is full"                    },
        {"rate_limited",      "Too many requests. Retrying"            },
    };

    uint32 index;
    for (index = 0; index < sizeof(messages) / sizeof(*messages); ++index)
    {
        if (!strcmp(error, messages[index].code))
            return messages[index].text;
    }
    return strchr(error, '_') == NULL ? error : "Connection failed";
}

static void online_panel_present(ONLINE_PANEL *panel, const char *title, sint32 lobby)
{
    uint64 field;
    float fraction;
    const NET_SESSION_VIEW *view = net_session_view(online_ui.session);
    char heading[49];
    uint32 index;
    snprintf(heading, sizeof(heading), "%s", title);
    for (index = 0; heading[index]; ++index)
    {
        if (heading[index] >= 'a' && heading[index] <= 'z')
            heading[index] -= 'a' - 'A';
    }
    online_label(font_measure(panel->title, (const uint8 *)heading) <= 592 ? panel->title : panel->font, heading, 24, 23, 592, UI_ACCENT, 0);
    const char *status = online_ui.error[0] ? online_ui.error : online_status(view->error);
    if (online_ui.browsing && online_ui.browser.local && !online_ui.error[0] && view->error[0])
        status = "Directory offline";
    if (status[0])
        online_label(panel->font, status, 24, 404, 592, UI_ACCENT, 0);
    if (!online_ui.editing)
    {
        online_label(panel->font, "\202  OK", 398, 438, 96, UI_WHITE, 0);
        online_button(panel->font, lobby ? "\203 Leave" : "\203 Back", 494, 431, 122, 0);
    }
    sint32 valid = hd_menu_ui_end();
    if (valid && !hd_menu_active())
        valid = hd_menu_og_frame();
    gpu_frame_end();
    panel->frame_open = 0;
    fraction = xport_frame_fract(&field);
    if (valid)
        valid = hd_menu_present(hd_clock_phase(&panel->clock, field, fraction));
    if (!valid)
    {
        online_ui.failed = 1;
        XASSERT(0);
    }
    online_ui_poll();
}

static sint32 online_password(void)
{
    ONLINE_PANEL panel;
    sint32 accepted = 0, done = 0;
    online_panel_begin(&panel);
    online_ui.password[0] = '\0';
    online_edit_begin(online_ui.password, sizeof(online_ui.password));
    while (!done && !online_ui.failed)
    {
        uint32 input = online_panel_input(&panel);
        if (online_ui.failed)
            break;
        sint32 x = 0, y = 0, click = online_click(&x, &y);
        if (online_ui.editing)
            online_keyboard_input(input, click, x, y);
        if (online_ui.edit_done)
        {
            accepted = online_ui.edit_done == XPORT_TEXT_ACCEPT;
            done = 1;
        }
        if (online_ui.editing)
            online_keyboard(panel.font);
        online_panel_present(&panel, online_ui.joining_name, 0);
    }
    online_ui.edit_done = 0;
    online_panel_end(&panel);
    if (accepted)
        online_ui.error[0] = '\0';
    return accepted;
}

static sint32 online_settings_screen(sint32 create)
{
    uint32 location;
    if (create)
    {
        online_defaults(&online_ui.settings);
        snprintf(online_ui.name, sizeof(online_ui.name), "V8 DeathMatch");
        online_ui.password[0] = '\0';
    }
    else
    {
        const NET_SESSION_VIEW *view = net_session_view(online_ui.session);
        online_ui.settings = view->room.settings;
        snprintf(online_ui.name, sizeof(online_ui.name), "%s", view->room.directory.name);
        online_ui.password[0] = '\0';
    }
    online_ui.password_changed = create;
    online_ui.field = 0;
    online_ui.form = 1;
    online_ui.creating = create;
    online_ui.canceled = 0;
    online_ui.error[0] = 0;
    online_pointer(1);
    match_state.arena = (uint8)online_ui.settings.stage;
    location = shell_select_location(0);
    online_pointer(0);
    online_ui.form = 0;
    online_ui.edit_done = 0;
    if (online_ui.editing)
        online_edit_end(XPORT_TEXT_CANCEL);
    transition_start(1);
    if (online_ui.canceled)
        return 0;
    online_ui.settings.stage = location;
    return 1;
}

static sint32 online_choose_car(sint32 initial)
{
    uint32 car;
    online_ui.cancel_car_on_start = !initial;
    if (initial && net_session_view(online_ui.session)->admitted)
        online_ui.reservation_end = xport_frame() + FIELD_RATE * 180;
    car = shell_select_car(0, 0);
    sint32 aborted = online_ui_car_abort();
    if (aborted && online_ui.reservation_end && net_session_view(online_ui.session)->admitted)
        snprintf(online_ui.error, sizeof(online_ui.error), "Car selection timed out");
    online_ui.reservation_end = 0;
    online_ui.cancel_car_on_start = 0;
    transition_start(1);
    if (aborted)
        return 0;
    if (input_buttons.pad[0] & 0x00100000)
        return 0;
    online_ui.car = car;
    const NET_SESSION_VIEW *view = net_session_view(online_ui.session);
    online_ui.ready = !view->admitted || view->token == view->room.directory.host || view->room.directory.playing;
    if (net_session_select(online_ui.session, car, profile_player_name(car), online_ui.ready) != NET_OK)
    {
        snprintf(online_ui.error, sizeof(online_ui.error), "Invalid player name");
        return 0;
    }
    return 1;
}

static void online_lobby_draw(ONLINE_PANEL *panel)
{
    const NET_SESSION_VIEW *view = net_session_view(online_ui.session);
    char line[128];
    uint32 index, first;
    FONT *font = panel->font;
    const NET_SESSION_SETTINGS *settings = &view->room.settings;
    sint32 host = view->admitted && view->token == view->room.directory.host;
    if (!view->admitted)
    {
        online_label(font, "Connecting to server", 24, 94, 592, UI_WHITE, 0);
        return;
    }
    if (online_ui.editing)
    {
        online_keyboard(font);
        return;
    }
    if (view->room.compatible)
        online_label(font, (const char *)shell_location(settings->stage)->name, 24, 76, 325, UI_WHITE, 0);
    char frags[24] = "No frag limit", time[24] = "No timer";
    if (settings->score_limit)
        snprintf(frags, sizeof(frags), "%u frags", settings->score_limit);
    if (settings->minutes)
        snprintf(time, sizeof(time), "%u min", settings->minutes);
    snprintf(line, sizeof(line), "%s   %s", frags, time);
    online_label(font, line, 350, 76, 266, UI_MUTED, 1);
    snprintf(line, sizeof(line), "DRIVERS   %u/%u", view->room.directory.players, settings->maximum);
    online_label(font, line, 24, 104, 243, UI_ACCENT, 0);
    online_label(font, "CAR", 274, 104, 182, UI_MUTED, 0);
    online_label(font, "STATUS", 460, 104, 150, UI_MUTED, 1);
    for (index = 0; index < view->player_count; ++index)
    {
        const NET_SESSION_PLAYER *player = &view->players[index];
        sint32 y = 127 + (sint32)index * 20;
        if (player->token == view->token)
        {
            online_box(20, y - 1, 596, 20, UI_FOCUS);
            online_box(20, y - 1, 3, 20, UI_GOLD);
        }
        online_label(font, player->name, 28, y, 238, UI_WHITE, 0);
        online_label(font, (const char *)shell_characters[player->choice].vehicle_name, 274, y, 186, UI_MUTED, 0);
        online_label(font, !player->ready ? "Not ready" : player->token == view->room.directory.host ? "Host" : "Ready", 462, y, 148, player->ready ? UI_GREEN : UI_MUTED, 1);
    }
    sint32 top = 132 + (sint32)view->player_count * 20;
    if (top < 206)
        top = 206;
    online_box(24, top - 4, 592, 1, UI_FOCUS);
    online_label(font, "CHAT", 24, top + 1, 160, UI_ACCENT, 0);
    if (!view->chat_count)
        online_label(font, "No messages yet", 24, top + 24, 592, UI_MUTED, 0);
    uint32 rows = (uint32)(350 - top - 21) / 18;
    uint32 used = 0;
    first = view->chat_count;
    while (first)
    {
        uint32 lines = font_measure(font, (const uint8 *)view->chat[first - 1].text) > 420 ? 2 : 1;
        if (used + lines > rows)
            break;
        used += lines;
        --first;
    }
    sint32 y = top + 21;
    for (index = first; index < view->chat_count; ++index)
    {
        const char *message = view->chat[index].text;
        online_label(font, view->chat[index].name, 24, y, 164, UI_MUTED, 0);
        if (font_measure(font, (const uint8 *)message) > 420)
        {
            char part[NET_SESSION_TEXT_LIMIT + 1];
            size_t split = strlen(message);
            memcpy(part, message, split + 1);
            while (split && font_measure(font, (const uint8 *)part) > 420)
            {
                part[--split] = 0;
            }
            online_label(font, part, 196, y, 420, UI_WHITE, 0);
            message += split;
            y += 18;
        }
        online_label(font, message, 196, y, 420, UI_WHITE, 0);
        y += 18;
    }
    if (!net_session_host_connected(online_ui.session))
        online_label(font, "Connecting to host", 24, 362, 592, UI_ACCENT, 0);
    else if (view->room.directory.playing && !view->finished)
        online_label(font, "Preparing match", 24, 362, 592, UI_ACCENT, 0);
    else
    {
        online_button(font, online_ui.action == 0 ? "\202 Chat" : "Chat", 24, 355, 132, online_ui.action == 0);
        if (!view->room.directory.playing)
        {
            online_button(font, "\201 Car", 162, 355, 116, online_ui.action == 1);
            if (host)
            {
                online_button(font, "\200 Settings", 284, 355, 155, online_ui.action == 2);
                online_button(font, net_session_can_start(online_ui.session) ? "START" : "Waiting", 445, 355, 171, online_ui.action == 3);
            }
            else
                online_button(font, online_ui.ready ? "Unready" : "Ready", 284, 355, 332, online_ui.action == 2);
        }
        else
            online_label(font, "Waiting for players to return", 167, 361, 449, UI_MUTED, 1);
    }
}

static uint32 online_lobby_input(const NET_SESSION_VIEW *view, uint32 input)
{
    sint32 x = 0, y = 0, click = online_click(&x, &y);
    if (online_ui.editing || online_ui.edit_done)
    {
        if (online_ui.editing)
            online_keyboard_input(input, click, x, y);
        return 0;
    }
    if (click && y >= 428 && x >= 494)
        return 0x00100000;
    if (!view->admitted || (view->room.directory.playing && !view->finished) || !net_session_host_connected(online_ui.session))
        return input & 0x00100000;
    uint32 count = view->room.directory.playing ? 1 : view->token == view->room.directory.host ? 4 : 3;
    static const uint32 commands[] = {0x00400000, 0x00800000, 0x00200000, 0x08000000};
    if (online_ui.action >= count)
        online_ui.action = 0;
    if (input & 0x90000000)
        online_ui.action = (online_ui.action + count - 1) % count;
    if (input & 0x60000000)
        online_ui.action = (online_ui.action + 1) % count;
    if (click && y >= 355 && y < 385 && x >= 24 && x < 616)
    {
        uint32 action = x < 159 ? 0 : x < 281 ? 1 : count == 3 || x < 442 ? 2 : 3;
        if (action < count)
        {
            online_ui.action = action;
            return commands[action];
        }
    }
    if ((click && y >= 206 && y >= 132 + (sint32)view->player_count * 20 && y < 350) || online_ui.chat_key || xport_text.text[0] == 't' || xport_text.text[0] == 'T')
        return commands[0];
    if (input & 0x00400000)
        return commands[online_ui.action];
    return input;
}

static sint32 online_lobby(sint32 choose)
{
    ONLINE_PANEL panel;
    sint32 leaving = choose < 0, admission_failed = 0, play = 0;
    uint32 owner = 0;
    online_ui.browsing = 0;
    online_ui.action = 0;
    online_panel_begin(&panel);
    for (; !online_ui.failed;)
    {
        uint32 input = online_panel_input(&panel);
        if (online_ui.failed)
            break;
        const NET_SESSION_VIEW *view = net_session_view(online_ui.session);
        if (!leaving && view->admitted && owner != view->room.directory.host)
        {
            owner = view->room.directory.host;
            online_ui.action = 0;
            if (!choose && !view->room.directory.playing && owner == view->token && !online_ui.ready)
            {
                if (net_session_select(online_ui.session, online_ui.car, profile_player_name(online_ui.car), 1) == NET_OK)
                    online_ui.ready = 1;
            }
        }
        sint32 edit_was_active = online_ui.editing || online_ui.edit_done;
        input = online_lobby_input(view, input);
        // keep the unsent draft when the host starts a match
        if (edit_was_active && view->room.directory.playing && !view->finished)
        {
            if (online_ui.editing)
                online_edit_end(0);
            online_ui.edit_done = 0;
        }
        if (online_ui.edit_done)
        {
            if (online_ui.edit_done == XPORT_TEXT_ACCEPT && online_ui.chat[0])
            {
                if (net_session_chat(online_ui.session, online_ui.chat) == NET_OK)
                    online_ui.chat[0] = '\0';
                else
                    snprintf(online_ui.error, sizeof(online_ui.error), "Message could not be sent");
            }
            online_ui.edit_done = 0;
        }
        if (!edit_was_active && input & 0x00100000)
        {
            if (leaving || (!view->admitted && !view->busy))
                leaving = 2;
            else if (net_session_leave(online_ui.session) == NET_OK)
                leaving = 1;
        }
        else if (!edit_was_active && !leaving && view->admitted && !view->busy && (!view->room.directory.playing || view->finished))
        {
            if (input & 0x00800000 && !view->room.directory.playing)
            {
                net_session_select(online_ui.session, online_ui.car, profile_player_name(online_ui.car), 0);
                choose = 2;
            }
            else if (input & 0x00200000 && !view->room.directory.playing)
            {
                if (view->token == view->room.directory.host)
                    choose = 3;
                else if (net_session_select(online_ui.session, online_ui.car, profile_player_name(online_ui.car), !online_ui.ready) == NET_OK)
                    online_ui.ready = !online_ui.ready;
            }
            else if (input & 0x00400000)
                online_edit_begin(online_ui.chat, sizeof(online_ui.chat));
            else if (input & 0x08000000 && net_session_can_start(online_ui.session))
                net_session_start(online_ui.session);
        }
        for (uint32 index = 0; !leaving && index < view->player_count; ++index)
        {
            if (view->players[index].token == view->token && view->players[index].resume < 0)
            {
                snprintf(online_ui.error, sizeof(online_ui.error), "Not in this match");
                if (net_session_leave(online_ui.session) == NET_OK)
                    leaving = 1;
            }
        }
        online_lobby_draw(&panel);
        online_panel_present(&panel, view->room.directory.name[0] ? view->room.directory.name : online_ui.joining_name[0] ? online_ui.joining_name : "LOBBY", 1);
        if (view->admitted && (strcmp(online_ui.remembered_room, view->room.directory.id) || view->token != online_ui.remembered || net_session_connection(online_ui.session, view->token) != online_ui.remembered_connection))
        {
            memcpy(online_ui.remembered_room, view->room.directory.id, sizeof(online_ui.remembered_room));
            online_ui.remembered = view->token;
            online_ui.remembered_connection = net_session_connection(online_ui.session, view->token);
            if (profile_remember_room(view->room.directory.id, view->token) < 0)
                snprintf(online_ui.error, sizeof(online_ui.error), "Could not save reconnect token");
        }
        if (!leaving && !view->admitted && !view->busy && view->error[0])
        {
            admission_failed = 1;
            break;
        }
        if (leaving == 2 || (leaving && !view->busy))
            break;
        if (!leaving && !choose && !online_ui.editing && view->room.directory.playing && online_game_begin(online_ui.session))
        {
            play = 1;
            break;
        }
        if (!leaving && choose && view->admitted && !view->busy)
        {
            sint32 can_choose = choose != 2;
            uint32 index;
            for (index = 0; index < view->player_count; ++index)
            {
                if (view->players[index].token == view->token && !view->players[index].ready)
                    can_choose = 1;
            }
            if (!can_choose || (choose != 1 && view->room.directory.playing))
            {
                if (view->room.directory.playing)
                    choose = 0;
                continue;
            }
            online_panel_end(&panel);
            if (choose == 3)
            {
                if (online_settings_screen(0) && net_session_configure(online_ui.session, online_ui.name, online_ui.password_changed ? online_ui.password : NULL, &online_ui.settings) != NET_OK)
                    snprintf(online_ui.error, sizeof(online_ui.error), "Could not change server settings");
            }
            else if (!online_choose_car(choose == 1))
            {
                if (choose == 1)
                {
                    net_session_leave(online_ui.session);
                    leaving = 1;
                }
                else
                    net_session_select(online_ui.session, online_ui.car, profile_player_name(online_ui.car), online_ui.ready);
            }
            choose = 0;
            online_panel_begin(&panel);
        }
    }
    if (online_ui.editing)
        online_edit_end(XPORT_TEXT_CANCEL);
    online_panel_end(&panel);
    return play ? 2 : !admission_failed;
}

sint32 online_ui_pending(void)
{
    return online_ui.session != NULL ? online_ui.leaving_game : 0;
}

void online_ui_game_exit(uint32 match, sint32 finished)
{
    if (online_ui.session != NULL)
    {
        if (finished && net_session_return(online_ui.session, match, net_session_view(online_ui.session)->finished) == NET_OK)
        {
            online_ui.leaving_game = 2;
            game_flow.phase = 4;
        }
        else
        {
            net_session_leave(online_ui.session);
            online_ui.leaving_game = 1;
        }
    }
}

sint32 online_ui_run(void)
{
    ONLINE_PANEL panel;
    uint32 selected = 0;
    char highlighted[37] = {0};
    ONLINE_BROWSER *browser = &online_ui.browser;
    if (online_ui_pending())
    {
        sint32 lobby = online_ui.leaving_game == 2;
        online_ui.leaving_game = 0;
        if (online_lobby(lobby ? 0 : -1) == 2)
            return 1;
        online_browser_close(browser);
        memset(&online_ui, 0, sizeof(online_ui));
        return 0;
    }
    memset(&online_ui, 0, sizeof(online_ui));
    online_ui.session = online_browser_open(browser, getenv("V8_NET_DIRECTORY"));
    if (online_ui.session == NULL)
        return 0;
    online_panel_begin(&panel);
    for (; !online_ui.failed;)
    {
        online_ui.browsing = 1;
        uint32 input = online_panel_input(&panel), index, first;
        if (online_ui.failed)
            break;
        // keep the same room selected across asynchronous list changes
        if (selected >= 2)
        {
            for (index = 0; index < browser->count; ++index)
            {
                if (!strcmp(highlighted, browser->rooms[index]->directory.id))
                    break;
            }
            if (index == browser->count)
            {
                selected = 1;
                input &= ~0x08400000u;
                snprintf(online_ui.error, sizeof(online_ui.error), "Server is no longer available");
            }
            else
                selected = index + 2;
        }
        sint32 x, y;
        first = selected > 8 ? selected - 8 : 0;
        if (online_click(&x, &y))
        {
            if (y >= 428 && x >= 494)
                input = 0x00100000;
            else if (x >= 24 && x < 616 && y >= 80 && y < 110)
            {
                selected = x < 320 ? 0 : 1;
                input = 0x00400000;
            }
            else if (x >= 24 && x < 616 && y >= 148 && y < 400)
            {
                uint32 row = first + (y - 148) / 36;
                if (row < browser->count)
                {
                    selected = row + 2;
                    input = 0x00400000;
                }
            }
        }
        if (input & 0x10000000 && selected)
            --selected;
        else if (input & 0x40000000 && selected < browser->count + 1)
            ++selected;
        else if (selected < 2 && (input & 0xA0000000))
            selected ^= 1;
        if (selected >= 2)
            memcpy(highlighted, browser->rooms[selected - 2]->directory.id, sizeof(highlighted));
        first = selected > 8 ? selected - 8 : 0;
        online_button(panel.font, "Create server", 24, 80, 292, selected == 0);
        online_button(panel.font, "Refresh", 324, 80, 292, selected == 1);
        char line[80];
        snprintf(line, sizeof(line), "SERVERS   %u", browser->count);
        online_label(panel.font, line, 24, 121, 274, UI_ACCENT, 0);
        online_label(panel.font, "Players", 308, 121, 94, UI_MUTED, 2);
        online_label(panel.font, "Status", 410, 121, 112, UI_MUTED, 2);
        online_label(panel.font, "Access", 526, 121, 90, UI_MUTED, 2);
        if (!browser->count)
            online_label(panel.font, "No servers listed. Create one or refresh.", 24, 216, 592, UI_MUTED, 2);
        for (index = first; index < browser->count && index < first + 7; ++index)
        {
            const NET_SESSION_ROOM *room = browser->rooms[index];
            sint32 top = 148 + (sint32)(index - first) * 36;
            sint32 focus = index + 2 == selected;
            online_box(24, top, 592, 35, focus ? UI_FOCUS : UI_ROW);
            if (focus)
                online_box(24, top, 4, 35, UI_GOLD);
            online_label(panel.font, room->directory.name, 34, top, 266, focus ? UI_ACCENT : UI_WHITE, 0);
            online_label(panel.font, room->compatible ? (const char *)shell_location(room->settings.stage)->name : "Different version", 34, top + 16, 266, UI_MUTED, 0);
            snprintf(line, sizeof(line), "%u / %u", room->directory.players, room->directory.maximum);
            online_label(panel.font, line, 308, top + 8, 94, UI_WHITE, 2);
            online_label(panel.font, room->directory.players >= room->directory.maximum ? "Full" : room->directory.playing ? "In game" : "Lobby", 410, top + 8, 112, UI_WHITE, 2);
            online_label(panel.font, room->directory.protected_room ? "Locked" : "Open", 526, top + 8, 90, room->directory.protected_room ? UI_ACCENT : UI_GREEN, 2);
        }
        online_panel_present(&panel, "MULTIPLAYER", 0);
        if (input & 0x00100000)
            break;
        if (input & 0x00800000)
            online_browser_refresh(browser);
        if (!(input & 0x08400000))
            continue;
        online_ui.error[0] = '\0';
        if (selected == 1)
        {
            online_browser_refresh(browser);
            continue;
        }
        if (!selected)
        {
            online_panel_end(&panel);
            if (online_settings_screen(1) && online_choose_car(1))
            {
                snprintf(online_ui.joining_name, sizeof(online_ui.joining_name), "%s", online_ui.name);
                online_ui.browsing = 0;
                online_ui.session = online_browser_host(browser);
                if (net_session_select(online_ui.session, online_ui.car, profile_player_name(online_ui.car), 1) != NET_OK ||
                    net_session_create(online_ui.session, online_ui.name, online_ui.password, &online_ui.settings) != NET_OK)
                    snprintf(online_ui.error, sizeof(online_ui.error), "Could not create server");
                else if (online_lobby(0) == 2)
                    return 1;
            }
        }
        else
        {
            if (selected - 2 >= browser->count || strcmp(highlighted, browser->rooms[selected - 2]->directory.id))
            {
                snprintf(online_ui.error, sizeof(online_ui.error), "Server list changed. Please try again");
                continue;
            }
            NET_SESSION_ROOM room = *browser->rooms[selected - 2];
            NET_SESSION *route = browser->routes[selected - 2];
            if (!room.compatible)
            {
                snprintf(online_ui.error, sizeof(online_ui.error), "Different game version");
                continue;
            }
            if (room.directory.players >= room.directory.maximum || (room.directory.playing && !room.settings.join_in_progress && !profile_room_token(room.directory.id)))
            {
                snprintf(online_ui.error, sizeof(online_ui.error), "%s", room.directory.players >= room.directory.maximum ? "Server is full" : "This match does not allow new players");
                continue;
            }
            online_ui.browsing = 0;
            online_ui.session = route;
            online_panel_end(&panel);
            snprintf(online_ui.joining_name, sizeof(online_ui.joining_name), "%s", room.directory.name);
            while (!online_ui.failed)
            {
                if (room.directory.protected_room && !online_password())
                    break;
                if (!room.directory.protected_room)
                    online_ui.password[0] = '\0';
                if (net_session_join(online_ui.session, room.directory.id, online_ui.password, profile_room_token(room.directory.id)) != NET_OK)
                {
                    snprintf(online_ui.error, sizeof(online_ui.error), "Could not join server");
                    break;
                }
                {
                    sint32 result = online_lobby(1);
                    if (result == 2)
                        return 1;
                    // leaving clears the listing along with the lobby
                    if (!net_session_view(online_ui.session)->room_count)
                    {
                        selected = 1;
                        highlighted[0] = 0;
                    }
                    if (result)
                        break;
                }
                snprintf(online_ui.error, sizeof(online_ui.error), "%s", online_status(net_session_view(online_ui.session)->error));
                if (strcmp(net_session_view(online_ui.session)->error, "wrong_password"))
                    break;
                room.directory.protected_room = 1;
            }
        }
        online_browser_refresh(browser);
        online_panel_begin(&panel);
    }
    online_panel_end(&panel);
    if (online_ui.editing)
        online_edit_end(XPORT_TEXT_CANCEL);
    online_browser_close(browser);
    memset(&online_ui, 0, sizeof(online_ui));
    return 0;
}

#endif
