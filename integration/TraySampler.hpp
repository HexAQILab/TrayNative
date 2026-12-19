#pragma once
#include <windows.h>
#pragma comment(lib, "gdi32.lib")

namespace TrayNative {
constexpr wchar_t channelName[] = L"Local\\TrayNative.TranslucentTB.v5";
inline int contrast(int bright, int count, int old) {
    if (!count) return 0;
    if (bright * 100 > count * 56) return 1;
    if (bright * 100 < count * 44) return 2;
    return old ? old : 2;
}
class Sampler {
    HDC dc = nullptr;
    HBITMAP image = nullptr;
    HGDIOBJ original = nullptr;
    DWORD* pixels = nullptr;
    static constexpr int stride = 560;
public:
    Sampler() {
        BITMAPINFO info{};
        auto& h = info.bmiHeader;
        h.biSize = sizeof(h); h.biWidth = stride; h.biHeight = -36;
        h.biPlanes = 1; h.biBitCount = 32; h.biCompression = BI_RGB;
        dc = CreateCompatibleDC(nullptr);
        if (dc) image = CreateDIBSection(dc, &info, DIB_RGB_COLORS,
            reinterpret_cast<void**>(&pixels), nullptr, 0);
        if (image) original = SelectObject(dc, image);
    }
    Sampler(const Sampler&) = delete;
    Sampler& operator=(const Sampler&) = delete;
    ~Sampler() {
        if (original) SelectObject(dc, original);
        if (image) DeleteObject(image);
        if (dc) DeleteDC(dc);
    }
    int sample(bool primary, int old) {
        RECT r{};
        HWND bar = FindWindowW(primary ? L"Shell_TrayWnd" : L"Shell_SecondaryTrayWnd", nullptr);
        if (!original || !bar || !IsWindowVisible(bar) || !GetWindowRect(bar,&r)) return 0;
        int h = r.bottom-r.top;
        if (h<12 || h>200 || r.right-r.left<150) return 0;
        int width = primary ? h*8 : h*12/5;
        if (width>stride) width=stride;
        if (width>r.right-r.left) width=r.right-r.left;
        int height = h>54 ? 36 : h*2/3;
        POINT pt{r.right-40,r.top+h/2};
        if (GetAncestor(WindowFromPoint(pt),GA_ROOT)!=bar) return 0;
        HDC screen=GetDC(nullptr);
        if (!screen) return 0;
        BOOL ok=BitBlt(dc,0,0,width,height,screen,r.right-width,r.top+(h-height)/2,SRCCOPY);
        ReleaseDC(nullptr,screen);
        if (!ok || !GdiFlush()) return 0;
        int n=0,bright=0;
        for (int y=2;y<height;y+=6) for(int x=3;x<width;x+=9) {
            DWORD c=pixels[y*stride+x];
            int l=int((54*((c>>16)&255)+183*((c>>8)&255)+19*(c&255))>>8);
            if (l>(old==1 ? 106 : 144)) ++bright;
            ++n;
        }
        return contrast(bright,n,old);
    }
};

class Session {
    HANDLE mutex=nullptr, map=nullptr, stopEvent=nullptr, thread=nullptr;
    volatile LONG* data=nullptr;
    static DWORD WINAPI run(void* ctx) {
        auto& self=*static_cast<Session*>(ctx);
        SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
        Sampler sampler;
        int a=0,b=0;
        do {
            a=sampler.sample(true,a);
            b=sampler.sample(false,b);
            self.data[1]=a; self.data[2]=b;
            self.data[0]=static_cast<LONG>(GetTickCount());
        } while (WaitForSingleObject(self.stopEvent,650)==WAIT_TIMEOUT);
        self.data[1]=0;self.data[2]=0;self.data[0]=0;
        return 0;
    }
public:
    Session()=default;
    Session(const Session&)=delete;
    Session& operator=(const Session&)=delete;
    bool start(const wchar_t* name=channelName) {
        mutex=CreateMutexW(nullptr,FALSE,L"Local\\AdaptiveTrayShade");
        if (!mutex || GetLastError()==ERROR_ALREADY_EXISTS) return false;
        map=CreateFileMappingW(INVALID_HANDLE_VALUE,nullptr,PAGE_READWRITE,0,4096,name);
        if (!map) return false;
        data=static_cast<LONG*>(MapViewOfFile(map,FILE_MAP_WRITE,0,0,4096));
        if (!data) return false;
        stopEvent=CreateEventW(nullptr,TRUE,FALSE,nullptr);
        if (stopEvent) thread=CreateThread(nullptr,0,run,this,0,nullptr);
        return thread!=nullptr;
    }
    ~Session() {
        if (thread) {
            SetEvent(stopEvent);WaitForSingleObject(thread,INFINITE);CloseHandle(thread);
        }
        if (stopEvent) CloseHandle(stopEvent);
        if (data) UnmapViewOfFile(const_cast<LONG*>(data));
        if (map) CloseHandle(map);
        if (mutex) CloseHandle(mutex);
    }
};
}
