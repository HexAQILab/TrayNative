from pathlib import Path
root=Path(__file__).resolve().parent.parent
s=(root/"native/TrayTheme.cpp").read_text(encoding="utf-8-sig")
s=s.replace("6ba4f112","6ba4f151").replace("TrayShadeNative4H","TrayNativePortable51")
s=s.replace("static DWORD WINAPI start(void*){", '#include "../portable/worker.hpp"\nstatic DWORD WINAPI start(void*){')
s=s.replace("status[5]=1;", "status[5]=1;\n    if(SUCCEEDED(status[4]))servePortable();")
s=s.replace("HANDLE worker=CreateThread","component=self;\n        HANDLE worker=CreateThread")
s=s.replace("if(op==Remove){", """struct Strings {
            VisualElement& e;
            ~Strings(){SysFreeString(e.SrcInfo.FileName);SysFreeString(e.SrcInfo.Hash);SysFreeString(e.Name);SysFreeString(e.Type);}
        } strings{e};
        if(op==Remove){""")
s=s.replace("old=f.saved;f={};","old=f.saved;f.id=0;f.saved=nullptr;")
s=s.replace("if(!f.id){f=", "if(!f.id && (!f.tid || f.tid==tid)){f=")
(root/"work").mkdir(exist_ok=True)
(root/"work/Portable.cpp").write_text(s,encoding="utf-8")
