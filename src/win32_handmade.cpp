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

LRESULT win32_main_window_callback(HWND window_handle, UINT message, WPARAM w_param, LPARAM l_param);
internal void win32_resize_dib_section(LONG width, LONG height);
internal void win32_update_window(HDC device_context, RECT* client_rect, LONG x, LONG y, LONG width, LONG height);
internal void render_weird_gradient(int x_offset, int y_offset);

// TODO: This is a global for now
global_variable bool game_running;
global_variable BITMAPINFO bitmap_info;
global_variable void* bitmap_memory;
global_variable int bitmap_height;
global_variable int bitmap_width;
global_variable int bytes_per_pixel = 4;

int WinMain(HINSTANCE instance, HINSTANCE prev_instance, LPSTR cmd_line, int show_cmd) {
    WNDCLASS window_class = {};
    window_class.style = CS_OWNDC|CS_HREDRAW|CS_VREDRAW;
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

    /*
    BOOL PeekMessageA(
  [out]          LPMSG lpMsg,
  [in, optional] HWND  hWnd,
  [in]           UINT  wMsgFilterMin,
  [in]           UINT  wMsgFilterMax,
  [in]           UINT  wRemoveMsg
);
    */

    MSG message;
    game_running = true;
    int x_offset = 0;
    int y_offset = 0;
    while (game_running) {
        while(PeekMessage(&message, NULL, 0, 0, PM_REMOVE)) {
            if (message.message == WM_QUIT) {
                game_running = false;
            }
            TranslateMessage(&message);
            DispatchMessage(&message);
        }

        render_weird_gradient(x_offset, y_offset);
        HDC device_context = GetDC(window_handle);
        RECT client_rect;
        GetClientRect(window_handle, &client_rect);
        LONG width = client_rect.right - client_rect.left;
        LONG height = client_rect.bottom - client_rect.top;
        win32_update_window(device_context, &client_rect, 0, 0, width, height);
        ReleaseDC(window_handle, device_context);

        ++x_offset;
    }

    return 0;
}

LRESULT win32_main_window_callback(HWND window_handle, UINT message, WPARAM w_param, LPARAM l_param) {
    LRESULT result = 0;

    switch(message) {
        case WM_SIZE: {
            RECT client_rect;
            GetClientRect(window_handle, &client_rect);
            LONG width = client_rect.right - client_rect.left;
            LONG height = client_rect.bottom - client_rect.top;
            win32_resize_dib_section(width, height);
            OutputDebugString("WM_SIZE\n");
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

            RECT client_rect;
            GetClientRect(window_handle, &client_rect);
            win32_update_window(device_context, &client_rect, x, y, width, height);
            EndPaint(window_handle, &Paint);
        } break;

        case WM_CLOSE: {
            // TODO: Handle this with a message to the user ?
            game_running = false;
        } break;

        case WM_DESTROY: {
            // TODO: Handle this as an error - recreate window ?
            game_running = false;
        } break;

        default: {
            // OutputDebugString("default\n");
            result = DefWindowProc(window_handle, message, w_param, l_param);
        } break;
    }

    return result;
}

internal void win32_resize_dib_section(LONG width, LONG height) {
    // TODO: Bulletproof this
    // Maybe don't free first, free after, then free first if that fails
    if (bitmap_memory) {
        VirtualFree(bitmap_memory, 0, MEM_RELEASE);
    }

    bitmap_width = width;
    bitmap_height = height;

    bitmap_info.bmiHeader.biSize = sizeof(bitmap_info.bmiHeader);
    bitmap_info.bmiHeader.biWidth = bitmap_width;
    bitmap_info.bmiHeader.biHeight = -bitmap_height;
    bitmap_info.bmiHeader.biPlanes = 1;
    bitmap_info.bmiHeader.biBitCount = 32;
    bitmap_info.bmiHeader.biCompression = BI_RGB;

    int bitmap_memory_size = (bitmap_width * bitmap_height) * bytes_per_pixel;
    bitmap_memory = VirtualAlloc(0, bitmap_memory_size, MEM_COMMIT, PAGE_READWRITE);

    // TODO: probably want to clear to black
}

internal void win32_update_window(HDC device_context, RECT* client_rect, LONG x, LONG y, LONG width, LONG height) {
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
    int window_width = client_rect->right - client_rect->left;
    int window_height = client_rect->bottom - client_rect->top;
    StretchDIBits(device_context,
        0, 0, bitmap_width, bitmap_height,
        0, 0, window_width, window_height,
        bitmap_memory, &bitmap_info,
        DIB_RGB_COLORS, SRCCOPY);

    /*
    StretchDIBits(device_context,
        x, y, width, height,
        x, y, width, height,
        bitmap_memory, &bitmap_info,
        DIB_RGB_COLORS, SRCCOPY);
    */
}

internal void render_weird_gradient(int x_offset, int y_offset) {
    int pitch = bitmap_width * bytes_per_pixel;
    uint8* row = (uint8*)bitmap_memory;
    for (int y = 0; y < bitmap_height; ++y) {
        uint32* pixel = (uint32*)row;
        for (int x = 0; x < bitmap_width; ++x) {
            /*
                Pixel in memory: RR GG BB xx
            */
            uint8 blue = (uint8)(x + x_offset);
            uint8 green = (uint8)(y + y_offset);
            uint8 red = 0;
            *pixel++ = ((green << 8) | blue);
        }
        row += pitch;
    }
}
