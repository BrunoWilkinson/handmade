#include <windows.h>

#define internal static
#define local_persist static
#define global_variable static

LRESULT win32_main_window_callback(HWND window_handle, UINT message, WPARAM w_param, LPARAM l_param);
internal void win32_resize_dib_section(LONG width, LONG height);
internal void win32_update_window(HWND window_handle, LONG x, LONG y, LONG width, LONG height);

// TODO: This is a global for now
global_variable bool game_running;
global_variable BITMAPINFO bitmap_info;
global_variable void* bitmap_memory;
global_variable HBITMAP bitmap_handle;
global_variable HDC bitmap_device_context;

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

    MSG message;
    game_running = true;
    while (game_running) {
        BOOL message_result = GetMessage(&message, 0, 0, 0);
        if (!message_result) {
            game_running = false;
        }

        if (message_result == -1) {
            // TODO: error occured might want to log and handle it ?
            game_running = false;
        }

        TranslateMessage(&message);
        DispatchMessage(&message);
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
            local_persist DWORD operation = WHITENESS;
            PatBlt(device_context, x, y, width, height, operation);
            if (operation == WHITENESS) {
                operation = BLACKNESS;
            } else {
                operation = WHITENESS;
            }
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
    if (bitmap_handle) {
        DeleteObject(bitmap_handle);
    } 
    if (!bitmap_device_context) {
        // TODO: should we recreate these under certain special circumstances
        bitmap_device_context = CreateCompatibleDC(0);
    }

    bitmap_info.bmiHeader.biSize = sizeof(bitmap_info.bmiHeader);
    bitmap_info.bmiHeader.biWidth = width;
    bitmap_info.bmiHeader.biHeight = height;
    bitmap_info.bmiHeader.biPlanes = 1;
    bitmap_info.bmiHeader.biBitCount = 32;
    bitmap_info.bmiHeader.biCompression = BI_RGB;

    bitmap_handle = CreateDIBSection(
        bitmap_device_context,
        &bitmap_info,
        DIB_RGB_COLORS,
        &bitmap_memory,
        NULL,
        NULL);
}

internal void win32_update_window(HDC device_context, LONG x, LONG y, LONG width, LONG height) {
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
    StretchDIBits(device_context,
        x, y, width, height,
        x, y, width, height,
        bitmap_memory, &bitmap_info,
        DIB_RGB_COLORS, SRCCOPY);
}
