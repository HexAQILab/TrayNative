#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <ocidl.h>
#include <initguid.h>
#include <xamlom.h>

// Windows.UI.Xaml IFrameworkElement2, from the Windows SDK IDL.
static const GUID themeId={0xf19104be,0x422a,0x4904,{0xa5,0x2f,0xee,0x72,0x01,0x04,0x29,0xe5}};
static const GUID layoutId={0xa391d09b,0x4a99,0x4b7c,{0x9d,0x8d,0x6f,0xa5,0xd0,0x1f,0x6f,0xbf}};
static const GUID tapId={0x6ba4f112,0xeb2c,0x46ec,{0x87,0x31,0xb4,0x65,0x14,0x10,0x37,0xc8}};
struct Theme:IInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_RequestedTheme(int*)=0;
    virtual HRESULT STDMETHODCALLTYPE put_RequestedTheme(int)=0;
};
struct Layout:IInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_Triggers(void**)=0;
    virtual HRESULT STDMETHODCALLTYPE get_Resources(void**)=0;
    virtual HRESULT STDMETHODCALLTYPE put_Resources(void*)=0;
    virtual HRESULT STDMETHODCALLTYPE get_Tag(void**)=0;
    virtual HRESULT STDMETHODCALLTYPE put_Tag(void*)=0;
    virtual HRESULT STDMETHODCALLTYPE get_Language(HSTRING*)=0;
    virtual HRESULT STDMETHODCALLTYPE put_Language(HSTRING)=0;
    virtual HRESULT STDMETHODCALLTYPE get_ActualWidth(double*)=0;
};
static IXamlDiagnostics *diag;
static IVisualTreeService *tree;
static volatile LONG *status;
static HANDLE mapHandle;
static LONG active;
struct Frame { InstanceHandle id; DWORD tid; int original; int applied; DWORD checked; int kind; IInspectable* saved; };
static InstanceHandle grid,percentage;
static const GUID textId={0xae2d9271,0x3b4a,0x45fc,{0x84,0x68,0xf7,0x94,0x95,0x48,0xf4,0xd5}};
// Windows.UI.Xaml.Controls.ITextBlock foreground accessors (SDK slots 18 and 19).
struct Text:IInspectable{
    virtual HRESULT skip0()=0;virtual HRESULT skip1()=0;virtual HRESULT skip2()=0;virtual HRESULT skip3()=0;
    virtual HRESULT skip4()=0;virtual HRESULT skip5()=0;virtual HRESULT skip6()=0;virtual HRESULT skip7()=0;
    virtual HRESULT skip8()=0;virtual HRESULT skip9()=0;virtual HRESULT skip10()=0;virtual HRESULT skip11()=0;
    virtual HRESULT get_Foreground(IInspectable**)=0;
    virtual HRESULT put_Foreground(IInspectable*)=0;
};
static Text* textFor(InstanceHandle h){
    IInspectable* obj=nullptr;Text* t=nullptr;
    if(h && SUCCEEDED(diag->GetIInspectableFromHandle(h,&obj)) && obj){
        obj->QueryInterface(textId,(void**)&t);obj->Release();
    }return t;
}
static Frame frames[12];
static SRWLOCK guard=SRWLOCK_INIT;
static void CALLBACK update(HWND,UINT,UINT_PTR, DWORD){
    DWORD tid=GetCurrentThreadId();
    bool live=(DWORD)(GetTickCount()-(DWORD)status[0])<2600 && status[0]!=0;
    for(int i=0;i<12;i++){
        AcquireSRWLockShared(&guard);
        Frame f=frames[i];
        ReleaseSRWLockShared(&guard);
        if(!f.id || f.tid!=tid)continue;
        if(f.original>=0 && !live && !f.applied)continue;
        int channel=f.kind==1?3:f.kind==2?1:status[16+4*i]>155?1:2;
        if(f.original>=0 && (DWORD)(GetTickCount()-f.checked)<4000 && f.applied==(live?(channel==3?(status[1]?2:0):status[channel]):0))continue;
        f.checked=GetTickCount();
        int ix=16+4*i;
        if(f.kind==2){
            int mode=live?status[1]:0;
            Text* dst=textFor(f.id);
            Text* src=textFor(percentage);
            IInspectable* brush=nullptr;
            if(dst && src){
                if(!f.saved)dst->get_Foreground(&f.saved);
                if(mode)src->get_Foreground(&brush);
                IInspectable* target=mode?brush:f.saved;
                IInspectable* cur=nullptr;
                dst->get_Foreground(&cur);
                if(target && f.saved && (mode || f.applied) && cur!=target)
                    status[ix+1]=dst->put_Foreground(target);
                if(cur)cur->Release();
                if(brush)brush->Release();
                f.applied=mode;f.original=0;status[ix]=-2;
            }
            if(dst)dst->Release();
            if(src)src->Release();
            AcquireSRWLockExclusive(&guard);
            if(frames[i].id==f.id)frames[i]=f;
            ReleaseSRWLockExclusive(&guard);
            continue;
        }
        IInspectable* obj=nullptr;
        if(FAILED(diag->GetIInspectableFromHandle(f.id,&obj))||!obj)continue;
        Theme* t=nullptr;
        Layout* layout=nullptr;
        double width=0;
        if(SUCCEEDED(obj->QueryInterface(layoutId,(void**)&layout))){
            layout->get_ActualWidth(&width);layout->Release();
        }
        HRESULT hr=obj->QueryInterface(themeId,(void**)&t);
        obj->Release();
        status[ix]=(LONG)width;status[ix+1]=hr;
        if(!t)continue;
        int cur=0;
        if(SUCCEEDED(t->get_RequestedTheme(&cur))){
            if(f.original<0)f.original=cur;
            int mode=live?(f.kind==1?(status[1]?2:0):status[width>155?1:2]):0;
            int dest=mode==1?1:mode==2?2:f.original;
            if(cur!=dest && (mode || f.applied)){
                hr=t->put_RequestedTheme(dest);
                status[ix+1]=hr;
                if(SUCCEEDED(hr))f.applied=mode;
            }
            if(cur==dest)f.applied=mode;
            t->get_RequestedTheme(&cur);
            status[ix+2]=cur;status[ix+3]=f.original;
            AcquireSRWLockExclusive(&guard);
            if(frames[i].id==f.id)frames[i]=f;
            ReleaseSRWLockExclusive(&guard);
        }
        t->Release();
    }
    status[8]=GetTickCount();
}
#define REFS ULONG STDMETHODCALLTYPE AddRef() override{return 2;} ULONG STDMETHODCALLTYPE Release() override{return 1;}
struct Watch final:IVisualTreeServiceCallback2{
    HRESULT STDMETHODCALLTYPE OnElementStateChanged(InstanceHandle,VisualElementState,LPCWSTR) override{return S_OK;}
    REFS
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id,void** p)override{
        *p=nullptr;if(id!=IID_IUnknown && id!=IID_IVisualTreeServiceCallback && id!=IID_IVisualTreeServiceCallback2)return E_NOINTERFACE;
        *p=this;return S_OK;
    }
    HRESULT STDMETHODCALLTYPE OnVisualTreeChange(ParentChildRelation rel,VisualElement e,VisualMutationType op)override{
        if(op==Remove){
            AcquireSRWLockExclusive(&guard);
            IInspectable* old=nullptr;
            for(auto &f:frames)if(f.id==e.Handle){old=f.saved;f={};}
            ReleaseSRWLockExclusive(&guard);if(old)old->Release();return S_OK;
        }
        if(!e.Type)return S_OK;
        // Restrict the watcher to tray frames.
        if(e.Name && !lstrcmpW(e.Name,L"BatteryGlyphGrid"))grid=e.Handle;
        if(e.Name && !lstrcmpW(e.Name,L"BatteryTextBlock"))percentage=e.Handle;
        int kind=-1;
        if(e.Name && !lstrcmpW(e.Name,L"SystemTrayFrameGrid"))kind=0;
        if(e.Name && !lstrcmpW(e.Name,L"OverflowRootGrid"))kind=1;
        if(grid && rel.Parent==grid && !lstrcmpW(e.Type,L"Windows.UI.Xaml.Controls.TextBlock"))kind=2;
        if(kind<0)return S_OK;
        DWORD tid=GetCurrentThreadId();
        bool first=true;
        AcquireSRWLockExclusive(&guard);
        for(auto &f:frames)if(f.tid==tid)first=false;
        for(auto &f:frames)if(!f.id){f={e.Handle,tid,-1,0,0,kind,0};InterlockedIncrement((LONG*)&status[6]);break;}
        ReleaseSRWLockExclusive(&guard);
        if(first)SetTimer(nullptr,0,400,update);
        return S_OK;
    }
};
static Watch watch;
static DWORD WINAPI start(void*){
    status[4]=tree->AdviseVisualTreeChange(&watch);
    status[5]=1;
    return 0;
}
struct Site final:IObjectWithSite {
    REFS
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id,void** p)override{
        *p=nullptr;if(id!=IID_IUnknown && id!=IID_IObjectWithSite)return E_NOINTERFACE;
        *p=this;return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetSite(REFIID id,void** p)override{return diag?diag->QueryInterface(id,p):E_FAIL;}
    HRESULT STDMETHODCALLTYPE SetSite(IUnknown* site)override{
        if(!site||InterlockedCompareExchange(&active,1,0))return S_OK;
        HANDLE map=OpenFileMappingW(FILE_MAP_ALL_ACCESS,FALSE,L"Local\\TrayShadeNative4H");
        if(!map)return E_FAIL;
        status=(LONG*)MapViewOfFile(map,FILE_MAP_ALL_ACCESS,0,0,4096);mapHandle=map;
        if(!status)return E_FAIL;
        status[3]=GetCurrentProcessId();
        HRESULT hr=site->QueryInterface(IID_IXamlDiagnostics,(void**)&diag);
        if(SUCCEEDED(hr))hr=site->QueryInterface(IID_IVisualTreeService,(void**)&tree);
        if(FAILED(hr))return status[4]=hr;
        
        HMODULE self;
        if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,(LPCWSTR)&start,&self))return E_FAIL;
        HANDLE worker=CreateThread(nullptr,0,start,nullptr,0,nullptr);
        if(!worker)return E_FAIL;
        CloseHandle(worker);return S_OK;
    }
};
static Site singleton;
struct Factory final:IClassFactory {
    REFS
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id,void** p)override{
        *p=nullptr;if(id!=IID_IUnknown && id!=IID_IClassFactory)return E_NOINTERFACE;
        *p=this;return S_OK;
    }
    HRESULT STDMETHODCALLTYPE CreateInstance(IUnknown* outer,REFIID id,void** p)override{
        return outer?CLASS_E_NOAGGREGATION:singleton.QueryInterface(id,p);
    }
    HRESULT STDMETHODCALLTYPE LockServer(BOOL)override{return S_OK;}
};
static Factory factory;
extern "C" __declspec(dllexport) HRESULT WINAPI DllGetClassObject(REFCLSID cls,REFIID id,void** p){
    return cls==tapId?factory.QueryInterface(id,p):CLASS_E_CLASSNOTAVAILABLE;
}
extern "C" __declspec(dllexport) HRESULT WINAPI DllCanUnloadNow(){return S_FALSE;}







