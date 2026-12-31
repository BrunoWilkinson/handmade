#if !defined(HANDMADE_H)

/*
    NOTE:
    
    HANDMADE_INTERNAL:
        0 - Build for public release
        1 - Build for developer only
        
    HANDMADE_SLOW:
        0 - No slow code allowed (eg: assertions)
        1 - Slow code is welcome
*/

#if HANDMADE_SLOW
    // TODO: Complete assertion macro
    #define Assert(expression) if (!(expression)) { *(int*) 0 = 0; }
#else
    #define Assert(expression)
#endif

// TODO: Should these always use 64-bit ?
#define Kilobytes(value) ((value) * 1024LL)
#define Megabytes(value) (Kilobytes(value) * 1024LL)
#define Gigabytes(value) (Megabytes(value) * 1024LL)
#define Terabytes(value) (Gigabytes(value) * 1024LL)

#define ArrayCount(array) (sizeof(array) / sizeof(array[0]))

// TODO: swap, min, max ... marcos ??

/*
    TODO: Services that the game provides to the platform layer
*/

/*
    NOTE: Services that the game provides to the platform layer.
    (this may expand in the future - sound on separate thread, etc...)
*/

struct GameMemory {
    bool32 is_initialized;
    
    uint64 permanent_storage_size;
    void* permanent_storage; // NOTE: REQUIRED to be cleared to zero at startup
    
    uint64 transient_storage_size;
    void* transient_storage;
};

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
    // TODO: insert clock value here.
    GameControllerInput controllers[4]; 
};

struct GameClocks {
    real32 seconds_elapsed;
};

internal void game_update_and_render(GameInput* input,
                                    GameOffscreenBuffer* offscreen_buffer, 
                                    GameSoundOutputBuffer* sound_output_buffer);

//
//
//

struct GameState {
    int tone_hz;
    int green_offset;
    int blue_offset;
};


#define HANDMADE_H
#endif