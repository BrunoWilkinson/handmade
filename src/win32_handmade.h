#if !defined(WIN32_HANDMADE_H)

struct Win32OffscreenBuffer {
    // NOTE: Pixels are always 32-bit wide, Memory Order BB GG RR xx
    BITMAPINFO info;
    void* memory;
    int height;
    int width;
    int pitch;
};

struct Win32WindowSize {
    int width;
    int height;
};

struct Win32SoundOutput {
    int samples_per_second;
    int bytes_per_sample;
    int32 secondary_buffer_size;
    uint32 running_sample_index;
    real32 t_sine;
    int latency_sample_count;
};

#define WIN32_HANDMADE_H
#endif