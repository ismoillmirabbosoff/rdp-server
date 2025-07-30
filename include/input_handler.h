#ifndef INPUT_HANDLER_H
#define INPUT_HANDLER_H

#include "rdp_types.h"
#include <X11/Xlib.h>
#include <X11/extensions/XTest.h>

// Типы событий ввода
#define RDP_INPUT_EVENT_MOUSE    0x01
#define RDP_INPUT_EVENT_KEYBOARD 0x02

// События мыши
#define RDP_MOUSE_LEFT_BUTTON    0x01
#define RDP_MOUSE_RIGHT_BUTTON   0x02
#define RDP_MOUSE_MIDDLE_BUTTON  0x04
#define RDP_MOUSE_WHEEL_UP       0x08
#define RDP_MOUSE_WHEEL_DOWN     0x10

typedef struct {
    uint8_t event_type;
    uint16_t x;
    uint16_t y;
    uint16_t buttons;
} __attribute__((packed)) rdp_mouse_event_t;

typedef struct {
    uint8_t event_type;
    uint16_t key_code;
    uint16_t flags;
} __attribute__((packed)) rdp_keyboard_event_t;

typedef struct {
    Display *display;
    int screen_number;
    bool xtest_available;
} input_handler_t;

// Функции обработки ввода
input_handler_t *input_handler_create();
void input_handler_destroy(input_handler_t *handler);
int input_handler_init(input_handler_t *handler);
int input_handler_process_mouse(input_handler_t *handler,
                                const rdp_mouse_event_t *event);
int input_handler_process_keyboard(input_handler_t *handler,
                                   const rdp_keyboard_event_t *event);

#endif // INPUT_HANDLER_H
