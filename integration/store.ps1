$ErrorActionPreference='Stop'
$src=Get-Content native/Controller.cs -Raw -Encoding utf8
$src=$src.Replace('class TrayNative{','partial class TrayNative{')
$src=$src.Substring(0,$src.IndexOf(' // Temporary test backgrounds'))+"}"
if($src.Contains("NotifyIcon") -or $src.Contains('class TestCard')){throw 'Unexpected controller format'}
New-Item -ItemType Directory -Force work | Out-Null
$src | Set-Content work/Shared.cs -Encoding utf8
(Get-Content integration/Store.cs -Raw -Encoding utf8).Replace('int StoreMain(', 'int Main(') | Set-Content work/Store.cs -Encoding utf8
& "$env:WINDIR\Microsoft.NET\Framework64\v4.0.30319\csc.exe" /nologo /platform:x64 /target:winexe /optimize+ /out:native\TrayNativeStore.exe /r:System.Drawing.dll /r:System.Windows.Forms.dll work\Shared.cs work\Store.cs
if($LASTEXITCODE){throw 'Build failed'}
