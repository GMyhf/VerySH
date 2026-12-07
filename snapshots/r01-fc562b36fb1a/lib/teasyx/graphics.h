#ifndef VERYSH_GRAPHICS_H
#define VERYSH_GRAPHICS_H
// The used EasyX subset, reconstructed with a Win32 DIB and a window thread.
#include <windows.h>
#include <algorithm>
#include <stdexcept>
namespace VeryShGraphics {
    static HWND window=NULL;
    static HDC memory=NULL;
    static HBITMAP bitmap=NULL;
    static HGDIOBJ oldBitmap=NULL;
    static unsigned* pixels=NULL;
    static int width=0,height=0;
    static COLORREF background=RGB(0,0,0);
    static HANDLE thread=NULL,ready=NULL;
    static CRITICAL_SECTION lock;
    static bool lockReady=false;
    static volatile LONG dirty=0;
    static const UINT finishMessage=WM_APP+1;
    static unsigned dib(COLORREF c){return (GetRValue(c)<<16)|(GetGValue(c)<<8)|GetBValue(c);}
    static LRESULT CALLBACK proc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp){
        if(msg==WM_PAINT){
            PAINTSTRUCT ps;HDC dc=BeginPaint(hwnd,&ps);
            EnterCriticalSection(&lock);if(memory)BitBlt(dc,0,0,width,height,memory,0,0,SRCCOPY);LeaveCriticalSection(&lock);
            EndPaint(hwnd,&ps);return 0;
        }
        if(msg==WM_TIMER){if(InterlockedExchange(&dirty,0))InvalidateRect(hwnd,NULL,FALSE);return 0;}
        if(msg==WM_CLOSE){ShowWindow(hwnd,SW_HIDE);return 0;}
        if(msg==finishMessage){DestroyWindow(hwnd);return 0;}
        if(msg==WM_DESTROY){PostQuitMessage(0);return 0;}
        return DefWindowProcA(hwnd,msg,wp,lp);
    }
    static DWORD WINAPI windowThread(void*){
        HINSTANCE instance=GetModuleHandleA(NULL);WNDCLASSA cls={};
        cls.lpfnWndProc=proc;cls.hInstance=instance;cls.hCursor=LoadCursor(NULL,IDC_ARROW);cls.lpszClassName="VeryShGraphics";
        RegisterClassA(&cls);RECT r={0,0,width,height};AdjustWindowRect(&r,WS_OVERLAPPEDWINDOW,FALSE);
        window=CreateWindowA(cls.lpszClassName,"VerySh - EasyX",WS_OVERLAPPEDWINDOW,100,100,r.right-r.left,r.bottom-r.top,NULL,NULL,instance,NULL);
        if(window){
            HDC dc=GetDC(window);memory=CreateCompatibleDC(dc);BITMAPINFO info={};
            info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);info.bmiHeader.biWidth=width;info.bmiHeader.biHeight=-height;
            info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;info.bmiHeader.biCompression=BI_RGB;
            bitmap=CreateDIBSection(dc,&info,DIB_RGB_COLORS,reinterpret_cast<void**>(&pixels),NULL,0);ReleaseDC(window,dc);
            if(memory&&bitmap&&pixels){
                oldBitmap=SelectObject(memory,bitmap);std::fill(pixels,pixels+width*height,dib(background));
                SetTimer(window,1,16,NULL);ShowWindow(window,SW_SHOW);UpdateWindow(window);
            }
        }
        SetEvent(ready);
        if(window&&memory&&bitmap&&pixels){MSG msg;while(GetMessage(&msg,NULL,0,0)>0){TranslateMessage(&msg);DispatchMessage(&msg);}}
        if(window&&IsWindow(window))DestroyWindow(window);
        if(memory){if(oldBitmap)SelectObject(memory,oldBitmap);if(bitmap)DeleteObject(bitmap);DeleteDC(memory);}
        UnregisterClassA("VeryShGraphics",instance);
        window=NULL;memory=NULL;bitmap=NULL;pixels=NULL;oldBitmap=NULL;return 0;
    }
    static void close(){
        if(thread){if(window)SendMessage(window,finishMessage,0,0);WaitForSingleObject(thread,INFINITE);CloseHandle(thread);thread=NULL;}
        if(ready){CloseHandle(ready);ready=NULL;}
        if(lockReady){DeleteCriticalSection(&lock);lockReady=false;}
    }
    static void open(int w,int h){
        if(w<1||h<1||w>8192||h>8192)throw std::runtime_error("Invalid graphics dimensions");
        close();width=w;height=h;dirty=0;InitializeCriticalSection(&lock);lockReady=true;
        ready=CreateEvent(NULL,TRUE,FALSE,NULL);
        if(ready)thread=CreateThread(NULL,0,windowThread,NULL,0,NULL);
        if(!thread){close();throw std::runtime_error("Cannot create graphics window thread");}
        WaitForSingleObject(ready,INFINITE);
        if(!window||!memory||!bitmap||!pixels){close();throw std::runtime_error("Cannot create graphics surface");}
    }
}
inline void initgraph(int w,int h,int){VeryShGraphics::open(w,h);}
inline void closegraph(){VeryShGraphics::close();}
inline void setbkcolor(COLORREF c){VeryShGraphics::background=c;}
inline void cleardevice(){
    using namespace VeryShGraphics;if(!pixels||!lockReady)return;
    EnterCriticalSection(&lock);std::fill(pixels,pixels+width*height,dib(background));LeaveCriticalSection(&lock);
    InterlockedExchange(&dirty,1);InvalidateRect(window,NULL,FALSE);UpdateWindow(window);
}
inline void putpixel(int x,int y,COLORREF c){
    using namespace VeryShGraphics;if(!pixels||!lockReady)return;
    EnterCriticalSection(&lock);if(x>=0&&x<width&&y>=0&&y<height)pixels[y*width+x]=dib(c);LeaveCriticalSection(&lock);
    InterlockedExchange(&dirty,1);
}
inline COLORREF getpixel(int x,int y){
    using namespace VeryShGraphics;if(!pixels||!lockReady||x<0||x>=width||y<0||y>=height)return CLR_INVALID;
    EnterCriticalSection(&lock);unsigned c=pixels[y*width+x];LeaveCriticalSection(&lock);
    return RGB((c>>16)&255,(c>>8)&255,c&255);
}
#endif
