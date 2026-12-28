#if !defined(HANDMADE_H)

#define ArrayCount(array) (sizeof(array) / sizeof(array[0]))

// TODO: swap, min, max ... marcos ??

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

struct GameButtonState {
    int half_transition_count;    
    bool32 pressed;
};

struct GameControllerInput {
    bool32 is_analog;
    
    real32 start_x;
    real32 start_y;
    
    real32 min_x;
    real32 min_y;
    
    real32 max_x;
    real32 max_y;
    
    real32 end_x;
    real32 end_y;
    
    union {
        GameButtonState buttons[6];
        struct {
            GameButtonState up;
            GameButtonState down;
            GameButtonState left;
            GameButtonState right;
            GameButtonState left_shoulder;
            GameButtonState right_shoulder;
        };
    };
};

struct GameInput {
    GameControllerInput controllers[4]; 
};

internal void game_update_and_render(GameInput* input,
                                    GameOffscreenBuffer* offscreen_buffer, 
                                    GameSoundOutputBuffer* sound_output_buffer);

#define HANDMADE_H
#endif