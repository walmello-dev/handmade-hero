#include <Windows.h>
#include <stdint.h>

bool Running;

struct win32_offscreen_buffer{
    BITMAPINFO Info;
    void *Memory;
    int Width;
    int Height;
    int BytesPerPixel;
    int Pitch;
};

win32_offscreen_buffer GlobalBackbuffer;

BITMAPINFO BitmapInfo;
//void *BitmapMemory;
//int BitmapWidth, BitmapHeight;

void RenderWeirdGradient(win32_offscreen_buffer *Buffer, int xOffset, int yOffset){
    int Pitch = Buffer->Width*Buffer->BytesPerPixel;
    uint8_t *Row = (uint8_t *)Buffer->Memory;
    for(int y = 0; y < Buffer->Height; ++y){
        uint32_t *Pixel = (uint32_t *)Row;
        for(int x = 0; x < Buffer->Width; ++x){
            uint8_t R = 0;
            uint8_t G = (x + xOffset);
            uint8_t B = (y + yOffset);
            *Pixel++ = (G << 8) | B;
        }
        Row += Buffer->Pitch;
    }
}

void Win32ResizeDIBSection(win32_offscreen_buffer *Buffer, int width, int height){
    if(Buffer->Memory){
        VirtualFree(Buffer->Memory, 0, MEM_RELEASE);
    }

    Buffer->Width = width;
    Buffer->Height = height;
    Buffer->BytesPerPixel = 4;

    BitmapInfo.bmiHeader = {
        sizeof(Buffer->Info.bmiHeader),
        Buffer->Width, -Buffer->Height,
        1,
        32,
        BI_RGB,
        0,0,0,0,0
    };


    int BitmapMemorySize = (Buffer->Width * Buffer->Height)*Buffer->BytesPerPixel;
    Buffer->Memory = VirtualAlloc(0, BitmapMemorySize, MEM_COMMIT, PAGE_READWRITE);
    Buffer->Pitch = Buffer->Width*Buffer->BytesPerPixel;
}

void Win32DisplayBufferInWindow(win32_offscreen_buffer *Buffer ,HDC DeviceContext, RECT *ClientRect, int x, int y, int width, int height){
    int WindowWidth = ClientRect->right - ClientRect->left;
    int WindowHeight = ClientRect->bottom - ClientRect->top;

    StretchDIBits(
        DeviceContext,
        0, 0, WindowWidth, WindowHeight,
        0, 0, Buffer->Width, Buffer->Height,
        Buffer->Memory,
        &Buffer->Info,
        DIB_RGB_COLORS,
        SRCCOPY
    );
}

LRESULT CALLBACK MainWindowCallback(
    HWND  Window,
    UINT Message,
    WPARAM WParam,
    LPARAM LParam
){
    LRESULT Result = 0;
    
    switch(Message){
        case WM_SIZE:{
            RECT ClientRect;
            GetClientRect(Window, &ClientRect);
            Win32ResizeDIBSection(                
                &GlobalBackbuffer,
                ClientRect.right - ClientRect.left,
                ClientRect.bottom - ClientRect.top
            );
        }break;
        case WM_DESTROY:{
            Running = false;
        }break;
        case WM_CLOSE:{
            Running = false;
        }break;
        case WM_ACTIVATEAPP:{

        }break;
        case WM_SETCURSOR:{
            SetCursor(0);
        }break;
        case WM_PAINT:{
            PAINTSTRUCT Paint;
            HDC DeviceContext = BeginPaint(Window, &Paint);
            RECT ClientRect;
            GetClientRect(Window, &ClientRect);
            Win32DisplayBufferInWindow(
                &GlobalBackbuffer,
                DeviceContext,
                &ClientRect,
                Paint.rcPaint.left,
                Paint.rcPaint.top,
                Paint.rcPaint.right - Paint.rcPaint.left,
                Paint.rcPaint.bottom - Paint.rcPaint.top
            );
            EndPaint(Window, &Paint);
        }break;
        default:{
            Result = DefWindowProcA(Window, Message, WParam, LParam);
        }
    }
    return Result;
}

int WINAPI wWinMain(HINSTANCE Instance, HINSTANCE PrevInstance, PWSTR CommandLine, int ShowCode){
    WNDCLASSA WindowClass = { 
        CS_HREDRAW|CS_VREDRAW,
        MainWindowCallback,
        0,
        0, 
        Instance, 
        0, 
        0, 
        0, 
        "Handmade Hero Window Menu Name", 
        "Handmade Hero Window Class Name"
    };

    if(RegisterClassA(&WindowClass)){
        HWND Window = CreateWindowExA(
            0,
            WindowClass.lpszClassName,
            "Handmade Hero", 
            WS_OVERLAPPEDWINDOW|WS_VISIBLE, 
            CW_USEDEFAULT, 
            CW_USEDEFAULT, 
            CW_USEDEFAULT, 
            CW_USEDEFAULT, 
            0, 
            0, 
            Instance, 
            0
        );
        if(Window){
            Running = true;
            int xOffset = 0;
            int yOffset = 0;
            
            while (Running){
                ++xOffset;
                MSG Message;

                while(PeekMessage(&Message, 0,0,0, PM_REMOVE)){
                    if(Message.message == WM_QUIT){
                        Running = false;
                    }
                    TranslateMessage(&Message);
                    DispatchMessage(&Message);
                }
                RenderWeirdGradient(&GlobalBackbuffer, xOffset, yOffset);
                HDC DeviceContext = GetDC(Window);
                RECT ClientRect;
                GetClientRect(Window, &ClientRect);
                Win32DisplayBufferInWindow(
                    &GlobalBackbuffer,
                    DeviceContext,
                    &ClientRect,
                    0, 0,
                    ClientRect.right - ClientRect.left,
                    ClientRect.bottom - ClientRect.top
                );
                ReleaseDC(Window ,DeviceContext);
            }
        }
    }

    return 0;
};