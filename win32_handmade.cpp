#include <windows.h>
#include <wingdi.h>
#include <stdint.h>

BITMAPINFO BitmapInfo;
HBITMAP BitmapHandle;

void *BitmapMemory;
int BitmapWidth;
int BitmapHeight;
int BytesPerPixel;
bool Running;

void RenderWeirdGradient(int XOffset, int YOffset){
    int Pitch = BitmapWidth * BytesPerPixel;
    uint8_t *Row = (uint8_t *)BitmapMemory;
    for(int y = 0; y < BitmapHeight; ++y){
        uint8_t *Pixel = (uint8_t *)Row;
        for(int x = 0; x < BitmapWidth; ++x){
            *Pixel = (uint8_t)(x + XOffset);
            ++Pixel;
            *Pixel = (uint8_t)(y + YOffset);
            ++Pixel;
            *Pixel = 0;
            ++Pixel;
            *Pixel = 0;
            ++Pixel;
       }
        Row += Pitch;
    }
}

void Win32ResizeDIBSection(RECT Rect){
    int width = Rect.right - Rect.left;
    int height = Rect.bottom - Rect.top;

    if(BitmapMemory){
        VirtualFree(BitmapMemory, 0, MEM_RELEASE);
    }

    BitmapWidth = width;
    BitmapHeight = height;
    BytesPerPixel = 4;
    
    BitmapInfo = {};
    BitmapInfo.bmiHeader.biSize = sizeof(BitmapInfo.bmiHeader);
    BitmapInfo.bmiHeader.biWidth = BitmapWidth;
    BitmapInfo.bmiHeader.biHeight = -BitmapHeight;
    BitmapInfo.bmiHeader.biPlanes = 1;
    BitmapInfo.bmiHeader.biBitCount = 32;
    BitmapInfo.bmiHeader.biCompression = BI_RGB;


    int BitmapMemorySize = BytesPerPixel * (BitmapWidth * BitmapHeight);
    BitmapMemory = VirtualAlloc(0, BitmapMemorySize, MEM_COMMIT, PAGE_READWRITE);
    RenderWeirdGradient(0, 0);
}

void Win32UpdateWindow(HDC DeviceContext, RECT *WindowRect, RECT Rect){
    int width = Rect.right - Rect.left;
    int height = Rect.bottom - Rect.top;

    int WindowWidth = WindowRect->right - WindowRect->left;
    int WindowHeight = WindowRect->bottom - WindowRect->top;

    StretchDIBits(
        DeviceContext,
        0, 0, WindowWidth, WindowHeight,
        0, 0, BitmapWidth, BitmapHeight,
        BitmapMemory,
        &BitmapInfo,
        DIB_RGB_COLORS,
        SRCCOPY
    );
}

LRESULT CALLBACK Win32MainWindowCallback(
    HWND Window,
    UINT Message,
    WPARAM WParam,
    LPARAM LParam
){
    LRESULT Result = 0;

    switch(Message){
        case WM_SIZE: {
            RECT ClientRect;
            GetClientRect(Window, &ClientRect);
            Win32ResizeDIBSection(ClientRect);
        } break;     
        case WM_DESTROY: {
            Running = false;
        } break;     
        case WM_CLOSE: {
            Running = false;
        } break;     
        case WM_ACTIVATEAPP: {
            OutputDebugStringA("ASDF");
        } break;
        case WM_PAINT: {
            PAINTSTRUCT Paint;
            HDC DeviceContext = BeginPaint(Window, &Paint);
            RECT ClientRect;
            GetClientRect(Window, &ClientRect);
            Win32UpdateWindow(DeviceContext, &ClientRect, Paint.rcPaint);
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
    WindowClass.lpfnWndProc = Win32MainWindowCallback;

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
            Running = true;
            while(Running){
                GetMessageA(&Message, 0, 0, 0);
                TranslateMessage(&Message);
                DispatchMessageA(&Message);
            }
        }
    };
}

