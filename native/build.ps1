$env:ZIG_GLOBAL_CACHE_DIR="$PWD\native\cache"
& .\native\tool\ziglang\zig.exe cc -x c++ -Wno-dll-attribute-on-redeclaration -shared -O2 -fno-exceptions -fno-rtti -o native/ThemeH.dll native/TrayTheme.cpp -luser32 -luuid





