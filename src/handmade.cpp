#include "handmade.h"

internal void game_output_sound(GameSoundOutputBuffer* buffer, int tone_hz) {
    // int16* sample_out = (int16*)region1;
    // DWORD region1_sample_count = region1_size / sound_output->bytes_per_sample;
    local_persist real32 t_sine;
    int16 tone_volume = 3000;
    int wave_period = buffer->samples_per_second / tone_hz;

    int16* sample_out = buffer->samples;
    for (int sample_index = 0; sample_index < buffer->sample_count; ++sample_index) {
        real32 sine_value = sinf(t_sine);
        int16 sample_value = (int16)(sine_value * tone_volume);
        *sample_out++ = sample_value;
        *sample_out++ = sample_value;

        t_sine += 2.0f * PI32 * 1.0f / (real32)wave_period;
    }
}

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

// x_offset += stick_x / 8192;
// y_offset += stick_y / 8192;
// sound_output.tone_hz = 512 + (int)(256.0f * ((real32)stick_y / 3000.0f));
// sound_output.wave_period = sound_output.samples_per_second / sound_output.tone_hz;

internal void game_update_and_render(GameInput* input,
                                    GameOffscreenBuffer* offscreen_buffer,
                                    GameSoundOutputBuffer* sound_output_buffer) {
    local_persist int x_offset = 0;
    local_persist int y_offset = 0;
    local_persist int tone_hz = 256;
    
    GameControllerInput* input_0 = &input->controllers[0];
    if (input_0->is_analog) {
        // NOTE: Use analog movement tuning
        x_offset += (int)(4.0f * input_0->end_x);
        tone_hz = 250 + (int)(120.0f * input_0->end_y);
    } else {
        // NOTE: Use digital movement tuning
    }
    
    if (input_0->down.pressed) {
        y_offset += 1;
    }
    
    // TODO: Allow sample offsets here for more robust platform options
    game_output_sound(sound_output_buffer, tone_hz);
    render_weird_gradient(offscreen_buffer, x_offset, y_offset);
}