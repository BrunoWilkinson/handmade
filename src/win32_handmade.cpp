#include <windows.h>

LRESULT main_window_callback(
  HWND window_handle,
  UINT message,
  WPARAM w_param,
  LPARAM l_param);

int WinMain(HINSTANCE instance,
  HINSTANCE prev_instance,
  LPSTR cmd_line,
  int show_cmd)
{
  WNDCLASS window_class = {};
  window_class.style = CS_OWNDC|CS_HREDRAW|CS_VREDRAW;
  window_class.lpfnWndProc = main_window_callback;
  window_class.hInstance = instance;
  window_class.lpszClassName = "HandmadeHeroWindowClass";

  if (RegisterClass(&window_class)) {
    HWND window_handle = CreateWindowEx(
      0,
      window_class.lpszClassName,
      "Handmade Hero",
      WS_OVERLAPPEDWINDOW|WS_VISIBLE,
      CW_USEDEFAULT,
      CW_USEDEFAULT,
      CW_USEDEFAULT,
      CW_USEDEFAULT,
      0,
      0,
      instance,
      0);

    if (window_handle) {
      MSG message;
      for (;;) {
        BOOL message_result = GetMessage(&message, 0, 0, 0);
        if (message_result > 0) {
          TranslateMessage(&message);
          DispatchMessage(&message);
        } else {
          break;
        }
      }
    } else {
      // TODO: logging
    }
  } else {
      // TODO: logging
  }

  return 0;
}

LRESULT main_window_callback(
  HWND window_handle,
  UINT message,
  WPARAM w_param,
  LPARAM l_param)
{
  LRESULT result = 0;

  switch(message) {
    case WM_SIZE: {
      OutputDebugString("WM_SIZE\n");
    } break;

    case WM_DESTROY: {
      OutputDebugString("WM_DESTROY\n");
    } break;

    case WM_CLOSE: {
      OutputDebugString("WM_CLOSE\n");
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
      static DWORD operation = WHITENESS;
      PatBlt(device_context, x, y, width, height, operation);
      if (operation == WHITENESS) {
        operation = BLACKNESS;
      } else {
        operation = WHITENESS;
      }
      EndPaint(window_handle, &Paint);
    } break;

    default: {
      // OutputDebugString("default\n");
      result = DefWindowProc(window_handle, message, w_param, l_param);
    } break;
  }

  return result;
}
