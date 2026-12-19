#include <windows.h>
#include <stdint.h>

#define internal static
#define local_persist static
#define global_variable static

typedef uint8_t  uint8;
typedef uint16_t uint16;
typedef uint32_t uint32;
typedef uint64_t uint64;

typedef int8_t  int8;
typedef int16_t int16;
typedef int32_t int32;
typedef int64_t int64;

struct win32_offscreen_buffer {
    BITMAPINFO info;
    void* memory;
    int height;
    int width;
    int pitch;
    int bytes_per_pixel;
};

struct win32_window_size {
    int width;
    int height;
};

LRESULT win32_main_window_callback(HWND window_handle, UINT message, WPARAM w_param, LPARAM l_param);
internal void win32_resize_dib_section(win32_offscreen_buffer* buffer, LONG width, LONG height);
internal void win32_display_buffer_in_window(
    HDC device_context,
    int window_width,
    int window_height,
    win32_offscreen_buffer buffer,
    LONG x, LONG y,
    LONG width, LONG height);
internal void render_weird_gradient(win32_offscreen_buffer buffer, int x_offset, int y_offset);
win32_window_size win32_get_window_size(HWND window_handle);

// TODO: This is a global for now
global_variable bool g_game_running;
global_variable win32_offscreen_buffer g_back_buffer = {};

int WinMain(HINSTANCE instance, HINSTANCE prev_instance, LPSTR cmd_line, int show_cmd) {
    WNDCLASS window_class = {};

    win32_resize_dib_section(&g_back_buffer, 1200, 720);

    window_class.style = CS_OWNDC|CS_HREDRAW;
    window_class.lpfnWndProc = win32_main_window_callback;
    window_class.hInstance = instance;
    window_class.lpszClassName = "HandmadeHeroWindowClass";

    if (!RegisterClass(&window_class)) {
      // TODO: logging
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

    MSG message;
    g_game_running = true;
    int x_offset = 0;
    int y_offset = 0;
    while (g_game_running) {
        while(PeekMessage(&message, NULL, 0, 0, PM_REMOVE)) {
            if (message.message == WM_QUIT) {
                g_game_running = false;
            }
            TranslateMessage(&message);
            DispatchMessage(&message);
        }

        render_weird_gradient(g_back_buffer, x_offset, y_offset);
        HDC device_context = GetDC(window_handle);
        win32_window_size window_size = win32_get_window_size(window_handle);
        win32_display_buffer_in_window(
            device_context,
            window_size.width, window_size.height,
            g_back_buffer, 
            0, 0,
            window_size.width, window_size.height);
        ReleaseDC(window_handle, device_context);

        ++x_offset;
        y_offset += 2;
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

        case WM_PAINT: {
            PAINTSTRUCT Paint;
            HDC device_context = BeginPaint(window_handle, &Paint);
            LONG x = Paint.rcPaint.left;
            LONG y = Paint.rcPaint.top;
            LONG width = Paint.rcPaint.right - Paint.rcPaint.left;
            LONG height = Paint.rcPaint.bottom - Paint.rcPaint.top;

            win32_window_size window_size = win32_get_window_size(window_handle);
            win32_display_buffer_in_window(
                device_context, 
                window_size.width, window_size.height,
                g_back_buffer, 
                x, y,
                width, height);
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

internal void win32_resize_dib_section(win32_offscreen_buffer* buffer, LONG width, LONG height) {
    // TODO: Bulletproof this
    // Maybe don't free first, free after, then free first if that fails
    if (buffer->memory) {
        VirtualFree(buffer->memory, 0, MEM_RELEASE);
    }

    buffer->width = width;
    buffer->height = height;
    buffer->bytes_per_pixel = 4;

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

    int bitmap_memory_size = (buffer->width * buffer->height) * buffer->bytes_per_pixel;
    buffer->memory = VirtualAlloc(0, bitmap_memory_size, MEM_COMMIT, PAGE_READWRITE);
    buffer->pitch = buffer->width * buffer->bytes_per_pixel;

    // TODO: probably want to clear to black
}

internal void win32_display_buffer_in_window(
    HDC device_context,
    int window_width,
    int window_height,
    win32_offscreen_buffer buffer,
    LONG x, LONG y,
    LONG width, LONG height) {
/*
int StretchDIBits(
  [in] HDC              hdc,
  [in] int              xDest,
  [in] int              yDest,
  [in] int              DestWidth,
  [in] int              DestHeight,
  [in] int              xSrc,
  [in] int              ySrc,
  [in] int              SrcWidth,
  [in] int              SrcHeight,
  [in] const VOID       *lpBits,
  [in] const BITMAPINFO *lpbmi,
  [in] UINT             iUsage,
  [in] DWORD            rop
);
*/
    // TODO: aspect ratio correction
    StretchDIBits(device_context,
        0, 0, window_width, window_height,
        0, 0, buffer.width, buffer.height,
        buffer.memory, &buffer.info,
        DIB_RGB_COLORS, SRCCOPY);

    /*
    StretchDIBits(device_context,
        x, y, width, height,
        x, y, width, height,
        bitmap_memory, &bitmap_info,
        DIB_RGB_COLORS, SRCCOPY);
    */
}

internal void render_weird_gradient(win32_offscreen_buffer buffer, int x_offset, int y_offset) {
    uint8* row = (uint8*)buffer.memory;
    for (int y = 0; y < buffer.height; ++y) {
        uint32* pixel = (uint32*)row;
        for (int x = 0; x < buffer.width; ++x) {
            /*
                Pixel in memory: RR GG BB xx
            */
            uint8 blue = (uint8)(x + x_offset);
            uint8 green = (uint8)(y + y_offset);
            uint8 red = 0;
            *pixel++ = ((green << 8) | blue);
        }
        row += buffer.pitch;
    }
}

win32_window_size win32_get_window_size(HWND window_handle) {
    RECT client_rect;
    GetClientRect(window_handle, &client_rect);
    return {
        client_rect.right - client_rect.left,
        client_rect.bottom - client_rect.top
    };
}
