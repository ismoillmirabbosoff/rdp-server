#include "../include/rdp_types.h"
#include "../include/rdp_protocol.h"
#include "../include/screen_capture.h"
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <arpa/inet.h>
#include <unistd.h>


screen_capture_t *screen_capture_create() {
    screen_capture_t *capture = malloc(sizeof(screen_capture_t));
    if (!capture) {
        return NULL;
    }
    memset(capture, 0, sizeof(screen_capture_t));
    return capture;
}

void screen_capture_destroy(screen_capture_t *capture) {
    if (capture) {
        if (capture->image) {
            XDestroyImage(capture->image);
        }
        if (capture->buffer) {
            free(capture->buffer);
        }
        if (capture->display) {
            XCloseDisplay(capture->display);
        }
        free(capture);
    }
}

int screen_capture_init(screen_capture_t *capture) {
    capture->display = XOpenDisplay(NULL);
    if (!capture->display) {
        printf("Не удалось открыть дисплей X11\n");
        return RDP_ERROR_GENERAL;
    }

    capture->screen_number = DefaultScreen(capture->display);
    capture->root_window = RootWindow(capture->display, capture->screen_number);

    capture->width = DisplayWidth(capture->display, capture->screen_number);
    capture->height = DisplayHeight(capture->display, capture->screen_number);
    capture->depth = DefaultDepth(capture->display, capture->screen_number);

    printf("Инициализация захвата экрана: %dx%d, глубина %d\n",
           capture->width, capture->height, capture->depth);

    capture->buffer_size = capture->width * capture->height * 4; // RGBA
    capture->buffer = malloc(capture->buffer_size);

    if (!capture->buffer) {
        printf("Ошибка выделения буфера для изображения\n");
        return RDP_ERROR_MEMORY;
    }

    return RDP_SUCCESS;
}

int screen_capture_get_frame(screen_capture_t *capture) {
    if (!capture || !capture->display) {
        return RDP_ERROR_GENERAL;
    }

    if (capture->image) {
        XDestroyImage(capture->image);
    }

    capture->image = XGetImage(capture->display, capture->root_window, 0, 0,
                               capture->width, capture->height,
                               AllPlanes, ZPixmap);

    if (!capture->image) {
        printf("Ошибка захвата изображения экрана\n");
        return RDP_ERROR_GENERAL;
    }

    for (int y = 0; y < capture->height; y++) {
        for (int x = 0; x < capture->width; x++) {
            unsigned long pixel = XGetPixel(capture->image, x, y);
            int offset = (y * capture->width + x) * 4;
            capture->buffer[offset + 0] = (pixel >> 16) & 0xFF; // R
            capture->buffer[offset + 1] = (pixel >> 8) & 0xFF;  // G
            capture->buffer[offset + 2] = pixel & 0xFF;         // B
            capture->buffer[offset + 3] = 0xFF;                 // A
        }
    }

    return RDP_SUCCESS;
}

typedef struct {
    uint16_t width;
    uint16_t height;
    uint16_t depth;
    uint32_t data_size;
} __attribute__((packed)) image_header_t;


size_t rle_compress(const uint8_t *input, size_t input_size, uint8_t *output) {
    size_t output_pos = 0;
    size_t input_pos = 0;

    while (input_pos < input_size) {
        uint8_t current_byte = input[input_pos];
        uint8_t count = 1;

        while (input_pos + count < input_size &&
               input[input_pos + count] == current_byte &&
               count < 255) {
            count++;
        }

        output[output_pos++] = count;
        output[output_pos++] = current_byte;
        input_pos += count;
    }

    return output_pos;
}

int screen_capture_send_to_client(screen_capture_t *capture, rdp_connection_t *conn) {
    if (!capture || !conn || !capture->buffer) {
        return RDP_ERROR_GENERAL;
    }

    uint8_t *compressed = malloc(capture->buffer_size * 2);
    if (!compressed) {
        return RDP_ERROR_MEMORY;
    }

    size_t compressed_size = rle_compress(capture->buffer, capture->buffer_size, compressed);

    printf("Сжатие изображения: %zu -> %zu байт (%.1f%%)\n",
           capture->buffer_size, compressed_size,
           (float)compressed_size / capture->buffer_size * 100.0f);

    image_header_t header = {
        .width = htons(capture->width),
        .height = htons(capture->height),
        .depth = htons(32), // RGBA
        .data_size = htonl(compressed_size)
    };

    int result = rdp_send_packet(conn, RDP_PDU_TYPE_DATA, (uint8_t *)&header, sizeof(header));
    if (result == RDP_SUCCESS) {
        result = rdp_send_packet(conn, RDP_PDU_TYPE_DATA, compressed, compressed_size);
    }

    free(compressed);
    return result;
}



size_t rle_decompress(const uint8_t *input, size_t input_size, uint8_t *output) {
    size_t output_pos = 0;
    size_t input_pos = 0;

    while (input_pos < input_size - 1) {
        uint8_t count = input[input_pos++];
        uint8_t value = input[input_pos++];

        for (int i = 0; i < count; i++) {
            output[output_pos++] = value;
        }
    }

    return output_pos;
}
