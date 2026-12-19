$ErrorActionPreference='Stop'
python portable/generate.py
if($LASTEXITCODE){throw 'Generation failed'}
$env:ZIG_GLOBAL_CACHE_DIR="$PWD\native\cache"
& ./native/tool/ziglang/zig.exe cc -x c++ -std=c++20 -Wno-dll-attribute-on-redeclaration -shared -O2 -fno-exceptions -fno-rtti -o work/TrayContrast51.dll work/Portable.cpp -luser32 -lgdi32 -loleaut32 -luuid
if($LASTEXITCODE){throw 'Native build failed'}
& "$env:WINDIR\Microsoft.NET\Framework64\v4.0.30319\csc.exe" /nologo /platform:x64 /target:winexe /optimize+ /out:work\StartTray.exe portable\Start.cs
if($LASTEXITCODE){throw 'Launcher build failed'}
