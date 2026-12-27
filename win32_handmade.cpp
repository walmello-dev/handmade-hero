#include <windows.h>

LRESULT CALLBACK MainWindowCallback(
    HWND Window,
    UINT Message,
    WPARAM WParam,
    LPARAM LParam
){
    LRESULT Result = 0;

    switch(Message){
        case WM_SIZE: {
            OutputDebugStringA("ASDF");
        } break;     
        case WM_DESTROY: {
            PostQuitMessage(0);
        } break;     
        case WM_CLOSE: {
            PostQuitMessage(0);
        } break;     
        case WM_ACTIVATEAPP: {
            OutputDebugStringA("ASDF");
        } break;
        case WM_PAINT: {
            PAINTSTRUCT Paint;
            HDC DeviceContext = BeginPaint(Window, &Paint);

            int x = Paint.rcPaint.left;
            int y = Paint.rcPaint.top;
            int Width = Paint.rcPaint.right - Paint.rcPaint.left;
            int Height = Paint.rcPaint.bottom - Paint.rcPaint.top;

            PatBlt(DeviceContext, x, y, Width, Height, BLACKNESS);

            EndPaint(Window, &Paint);
        } break;
        default: {
            Result = DefWindowProc(Window, Message, WParam, LParam);
        } break;
    }
    return Result;
}

int CALLBACK WinMain(
  HINSTANCE Instance,
  HINSTANCE PrevInstance,
  LPSTR     CommandLine,
  int       ShowCode
){
    WNDCLASSA WindowClass = {};
    WindowClass.style = CS_OWNDC | CS_HREDRAW | CS_VREDRAW;
    WindowClass.hInstance = Instance;
    WindowClass.lpszClassName = "HandmadeHeroWindowClass";
    WindowClass.lpfnWndProc = MainWindowCallback;

    if(RegisterClassA(&WindowClass)){
        if(CreateWindowExA(
            0,
            WindowClass.lpszClassName,
            "Handmade Hero",
            WS_OVERLAPPEDWINDOW | WS_VISIBLE,
            CW_USEDEFAULT,
            CW_USEDEFAULT,
            CW_USEDEFAULT,
            CW_USEDEFAULT,
            0,
            0,
            Instance,
            0
        )){
            MSG Message;
            while(GetMessage(&Message, 0, 0, 0) > 0){
                TranslateMessage(&Message);
                DispatchMessageA(&Message);
            };
        }
    };
}

