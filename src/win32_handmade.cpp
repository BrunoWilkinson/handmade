/*
    TODO: THIS NOT A FINAL PLATFORM LAYER!!!!

    - Saved game locations
    - Getting a handle to our own executable file
    - Asset loading path
    - Threading (launch a thread)
    - Raw Input (support multiple keyboards)
    - Sleep/timeBeginPeriod
    - ClipCursor() (for multi monitor support)
    - FullScreen support
    - WM_SETCURSOR (control cursor visibility)
    - QueryCancelAutoplay
    - WN_ACTIVATEAPP (for when we are not the actie application)
    - Blit speed improvement
    - Hardware acceleration (OpenGL or Direct3D or BOTH?)
    - GetKeyboardLayout (for French keyboard, international WASD support)

    Just a partial list of stuff!!
*/
#include <stdint.h>
// TODO: implement sine ourselves
#include <math.h>

#define internal static
#define local_persist static
#define global_variable static

#define PI32 3.141592653589

typedef uint8_t  uint8;
typedef uint16_t uint16;
typedef uint32_t uint32;
typedef uint64_t uint64;

typedef int8_t  int8;
typedef int16_t int16;
typedef int32_t int32;
typedef int64_t int64;
typedef int32 bool32;

typedef float real32 ;
typedef double real64 ;

#include "handmade.cpp"

#include <windows.h>
#include <xinput.h>
#include <dsound.h>
#include <stdio.h>

#include "win32_handmade.h"

// NOTE: XInputGetState
#define XINPUT_GET_STATE(name) DWORD WINAPI name(DWORD dwUserIndex, XINPUT_STATE* pState)
typedef XINPUT_GET_STATE(xinput_get_state);
XINPUT_GET_STATE(xinput_get_state_stub) {
    return ERROR_DEVICE_NOT_CONNECTED;
}
global_variable xinput_get_state* XInputGetState_ = xinput_get_state_stub;
#define XInputGetState XInputGetState_

// NOTE: XInputSetState
#define XINPUT_SET_STATE(name) DWORD WINAPI name(DWORD bwUserIndex, XINPUT_VIBRATION* pVibration)
typedef XINPUT_SET_STATE(xinput_set_state);
XINPUT_SET_STATE(xinput_set_state_stub) {
    return ERROR_DEVICE_NOT_CONNECTED;
}
global_variable xinput_set_state* XInputSetState_ = xinput_set_state_stub;
#define XInputSetState XInputSetState_

internal void win32_load_xinput() {
    HMODULE xinput_lib = LoadLibrary("xinput1_4.dll");
    if (!xinput_lib) {
        // TODO: logging
        xinput_lib = LoadLibrary("xinput1_3.dll");
    }
    if (!xinput_lib) {
        // TODO: logging
        xinput_lib = LoadLibrary("input9_1_0.dll");
    }
    if (!xinput_lib) {
        // TODO: logging
        return;
    }

    XInputGetState = (xinput_get_state*)GetProcAddress(xinput_lib, "XInputGetState");
    if (!XInputGetState) {
        // TODO: logging
        XInputGetState = xinput_get_state_stub;
    }
    XInputSetState = (xinput_set_state*)GetProcAddress(xinput_lib, "XInputSetState");
    if (!XInputSetState) {
        // TODO: logging
        XInputSetState = xinput_set_state_stub;
    }
}

#define DSOUND_CREATE(name) HRESULT WINAPI name(LPCGUID pcGuidDevice, LPDIRECTSOUND *ppDS, LPUNKNOWN pUnkOuter)
typedef DSOUND_CREATE(dsound_create);
LPDIRECTSOUNDBUFFER g_secondary_buffer;

internal void win32_init_dsound(HWND window_handle, int32 sample_per_second, int32 buffer_size) {
    HMODULE dsound_lib = LoadLibrary("dsound.dll");
    if (!dsound_lib) {
        // TODO: logging
        return;
    }

    dsound_create* DirectSoundCreate = (dsound_create*)GetProcAddress(dsound_lib, "DirectSoundCreate");
    if (!DirectSoundCreate) {
        // TODO: logging
        return;
    }

    LPDIRECTSOUND direct_sound;
    if (!SUCCEEDED(DirectSoundCreate(0, &direct_sound, 0))) {
        // TODO: logging
        return;
    }

    if (!SUCCEEDED(direct_sound->SetCooperativeLevel(window_handle, DSSCL_PRIORITY))) {
        // TODO: logging
        return;
    }

    DSBUFFERDESC primary_buffer_description = {};
    primary_buffer_description.dwSize = sizeof(primary_buffer_description);
    primary_buffer_description.dwFlags = DSBCAPS_PRIMARYBUFFER;

    LPDIRECTSOUNDBUFFER primary_buffer;
    if (!SUCCEEDED(direct_sound->CreateSoundBuffer(&primary_buffer_description, &primary_buffer, 0))) {
        // TODO: logging
        return;
    }

    WAVEFORMATEX wave_format = {};
    wave_format.wFormatTag = WAVE_FORMAT_PCM;
    wave_format.nChannels = 2;
    wave_format.wBitsPerSample = 16;
    wave_format.nSamplesPerSec = sample_per_second;
    wave_format.nBlockAlign = (wave_format.nChannels * wave_format.wBitsPerSample) / 8;
    wave_format.nAvgBytesPerSec = wave_format.nSamplesPerSec * wave_format.nBlockAlign;
    wave_format.cbSize = 0;
    if (!SUCCEEDED(primary_buffer->SetFormat(&wave_format))) {
        // TODO: logging
        return;
    }

    DSBUFFERDESC secondary_buffer_description = {};
    secondary_buffer_description.dwSize = sizeof(secondary_buffer_description);
    secondary_buffer_description.dwFlags = 0;
    secondary_buffer_description.dwBufferBytes = buffer_size;
    secondary_buffer_description.lpwfxFormat = &wave_format;

    if (!SUCCEEDED(direct_sound->CreateSoundBuffer(&secondary_buffer_description, &g_secondary_buffer, 0))) {
        // TODO: logging
        return;
    }
}

LRESULT win32_main_window_callback(HWND window_handle, UINT message, WPARAM w_param, LPARAM l_param);
internal void win32_resize_dib_section(Win32OffscreenBuffer* buffer, LONG width, LONG height);
internal void win32_display_buffer_in_window(
    HDC device_context,
    int window_width,
    int window_height,
    Win32OffscreenBuffer* buffer);
internal Win32WindowSize win32_get_window_size(HWND window_handle);
internal void win32_fill_sound_buffer(Win32SoundOutput* sound_output,
                                        DWORD byte_to_lock, DWORD bytes_to_write,
                                        GameSoundOutputBuffer* sound_buffer);
internal void win32_clear_sound_buffer(Win32SoundOutput* sound_output);
internal void win32_process_xinput_digital_button(DWORD xinput_button_state,
                                            DWORD button_bit,
                                            GameButtonState* old_state,
                                            GameButtonState* new_state);
// TODO: This is a global for now
global_variable bool g_game_running;
global_variable Win32OffscreenBuffer g_back_buffer = {};

int WinMain(HINSTANCE instance, HINSTANCE prev_instance, LPSTR cmd_line, int show_cmd) {
    win32_load_xinput();

    WNDCLASS window_class = {};

    win32_resize_dib_section(&g_back_buffer, 1200, 720);

    window_class.style = CS_HREDRAW|CS_VREDRAW|CS_OWNDC;
    window_class.lpfnWndProc = win32_main_window_callback;
    window_class.hInstance = instance;
    window_class.lpszClassName = "HandmadeHeroWindowClass";

    LARGE_INTEGER performance_count_frequency;
    QueryPerformanceFrequency(&performance_count_frequency);

    if (!RegisterClass(&window_class)) {
        // TODO: logging
        return 0;
    }

    HWND window_handle = CreateWindowEx(
        0,
        window_class.lpszClassName,
        "Handmade Hero",
        WS_OVERLAPPEDWINDOW|WS_VISIBLE,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        NULL,
        NULL,
        instance,
        NULL);
    if (window_handle == NULL) {
        // TODO: logging
    }

    HDC device_context = GetDC(window_handle);
    g_game_running = true;

    // NOTE: Sound test
    Win32SoundOutput sound_output = {};
    sound_output.samples_per_second = 48000;
    sound_output.bytes_per_sample = sizeof(int16) * 2;
    sound_output.latency_sample_count = sound_output.samples_per_second / 15;
    sound_output.secondary_buffer_size = sound_output.samples_per_second * sound_output.bytes_per_sample;
    sound_output.running_sample_index = 0;

    win32_init_dsound(window_handle, sound_output.samples_per_second, sound_output.secondary_buffer_size);
    win32_clear_sound_buffer(&sound_output);
    g_secondary_buffer->Play(0, 0, DSBPLAY_LOOPING);
    
    int16* samples = (int16*)VirtualAlloc(0, sound_output.secondary_buffer_size,
                                        MEM_RESERVE|MEM_COMMIT, PAGE_READWRITE);

#if HANDMADE_INTERNAL
    LPVOID base_address = (LPVOID)Terabytes(2);
#else
    LPVOID base_address = 0;
#endif

    GameMemory game_memory = {};
    game_memory.permanent_storage_size = Megabytes(64);
    game_memory.transient_storage_size = Gigabytes(4);
    uint64 total_size = game_memory.permanent_storage_size + game_memory.transient_storage_size;
    game_memory.permanent_storage = VirtualAlloc(0, total_size,
                                                MEM_RESERVE|MEM_COMMIT, PAGE_READWRITE);
    
    game_memory.transient_storage = (uint8*)game_memory.permanent_storage +
                                    game_memory.permanent_storage_size;
    
    if (samples == NULL ||
        game_memory.permanent_storage == NULL || 
        game_memory.transient_storage == NULL) {
        // TODO: Logging
        return 0;
    } 
    
    GameInput inputs[2] = {};
    GameInput* new_input = &inputs[0];
    GameInput* old_input = &inputs[1];

    LARGE_INTEGER last_counter;
    QueryPerformanceCounter(&last_counter);

    int64 last_cycle_count = __rdtsc();

    while (g_game_running) {
        LARGE_INTEGER begin_counter;
        QueryPerformanceCounter(&begin_counter);
        begin_counter.QuadPart;

        MSG message;
        while(PeekMessage(&message, NULL, 0, 0, PM_REMOVE)) {
            if (message.message == WM_QUIT) {
                g_game_running = false;
            }
            TranslateMessage(&message);
            DispatchMessage(&message);
        }

        // TODO: Should we poll this more frequently
        int max_controller_count = XUSER_MAX_COUNT;
        if (max_controller_count > ArrayCount(new_input->controllers)) {
            max_controller_count = ArrayCount(new_input->controllers);
        }
 
        DWORD dw_result;
        for (DWORD controller_index = 0; controller_index < max_controller_count; controller_index++) {
            GameControllerInput* old_controller = &old_input->controllers[controller_index];
            GameControllerInput* new_controller = &new_input->controllers[controller_index];
        
            XINPUT_STATE controller_state;
            ZeroMemory(&controller_state, sizeof(XINPUT_STATE));
            if (XInputGetState_(controller_index, &controller_state) == ERROR_SUCCESS) {
                // NOTE: Controller is connected
                // TODO: See if ControllerState.dwPacketNumber increments too rapidly
                XINPUT_GAMEPAD* gamepad = &controller_state.Gamepad;

                // TODO: dpad
                bool up    = (gamepad->wButtons & XINPUT_GAMEPAD_DPAD_UP);
                bool down  = (gamepad->wButtons & XINPUT_GAMEPAD_DPAD_DOWN);
                bool left  = (gamepad->wButtons & XINPUT_GAMEPAD_DPAD_LEFT);
                bool right = (gamepad->wButtons & XINPUT_GAMEPAD_DPAD_RIGHT);
                
                new_controller->start_x = old_controller->end_x;
                new_controller->start_y = old_controller->end_y;
                new_controller->is_analog = true;
                
                // TODO: Min/Max macros!!
                /*
                    TODO: we will do deadzone handling later using
                    XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE
                    XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE
                */

                // TODO: collapse to a single function
                real32 x;
                if (gamepad->sThumbLX < 0) {
                    x = (real32)gamepad->sThumbLX / 32768.0f;
                } else {
                    x = (real32)gamepad->sThumbLX / 32768.0f;
                }
                new_controller->min_x = x;
                new_controller->max_x = x;
                new_controller->end_x = x;
                
                real32 y;
                if (gamepad->sThumbLY < 0) {
                    y = (real32)gamepad->sThumbLY / 32768.0f;
                } else {
                    y = (real32)gamepad->sThumbLY / 32768.0f;
                }
                new_controller->min_y = y;
                new_controller->max_y = y;
                new_controller->end_y = y;           
                
                int16 stick_x = gamepad->sThumbLX;
                int16 stick_y = gamepad->sThumbLY;
                
                
                win32_process_xinput_digital_button(gamepad->wButtons, 
                                            XINPUT_GAMEPAD_A,
                                            &old_controller->down,
                                            &new_controller->down);
                
                win32_process_xinput_digital_button(gamepad->wButtons, 
                                            XINPUT_GAMEPAD_B,
                                            &old_controller->right,
                                            &new_controller->right);
                                                                                       
                win32_process_xinput_digital_button(gamepad->wButtons, 
                                            XINPUT_GAMEPAD_X,
                                            &old_controller->left,
                                            &new_controller->left);
                
                win32_process_xinput_digital_button(gamepad->wButtons, 
                                            XINPUT_GAMEPAD_Y,
                                            &old_controller->up,
                                            &new_controller->up);
                
                win32_process_xinput_digital_button(gamepad->wButtons, 
                                            XINPUT_GAMEPAD_LEFT_SHOULDER,
                                            &old_controller->left_shoulder,
                                            &new_controller->left_shoulder);

                win32_process_xinput_digital_button(gamepad->wButtons, 
                                            XINPUT_GAMEPAD_RIGHT_SHOULDER,
                                            &old_controller->right_shoulder,
                                            &new_controller->right_shoulder);
                
                // bool start = (gamepad->wButtons & XINPUT_GAMEPAD_START);
                // bool back  = (gamepad->wButtons & XINPUT_GAMEPAD_BACK);
            } else {
                // NOTE: Controller is not connected
            }
        }

        DWORD byte_to_lock;
        DWORD target_cursor;
        DWORD bytes_to_write;
        DWORD play_cursor;
        DWORD write_cursor;
        bool32 sound_is_valid = false;
        /*
            TODO: righten up sound logic so that we know where we should be
            writing and can anticipate the time spent in the game udpate
        */
        if (SUCCEEDED(g_secondary_buffer->GetCurrentPosition(&play_cursor, &write_cursor))) {
            byte_to_lock =
                (sound_output.running_sample_index * sound_output.bytes_per_sample)
                % sound_output.secondary_buffer_size;
            target_cursor =
                (play_cursor
                + (sound_output.latency_sample_count * sound_output.bytes_per_sample))
                % sound_output.secondary_buffer_size;
            bytes_to_write;
            if (byte_to_lock > target_cursor) {
                bytes_to_write = sound_output.secondary_buffer_size - byte_to_lock;
                bytes_to_write += target_cursor;
            } else {
                bytes_to_write = target_cursor - byte_to_lock;
            }

            sound_is_valid = true;
        }

        GameSoundOutputBuffer sound_output_buffer = {};
        sound_output_buffer.samples_per_second = sound_output.samples_per_second;
        sound_output_buffer.sample_count = bytes_to_write / sound_output.bytes_per_sample;
        sound_output_buffer.samples = samples;

        GameOffscreenBuffer buffer;
        buffer.memory = g_back_buffer.memory;
        buffer.height = g_back_buffer.height;
        buffer.width = g_back_buffer.width;
        buffer.pitch = g_back_buffer.pitch;
        
        game_update_and_render(&game_memory, new_input, &buffer, &sound_output_buffer);

        // NOTE: DirectSound output test
        if (sound_is_valid) {
            win32_fill_sound_buffer(&sound_output, byte_to_lock, bytes_to_write, &sound_output_buffer);
        }

        Win32WindowSize window_size = win32_get_window_size(window_handle);
        win32_display_buffer_in_window(
            device_context,
            window_size.width, window_size.height,
            &g_back_buffer);

        int64 end_cycle_count = __rdtsc();
        LARGE_INTEGER end_counter;
        QueryPerformanceCounter(&end_counter);

        int64 counter_elapsed = end_counter.QuadPart - last_counter.QuadPart;
        int64 cycles_elapsed = end_cycle_count - last_cycle_count;

        real64 ms_per_frame = (1000.0f * (real64)counter_elapsed) / (real64)performance_count_frequency.QuadPart;
        real64 frame_per_seconds = (real64)performance_count_frequency.QuadPart / (real64)counter_elapsed;
        real64 mega_cycles_per_frame = (real64)cycles_elapsed / (1000.0f * 1000.0f);

#if 0
        char buffer[256];
        sprintf(buffer, "%.02fms - %.02fFPS - %.02fc/f\n", ms_per_frame, frame_per_seconds, mega_cycles_per_frame);
        OutputDebugString(buffer);
#endif

        last_counter = end_counter;
        last_cycle_count = end_cycle_count;
        
        GameInput* temp = new_input;
        new_input = old_input;
        old_input = new_input;
        // TODO: should I clear these ??
    }

    return 0;
}

LRESULT win32_main_window_callback(HWND window_handle, UINT message, WPARAM w_param, LPARAM l_param) {
    LRESULT result = 0;

    switch(message) {
        case WM_SIZE: {
        } break;

        case WM_ACTIVATEAPP: {
            OutputDebugString("WM_ACTIVATEAPP\n");
        } break;

        case WM_SYSKEYDOWN:
        case WM_SYSKEYUP:
        case WM_KEYDOWN:
        case WM_KEYUP: {
            uint32 vk_code = w_param;
            bool was_down = ((l_param & (1 << 30)) != 0);
            bool is_down = ((l_param & (1 << 31)) == 0);
            if (was_down == is_down) {
                break;
            }

            if (vk_code == 'W') {

            } else if (vk_code == 'A') {

            } else if (vk_code == 'S') {

            } else if (vk_code == 'D') {

            } else if (vk_code == 'Q') {

            } else if (vk_code == 'E') {

            } else if (vk_code == VK_UP) {

            } else if (vk_code == VK_LEFT) {

            } else if (vk_code == VK_DOWN) {

            } else if (vk_code == VK_RIGHT) {

            } else if (vk_code == VK_ESCAPE) {
                OutputDebugString("ESCAPE KEY: ");
                if (is_down) {
                    OutputDebugString("is_down ");
                }
                if (was_down) {
                    OutputDebugString("was_down");
                }
                OutputDebugString("\n");
            } else if (vk_code == VK_SPACE) {

            }

            bool32 alt_key_is_down = l_param & (1 << 29);
            if (vk_code == VK_F4 && alt_key_is_down) {
                g_game_running = false;
            }
        } break;

        case WM_PAINT: {
            PAINTSTRUCT Paint;
            HDC device_context = BeginPaint(window_handle, &Paint);
            Win32WindowSize window_size = win32_get_window_size(window_handle);
            win32_display_buffer_in_window(
                device_context,
                window_size.width, window_size.height,
                &g_back_buffer);
            EndPaint(window_handle, &Paint);
        } break;

        case WM_CLOSE: {
            // TODO: Handle this with a message to the user ?
            g_game_running = false;
        } break;

        case WM_DESTROY: {
            // TODO: Handle this as an error - recreate window ?
            g_game_running = false;
        } break;

        default: {
            // OutputDebugString("default\n");
            result = DefWindowProc(window_handle, message, w_param, l_param);
        } break;
    }

    return result;
}

internal void win32_resize_dib_section(Win32OffscreenBuffer* buffer, LONG width, LONG height) {
    // TODO: Bulletproof this
    // Maybe don't free first, free after, then free first if that fails
    if (buffer->memory) {
        VirtualFree(buffer->memory, 0, MEM_RELEASE);
    }

    buffer->width = width;
    buffer->height = height;

    int bytes_per_pixel = 4;

    /*
        NOTE: when the biHeight field is negative, this is the clue to
        Windows to treat this bitmpa as top-down, not bottom-up, meaning that
        the first three bytes of the image are the color for the top left pixel
        in the bitmap, not the bottom left!
    */
    buffer->info.bmiHeader.biSize = sizeof(buffer->info.bmiHeader);
    buffer->info.bmiHeader.biWidth = buffer->width;
    buffer->info.bmiHeader.biHeight = -buffer->height;
    buffer->info.bmiHeader.biPlanes = 1;
    buffer->info.bmiHeader.biBitCount = 32;
    buffer->info.bmiHeader.biCompression = BI_RGB;

    int bitmap_memory_size = (buffer->width * buffer->height) * bytes_per_pixel;
    buffer->memory = VirtualAlloc(0, bitmap_memory_size, MEM_RESERVE|MEM_COMMIT, PAGE_READWRITE);
    buffer->pitch = buffer->width * bytes_per_pixel;

    // TODO: probably want to clear to black
}

internal void win32_display_buffer_in_window(
    HDC device_context,
    int window_width,
    int window_height,
    Win32OffscreenBuffer* buffer) {

    // TODO: aspect ratio correction
    StretchDIBits(device_context,
        0, 0, window_width, window_height,
        0, 0, buffer->width, buffer->height,
        buffer->memory, &buffer->info,
        DIB_RGB_COLORS, SRCCOPY);
}

internal Win32WindowSize win32_get_window_size(HWND window_handle) {
    RECT client_rect;
    GetClientRect(window_handle, &client_rect);
    return {
        client_rect.right - client_rect.left,
        client_rect.bottom - client_rect.top
    };
}

internal void win32_fill_sound_buffer(Win32SoundOutput* sound_output,
                                        DWORD byte_to_lock, DWORD bytes_to_write,
                                        GameSoundOutputBuffer* buffer) {
    VOID* region1;
    DWORD region1_size;
    VOID* region2;
    DWORD region2_size;
    if (!SUCCEEDED(g_secondary_buffer->Lock(
        byte_to_lock, bytes_to_write,
        &region1, &region1_size,
        &region2, &region2_size,
        0))) {
        // TODO: logging
        return;
    }

    int16* destination_sample = (int16*)region1;
    int16* source_sample = buffer->samples;
    DWORD region1_sample_count = region1_size / sound_output->bytes_per_sample;
    for (DWORD sample_index = 0; sample_index < region1_sample_count; ++sample_index) {
        *destination_sample++ = *source_sample++;
        *destination_sample++ = *source_sample++;
        ++sound_output->running_sample_index;
    }

    destination_sample = (int16*)region2;
    DWORD region2_sample_count = region2_size / sound_output->bytes_per_sample;
    for (DWORD sample_index = 0; sample_index < region2_sample_count; ++sample_index) {
        *destination_sample++ = *source_sample++;
        *destination_sample++ = *source_sample++;
        ++sound_output->running_sample_index;
    }

    g_secondary_buffer->Unlock(region1, region1_size, region2, region2_size);
}

internal void win32_clear_sound_buffer(Win32SoundOutput* sound_output) {
    VOID* region1;
    DWORD region1_size;
    VOID* region2;
    DWORD region2_size;
    if (!SUCCEEDED(g_secondary_buffer->Lock(
        0, sound_output->secondary_buffer_size,
        &region1, &region1_size,
        &region2, &region2_size,
        0))) {
        // TODO: logging
        return;
    }

    uint8* destination_sample = (uint8*)region1;
    for (DWORD byte_index = 0; byte_index < region1_size; ++byte_index) {
        *destination_sample++ = 0;
    }

    destination_sample = (uint8*)region2;
    for (DWORD byte_index = 0; byte_index < region2_size; ++byte_index) {
        *destination_sample++ = 0;
    }

    g_secondary_buffer->Unlock(region1, region1_size, region2, region2_size);
}

internal void win32_process_xinput_digital_button(DWORD xinput_button_state, 
                                            DWORD button_bit,
                                            GameButtonState* old_state,
                                            GameButtonState* new_state) {
   new_state->pressed = ((xinput_button_state & button_bit) == button_bit);
   new_state->half_transition_count = (old_state->pressed != new_state->pressed) ? 1 : 0;
}
