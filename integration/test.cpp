#include "TraySampler.hpp"
#include <stdio.h>
int main(int argc,char**) {
    using namespace TrayNative;
    if (contrast(56,100,2)!=2 || contrast(57,100,2)!=1 ||
        contrast(43,100,1)!=2 || contrast(44,100,1)!=1 || contrast(0,0,1)!=0) return 1;
    if (argc==1) return 0;
    // Local 4.1 compatibility test. No diagnostic component is loaded here.
    HANDLE link=OpenFileMappingW(FILE_MAP_READ,FALSE,L"Local\\TrayShadeNative4H");
    if(!link) return 2;
    auto data=static_cast<const volatile LONG*>(MapViewOfFile(link,FILE_MAP_READ,0,0,4096));
    if(!data || !data[6]) return 3;
    {
        Session session;
        if(!session.start(L"Local\\TrayShadeNative4H"))return 4;
        Sleep(3500);
        printf("sample %ld %ld; frames %ld; age %lu ms\n",data[1],data[2],data[6],GetTickCount()-DWORD(data[8]));
        if(GetTickCount()-DWORD(data[8])>2200) return 5;
    }
    if(data[0]||data[1]||data[2])return 6;
    UnmapViewOfFile(const_cast<const LONG*>(data));CloseHandle(link);
    return 0;
}
