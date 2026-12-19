using System;
using System.Diagnostics;
using System.Runtime.InteropServices;
using System.IO;
using System.IO.MemoryMappedFiles;
using System.Threading;
class Portable {
 [DllImport("Windows.UI.Xaml.dll",CharSet=CharSet.Unicode,ExactSpelling=true)]
 static extern int InitializeXamlDiagnosticsEx(string connection,uint pid,string reserved,string dll,Guid cls,string data);
 [DllImport("user32.dll",CharSet=CharSet.Unicode)]static extern IntPtr FindWindow(string cls,string title);
 [DllImport("user32.dll")]static extern uint GetWindowThreadProcessId(IntPtr w,out uint pid);
 static string root=AppDomain.CurrentDomain.BaseDirectory;
 static uint Owner(string cls,string title){
    uint pid;GetWindowThreadProcessId(FindWindow(cls,title),out pid);return pid;
 }
 static int Run(){
    string app=root+"TranslucentTB.exe";
    uint host=Owner("TrayWindow","TranslucentTB");
    if(host==0){
        using(var p=Process.Start(new ProcessStartInfo(app){WorkingDirectory=root,UseShellExecute=false})){
            for(int n=0;n<100 && host==0;n++){Thread.Sleep(150);host=Owner("TrayWindow","TranslucentTB");}
        }
    }
    if(host==0)return 2;
    using(var p=Process.GetProcessById((int)host)){
        if(!String.Equals(p.MainModule.FileName,app,StringComparison.OrdinalIgnoreCase))return 3;
    }
    uint shell=Owner("Shell_TrayWnd",null);
    if(shell==0 || Process.GetProcessById((int)shell).ProcessName!="explorer")return 4;
    using(var map=MemoryMappedFile.CreateOrOpen(@"Local\TrayNativePortable51",4096))
    using(var m=map.CreateViewAccessor()){
        m.Write(320,host);
        if(m.ReadUInt32(12)!=shell){
            Thread.Sleep(900);
            for(int i=1;i<=8;i++){
                int hr=InitializeXamlDiagnosticsEx("VisualDiagConnection"+i,shell,null,root+"TrayContrast51.dll",new Guid("6ba4f151-eb2c-46ec-8731-b465141037c8"),null);
                if(hr>=0)break;
            }
        }
        for(int i=0;i<60;i++){
            Thread.Sleep(125);
            if(m.ReadUInt32(324)==host && m.ReadInt32(24)>0 && unchecked(Environment.TickCount-m.ReadInt32(0))<2300)return 0;
        }
        return 5;
    }
 }
 [STAThread]static int Main(){
    try{int rc=Run();if(rc!=0)File.AppendAllText(root+"start.log",DateTime.Now+" code "+rc+Environment.NewLine);return rc;}
    catch(Exception ex){File.AppendAllText(root+"start.log",ex.ToString());return 6;}
 }
}
