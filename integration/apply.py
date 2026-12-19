"""Apply the TrayNative source patch to a clean TranslucentTB release checkout."""
from pathlib import Path
import sys
import re

here = Path(__file__).resolve().parent
target = Path(sys.argv[1]).resolve()
main = target / "TranslucentTB/main.cpp"
watch = target / "ExplorerTAP/visualtreewatcher.cpp"
sampler = main.with_name("TraySampler.hpp")
bridge = watch.with_name("TrayContrast.hpp")
old_main, old_watch = (p.read_text(encoding="utf-8") for p in (main,watch))
if "TraySampler.hpp" in old_main or sampler.exists() or bridge.exists():
    sys.exit("Already patched or output exists")

def edit(text, anchor, replacement):
    if text.count(anchor) != 1:
        sys.exit("Unexpected upstream revision: "+anchor)
    return text.replace(anchor,replacement)

a = edit(old_main, '#include "application.hpp"', '#include "application.hpp"\n#include "TraySampler.hpp"')
a = edit(a, "const auto ret = Application(hInstance, std::move(storageFolder)).Run();",
    """const auto ret = [&]() {
        TrayNative::Session tray;
        tray.start();
        return Application(hInstance, std::move(storageFolder)).Run();
    }();""")
b = edit(old_watch, '#include "visualtreewatcher.hpp"', '#include "visualtreewatcher.hpp"\n#include "TrayContrast.hpp"')
b = edit(b, 'switch (mutationType)', '''TrayContrast::observe(m_XamlDiagnostics.get(), relation, element, mutationType);
    switch (mutationType)''')

# Share only the control update logic, never start a second diagnostic session.
src=(here.parent/"native/TrayTheme.cpp").read_text(encoding="utf-8-sig")
core=src[src.index("// Windows.UI.Xaml"):src.index("#define REFS")]
core=re.sub(r"^static (?:const GUID tapId|IVisualTreeService \*tree|LONG active).*\n","",core,flags=re.M)
body=src[src.index("        if(op==Remove)"):src.index("\n    }\n};\nstatic Watch")]
body=body.replace("return S_OK;", "return;")
body=body.replace("if(f.id==e.Handle){old=f.saved;f={};}", "if(f.id==e.Handle){old=f.saved;f.id=0;f.saved=nullptr;}")
body=body.replace("if(f.tid==tid)first=false;", "if(f.tid==tid){first=false;if(f.id==e.Handle){ReleaseSRWLockExclusive(&guard);return;}}")
body=body.replace("if(!f.id){f=", "if(!f.id && (!f.tid || f.tid==tid)){f=")
header='''#pragma once
#include <windows.h>
#include <xamlom.h>
namespace TrayContrast {
'''+core+'''
static void observe(IXamlDiagnostics* site, ParentChildRelation rel, const VisualElement& e, VisualMutationType op) noexcept {
    if(!status){
        mapHandle=OpenFileMappingW(FILE_MAP_READ|FILE_MAP_WRITE,FALSE,L"Local\\\\TrayNative.TranslucentTB.v5");
        if(!mapHandle)return;
        status=static_cast<LONG*>(MapViewOfFile(mapHandle,FILE_MAP_READ|FILE_MAP_WRITE,0,0,4096));
        if(!status){CloseHandle(mapHandle);return;}
        diag=site;
        diag->AddRef();
    }
'''+body+'''
}
}
'''
sampler.write_bytes((here/"TraySampler.hpp").read_bytes())
bridge.write_text(header,encoding="utf-8")
main.write_text(a,encoding="utf-8")
watch.write_text(b,encoding="utf-8")
print("Patched",target)
