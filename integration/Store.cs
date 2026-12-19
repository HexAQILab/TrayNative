using System;
using System.Diagnostics;
using System.Threading;
using System.IO.MemoryMappedFiles;

// Same assembly as Controller.cs. Reuses the 4.1 component on Store installations.
partial class TrayNative {
    const string StopName=@"Local\TrayNative.Store.Stop";
    [STAThread] static int StoreMain(string[] args) {
        if(args.Length==1 && args[0]=="--stop"){
            EventWaitHandle signal;
            if(!EventWaitHandle.TryOpenExisting(StopName,out signal))return 0;
            using(signal){signal.Set();}
            return 0;
        }
        SetProcessDpiAwarenessContext(new IntPtr(-4));
        bool first;
        using(var instance=new Mutex(true,@"Local\AdaptiveTrayShade",out first)){
            if(!first)return 2;
            var candidates=Process.GetProcessesByName("TranslucentTB");
            Process host=null;
            foreach(var p in candidates){
                if(host==null && p.SessionId==Process.GetCurrentProcess().SessionId)host=p;
                else p.Dispose();
            }
            if(host==null)return 3;
            using(host)
            using(var stop=new EventWaitHandle(false,EventResetMode.ManualReset,StopName))
            using(var map=MemoryMappedFile.CreateOrOpen(@"Local\TrayShadeNative4H",4096))
            using(m=map.CreateViewAccessor()){
                try{
                    Set(0,0);
                    Attach();
                    int round=0;
                    while(!host.HasExited && !stop.WaitOne(650)){
                        try{
                            uint pid;GetWindowThreadProcessId(Bar(true),out pid);
                            if(pid==0)continue;
                            if(m.ReadUInt32(12)!=pid && round%10==0)Attach();
                            Poll();
                            if(++round==6 && args.Length==1 && args[0]=="--verify")Snapshot("store");
                        }catch(System.ComponentModel.Win32Exception){Set(0,0);}
                    }
                    return 0;
                }catch(Exception ex){Log(ex.ToString());return 1;}
                finally{Set(0,0);samples.Dispose();}
            }
        }
    }
}
