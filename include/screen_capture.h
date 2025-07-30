#ifndef SCREEN_CAPTURE_H
#define SCREEN_CAPTURE_H

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <stdint.h>
#include <stddef.h>

#include "rdp_types.h"

typedef struct {
  Display *display;
  Window root_window;
  int screen_number;
  int width;
  int height;
  int depth;
  XImage *image;
  uint8_t *buffer;
  size_t buffer_size;
} screen_capture_t;

// Экранni захват qilish funksiyalari
screen_capture_t *screen_capture_create();
void screen_capture_destroy(screen_capture_t *capture);
int screen_capture_init(screen_capture_t *capture);
int screen_capture_get_frame(screen_capture_t *capture);
int screen_capture_send_to_client(screen_capture_t *capture, rdp_connection_t *conn);

#endif // SCREEN_CAPTURE_H
