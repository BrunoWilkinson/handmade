#include "handmade.h"

internal void render_weird_gradient(GameOffscreenBuffer* buffer, int x_offset, int y_offset) {
    uint8* row = (uint8*)buffer->memory;
    for (int y = 0; y < buffer->height; ++y) {
        uint32* pixel = (uint32*)row;
        for (int x = 0; x < buffer->width; ++x) {
            /*
                Pixel in memory: RR GG BB xx
            */
            uint8 blue = (uint8)(x + x_offset);
            uint8 green = (uint8)(y + y_offset);
            uint8 red = 0;
            *pixel++ = ((green << 8) | blue);
        }
        row += buffer->pitch;
    }
}

internal void game_update_and_render(GameOffscreenBuffer* offscreen_buffer, int x_offset, int y_offset) {
    render_weird_gradient(offscreen_buffer, x_offset, y_offset);
}