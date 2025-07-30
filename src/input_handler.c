#include "../include/input_handler.h"
#include "../include/rdp_types.h"
#include <X11/Xlib.h>
#include <X11/extensions/XTest.h>
#include <X11/keysym.h>
#include <arpa/inet.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>


input_handler_t *input_handler_create() {
    input_handler_t *handler = malloc(sizeof(input_handler_t));
    if (!handler) {
        return NULL;
    }
    memset(handler, 0, sizeof(input_handler_t));
    return handler;
}

void input_handler_destroy(input_handler_t *handler) {
    if (handler) {
        if (handler->display) {
            XCloseDisplay(handler->display);
        }
        free(handler);
    }
}

int input_handler_init(input_handler_t *handler) {
    handler->display = XOpenDisplay(NULL);
    if (!handler->display) {
        printf("Не удалось открыть дисплей для обработки ввода\n");
        return RDP_ERROR_GENERAL;
    }

    handler->screen_number = DefaultScreen(handler->display);

    int event_base, error_base;
    int major_version, minor_version;

    if (XTestQueryExtension(handler->display, &event_base, &error_base,
                            &major_version, &minor_version)) {
        handler->xtest_available = true;
        printf("XTest расширение доступно (версия %d.%d)\n",
               major_version, minor_version);
    } else {
        printf("XTest расширение недоступно\n");
        handler->xtest_available = false;
        return RDP_ERROR_GENERAL;
    }

    return RDP_SUCCESS;
}

int input_handler_process_mouse(input_handler_t *handler,
                                const rdp_mouse_event_t *event) {
    if (!handler || !handler->xtest_available || !event) {
        return RDP_ERROR_GENERAL;
    }

    uint16_t x = ntohs(event->x);
    uint16_t y = ntohs(event->y);
    uint16_t buttons = ntohs(event->buttons);

    printf("Событие мыши: x=%d, y=%d, кнопки=0x%04X\n", x, y, buttons);

    // Перемещение курсора
    XTestFakeMotionEvent(handler->display, handler->screen_number, x, y, 0);

    // Обработка нажатий кнопок
    static uint16_t prev_buttons = 0;
    uint16_t button_changes = buttons ^ prev_buttons;

    if (button_changes & RDP_MOUSE_LEFT_BUTTON) {
        bool pressed = (buttons & RDP_MOUSE_LEFT_BUTTON) != 0;
        XTestFakeButtonEvent(handler->display, 1, pressed, 0);
        printf("Левая кнопка мыши: %s\n", pressed ? "нажата" : "отпущена");
    }

    if (button_changes & RDP_MOUSE_RIGHT_BUTTON) {
        bool pressed = (buttons & RDP_MOUSE_RIGHT_BUTTON) != 0;
        XTestFakeButtonEvent(handler->display, 3, pressed, 0);
        printf("Правая кнопка мыши: %s\n", pressed ? "нажата" : "отпущена");
    }

    if (button_changes & RDP_MOUSE_MIDDLE_BUTTON) {
        bool pressed = (buttons & RDP_MOUSE_MIDDLE_BUTTON) != 0;
        XTestFakeButtonEvent(handler->display, 2, pressed, 0);
        printf("Средняя кнопка мыши: %s\n", pressed ? "нажата" : "отпущена");
    }

    // Обработка колеса мыши
    if (buttons & RDP_MOUSE_WHEEL_UP) {
        XTestFakeButtonEvent(handler->display, 4, True, 0);
        XTestFakeButtonEvent(handler->display, 4, False, 0);
        printf("Колесо мыши: вверх\n");
    }

    if (buttons & RDP_MOUSE_WHEEL_DOWN) {
        XTestFakeButtonEvent(handler->display, 5, True, 0);
        XTestFakeButtonEvent(handler->display, 5, False, 0);
        printf("Колесо мыши: вниз\n");
    }

    prev_buttons = buttons;
    XFlush(handler->display);
    return RDP_SUCCESS;
}

KeySym rdp_keycode_to_keysym(uint16_t rdp_keycode) {
    static const struct {
        uint16_t rdp_code;
        KeySym x11_keysym;
    } keymap[] = {
        // Цифры
        {0x02, XK_1}, {0x03, XK_2}, {0x04, XK_3}, {0x05, XK_4},
        {0x06, XK_5}, {0x07, XK_6}, {0x08, XK_7}, {0x09, XK_8},
        {0x0A, XK_9}, {0x0B, XK_0},

        // Буквы
        {0x1E, XK_a}, {0x30, XK_b}, {0x2E, XK_c}, {0x20, XK_d},
        {0x12, XK_e}, {0x21, XK_f}, {0x22, XK_g}, {0x23, XK_h},
        {0x17, XK_i}, {0x24, XK_j}, {0x25, XK_k}, {0x26, XK_l},
        {0x32, XK_m}, {0x31, XK_n}, {0x18, XK_o}, {0x19, XK_p},
        {0x10, XK_q}, {0x13, XK_r}, {0x1F, XK_s}, {0x14, XK_t},
        {0x16, XK_u}, {0x2F, XK_v}, {0x11, XK_w}, {0x2D, XK_x},
        {0x15, XK_y}, {0x2C, XK_z},

        // Специальные клавиши
        {0x01, XK_Escape},     {0x0E, XK_BackSpace}, {0x0F, XK_Tab},
        {0x1C, XK_Return},     {0x2A, XK_Shift_L},   {0x36, XK_Shift_R},
        {0x1D, XK_Control_L},  {0x38, XK_Alt_L},     {0x39, XK_space},

        // Функциональные клавиши
        {0x3B, XK_F1}, {0x3C, XK_F2}, {0x3D, XK_F3}, {0x3E, XK_F4},
        {0x3F, XK_F5}, {0x40, XK_F6}, {0x41, XK_F7}, {0x42, XK_F8},
        {0x43, XK_F9}, {0x44, XK_F10}, {0x57, XK_F11}, {0x58, XK_F12},

        // Стрелки
        {0x48, XK_Up}, {0x50, XK_Down}, {0x4B, XK_Left}, {0x4D, XK_Right},

        // Конец таблицы
        {0, NoSymbol}
    };

    for (int i = 0; keymap[i].rdp_code != 0; i++) {
        if (keymap[i].rdp_code == rdp_keycode) {
            return keymap[i].x11_keysym;
        }
    }

    return NoSymbol;
}


int input_handler_process_keyboard(input_handler_t *handler,
                                   const rdp_keyboard_event_t *event) {
    if (!handler || !handler->xtest_available || !event) {
        return RDP_ERROR_GENERAL;
    }

    uint16_t key_code = ntohs(event->key_code);
    uint16_t flags = ntohs(event->flags);
    bool key_down = (flags & 0x01) == 0;

    printf("Событие клавиатуры: код=%d, нажата=%s\n",
           key_code, key_down ? "да" : "нет");

    KeySym keysym = rdp_keycode_to_keysym(key_code);
    if (keysym == NoSymbol) {
        printf("Неизвестный код клавиши: %d\n", key_code);
        return RDP_ERROR_GENERAL;
    }

    KeyCode x11_keycode = XKeysymToKeycode(handler->display, keysym);
    if (x11_keycode == 0) {
        printf("Не удалось преобразовать KeySym в KeyCode\n");
        return RDP_ERROR_GENERAL;
    }

    XTestFakeKeyEvent(handler->display, x11_keycode, key_down, 0);
    XFlush(handler->display);
    return RDP_SUCCESS;
}

