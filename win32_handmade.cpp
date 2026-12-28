#include <windows.h>
#include <wingdi.h>
#include <stdint.h>
#include <Xinput.h>
#include <libloaderapi.h>

struct win32_offscreen_buffer {
    void *Memory;
    int Width;
    int Height;
    int BytesPerPixel;
    int Pitch;
    BITMAPINFO Info;
    HBITMAP Handle;
};

struct win32_window_dimension {
    int width;
    int height;
};

typedef DWORD WINAPI x_input_get_state(DWORD dwUserIndex, XINPUT_STATE *pState);
DWORD WINAPI XInputGetStateStub(DWORD dwUserIndex, XINPUT_STATE *pState){
    return (ERROR_DEVICE_NOT_CONNECTED);
};
x_input_get_state *XInputGetState_ = XInputGetStateStub;
#define XInputGetState XInputGetState_

typedef DWORD WINAPI x_input_set_state(DWORD dwUserIndex, XINPUT_VIBRATION *pVibration);
DWORD WINAPI XInputSetStateStub(DWORD dwUserIndex, XINPUT_VIBRATION *pVibration){
    return (ERROR_DEVICE_NOT_CONNECTED);
};

x_input_set_state *XInputSetState_ = XInputSetStateStub;
#define XInputSetState XInputSetState_


void Win32LoadXInput(void){
    HMODULE XInputLibrary = LoadLibraryA("xinput1_4.dll");
    if(!XInputLibrary) LoadLibraryA("xinput1_3.dll");
    if(XInputLibrary){
        XInputGetState = (x_input_get_state *)GetProcAddress(XInputLibrary, "XInputGetState");
        XInputSetState = (x_input_set_state *)GetProcAddress(XInputLibrary, "XInputSetState");
    }
}

win32_window_dimension GetWindowDimension(HWND Window){
    win32_window_dimension Result;
    RECT ClientRect;
    GetClientRect(Window, &ClientRect);
    Result.width = ClientRect.right - ClientRect.left;
    Result.height = ClientRect.bottom - ClientRect.top;
    return Result;
}


bool Running;
int xOffset = 0;
int yOffset = 0;
win32_offscreen_buffer GlobalBackBuffer;

void RenderWeirdGradient(win32_offscreen_buffer *Buffer){
    uint8_t *Row = (uint8_t *)Buffer->Memory;
    for(int y = 0; y < Buffer->Height; ++y){
        uint32_t *Pixel = (uint32_t *)Row;
        for(int x = 0; x < Buffer->Width; ++x){
            uint8_t R = 0;
            uint8_t G = (uint8_t)(y + yOffset);
            uint8_t B = (uint8_t)(x +xOffset);
            *Pixel++ = R << 16 | G << 8 | B;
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
    
    Buffer->Info = {};
    Buffer->Info.bmiHeader.biSize = sizeof(Buffer->Info.bmiHeader);
    Buffer->Info.bmiHeader.biWidth = Buffer->Width;
    Buffer->Info.bmiHeader.biHeight = -Buffer->Height;
    Buffer->Info.bmiHeader.biPlanes = 1;
    Buffer->Info.bmiHeader.biBitCount = 32;
    Buffer->Info.bmiHeader.biCompression = BI_RGB;

    int BitmapMemorySize = Buffer->BytesPerPixel * (Buffer->Width * Buffer->Height);
    Buffer->Memory = VirtualAlloc(0, BitmapMemorySize, MEM_COMMIT, PAGE_READWRITE);
    Buffer->Pitch = Buffer->Width * Buffer->BytesPerPixel;
    RenderWeirdGradient(&GlobalBackBuffer);
}

void Win32DisplayBufferInWindow(HDC DeviceContext, int WindowWidth, int WindowHeight, win32_offscreen_buffer Buffer){
    StretchDIBits(
        DeviceContext,
        0, 0, WindowWidth, WindowHeight,
        0, 0, Buffer.Width, Buffer.Height,
        Buffer.Memory,
        &Buffer.Info,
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
        } break;     
        case WM_DESTROY: {
            Running = false;
        } break;
        case WM_SYSKEYDOWN:
        case WM_SYSKEYUP:
        case WM_KEYDOWN:
        case WM_KEYUP:{
            uint32_t VKCode = WParam;
            bool WasDown = ((LParam & (1 << 30)) != 0);
            bool IsDown = ((LParam & (1 << 31)) != 0);
            bool IsAltPressed = ((LParam & (1 << 29)) != 0);

            if(VKCode == 'W'){
                yOffset += 10;
            }


            if(WasDown){
                if(VKCode == VK_F4 && IsAltPressed){
                    Running = false;
                }
            }

            LParam & (1 << 30);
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

            win32_window_dimension Dimension = GetWindowDimension(Window);
            Win32DisplayBufferInWindow(DeviceContext, Dimension.width, Dimension.height, GlobalBackBuffer);
            ReleaseDC(Window, DeviceContext);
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
    Win32LoadXInput();
    WNDCLASSA WindowClass = {};

    WindowClass.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC ;
    WindowClass.hInstance = Instance;
    WindowClass.lpszClassName = "HandmadeHeroWindowClass";
    WindowClass.lpfnWndProc = Win32MainWindowCallback;

    if(RegisterClassA(&WindowClass)){
        HWND Window = CreateWindowExA(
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
        );
        if(Window){
            win32_window_dimension Dimension = GetWindowDimension(Window);
            Win32ResizeDIBSection(&GlobalBackBuffer, Dimension.width, Dimension.height);
            MSG Message;
            Running = true;
            while(Running){
                while(PeekMessageA(&Message, 0, 0, 0, PM_REMOVE)){
                    TranslateMessage(&Message);
                    DispatchMessageA(&Message);
                };
                for(DWORD ControllerIndex = 0; ControllerIndex < XUSER_MAX_COUNT; ++ControllerIndex){
                    XINPUT_STATE ControllerState;
                    bool Success = XInputGetState(ControllerIndex, &ControllerState) == ERROR_SUCCESS;
                    if(Success){
                        XINPUT_GAMEPAD *Pad = &ControllerState.Gamepad;

                        bool Up = Pad->wButtons & XINPUT_GAMEPAD_DPAD_UP;
                        bool Down = Pad->wButtons & XINPUT_GAMEPAD_DPAD_DOWN;
                        bool Left = Pad->wButtons & XINPUT_GAMEPAD_DPAD_LEFT;
                        bool Right = Pad->wButtons & XINPUT_GAMEPAD_DPAD_RIGHT;
                        bool A = Pad->wButtons & XINPUT_GAMEPAD_A;
                        bool B = Pad->wButtons & XINPUT_GAMEPAD_B;

                        int16_t StickX = Pad->sThumbLX;
                        int16_t StickY = Pad->sThumbLY;

                        if (Right){
                            xOffset++;
                        }
                    }
                }

                XINPUT_VIBRATION Vibration;
                Vibration.wLeftMotorSpeed = 0;
                Vibration.wRightMotorSpeed = 0;
                XInputSetState(0, &Vibration);

                RenderWeirdGradient(&GlobalBackBuffer);
                HDC DeviceContext = GetDC(Window);
                win32_window_dimension Dimension = GetWindowDimension(Window);
                Win32DisplayBufferInWindow(DeviceContext, Dimension.width, Dimension.height, GlobalBackBuffer);
                ReleaseDC(Window, DeviceContext);
            }
        }
    };
}

