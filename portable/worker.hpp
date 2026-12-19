#include "../integration/TraySampler.hpp"

// The portable launcher exits after initialisation. Sample only while its signed
// sibling TranslucentTB is running. Keep all desktop reads off Explorer's UI thread.
static HMODULE component;
static bool validHost(HANDLE process) {
    wchar_t path[MAX_PATH], expected[MAX_PATH];
    DWORD size=MAX_PATH;
    if (!QueryFullProcessImageNameW(process,0,path,&size))return false;
    DWORD len=GetModuleFileNameW(component,expected,MAX_PATH);
    if(!len || len>=MAX_PATH-22)return false;
    auto slash=wcsrchr(expected,L'\\');
    if(!slash)return false;
    lstrcpyW(slash+1,L"TranslucentTB.exe");
    return lstrcmpiW(expected,path)==0;
}
static void servePortable() {
    SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    for(;;){
        const DWORD pid=DWORD(status[80]);
        HANDLE host=pid?OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,FALSE,pid):nullptr;
        if(host && validHost(host)){
            TrayNative::Sampler sampler;
            int a=0,b=0;
            status[81]=LONG(pid);
            while(DWORD(status[80])==pid && WaitForSingleObject(host,0)==WAIT_TIMEOUT){
                a=sampler.sample(true,a); b=sampler.sample(false,b);
                status[1]=a;status[2]=b;status[0]=LONG(GetTickCount());
                if(WaitForSingleObject(host,650)!=WAIT_TIMEOUT)break;
            }
            status[0]=0;status[1]=0;status[2]=0;status[81]=0;
            InterlockedCompareExchange(&status[80],0,LONG(pid));
        }
        if(host)CloseHandle(host);
        Sleep(1000);
    }
}
