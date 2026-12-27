#if !defined(HANDMADE_H)

/*
    TODO: Services that the game provides to the platform layer
*/

/*
    NOTE: Services that the game provides to the platform layer.
    (this may expand in the future - sound on separate thread, etc...)
*/

struct GameOffscreenBuffer {
    // NOTE: Pixels are always 32-bit wide, Memory Order BB GG RR xx
    void* memory;
    int height;
    int width;
    int pitch;
};

struct GameSoundOutputBuffer {
    int samples_per_second;
    int sample_count;
    int16* samples;
};

internal void game_update_and_render(GameOffscreenBuffer* offscreen_buffer, 
                                    int x_offset, int y_offset,
                                    GameSoundOutputBuffer* sound_output_buffer,
                                    int tone_hz);

#define HANDMADE_H
#endif