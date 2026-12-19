using System;
using System.Drawing;
using System.Windows.Forms;
using System.IO;
using System.IO.MemoryMappedFiles;
using System.Runtime.InteropServices;
using System.Threading;
using System.Diagnostics;
class TrayNative{
 [DllImport("Windows.UI.Xaml.dll",CharSet=CharSet.Unicode,ExactSpelling=true)]
 static extern int InitializeXamlDiagnosticsEx(string connection,uint pid,string reserved,string dll,Guid cls,string data);
 [DllImport("user32.dll")] static extern bool SetProcessDpiAwarenessContext(IntPtr ctx);
 [DllImport("user32.dll",CharSet=CharSet.Unicode)] static extern IntPtr FindWindowEx(IntPtr parent,IntPtr after,string cls,string title);
 [DllImport("user32.dll")]static extern uint GetWindowThreadProcessId(IntPtr w,out uint pid);
 [StructLayout(LayoutKind.Sequential)] struct Rect{public int l,t,r,b;}
 [DllImport("user32.dll")]static extern bool GetWindowRect(IntPtr w,out Rect rect);
 static string root=AppDomain.CurrentDomain.BaseDirectory;
 static MemoryMappedViewAccessor m;
 static void Log(string s){File.AppendAllText(root+"native.log",s+Environment.NewLine);}
 static IntPtr Bar(bool primary){return FindWindowEx(IntPtr.Zero,IntPtr.Zero,primary?"Shell_TrayWnd":"Shell_SecondaryTrayWnd",null);}
 static void Set(int a,int b){m.Write(4,a);m.Write(8,b);m.Write(0,Environment.TickCount);}
 static void Attach(){
    uint pid;GetWindowThreadProcessId(Bar(true),out pid);
    if(pid==0||Process.GetProcessById((int)pid).ProcessName!="explorer")throw new Exception("Shell unavailable");
    if(m.ReadUInt32(12)==pid && m.ReadInt32(24)>0)return;
    m.Write(12,0);m.Write(24,0);
    for(int i=1;i<=8;i++){
        int hr=InitializeXamlDiagnosticsEx("VisualDiagConnection"+i,pid,null,root+"ThemeH.dll",new Guid("6ba4f112-eb2c-46ec-8731-b465141037c8"),null);
        if(i<4||hr>=0)Log(i+" result="+hr.ToString("X8"));
        if(hr>=0){Thread.Sleep(350);break;}
    }
 }
 static Rectangle Area(bool pri){
    Rect r;if(!GetWindowRect(Bar(pri),out r))return Rectangle.Empty;
    int w=Math.Min(r.r-r.l,(r.b-r.t)*(pri?10:3));
    return new Rectangle(r.r-w,r.t,w,r.b-r.t);
 }

 [DllImport("user32.dll")]static extern IntPtr WindowFromPoint(Point p);
 [DllImport("user32.dll")]static extern IntPtr GetAncestor(IntPtr w,int flag);
 static Bitmap samples=new Bitmap(560,36);
 static int Decide(bool primary,int old){
    Rectangle a=Area(primary);
    if(a.Width<50||a.Height<12)return 0;
    int width=Math.Min(560,a.Width*4/5),height=Math.Min(36,a.Height*2/3);
    var origin=new Point(a.Right-width,a.Top+(a.Height-height)/2);
    IntPtr bar=Bar(primary);
    if(GetAncestor(WindowFromPoint(new Point(a.Right-40,origin.Y+height/2)),2)!=bar)return 0;
    using(var g=Graphics.FromImage(samples))g.CopyFromScreen(origin,Point.Empty,new Size(width,height));
    int n=0,bright=0;
    for(int y=2;y<height;y+=6)for(int x=3;x<width;x+=9){
        Color c=samples.GetPixel(x,y);
        int l=(54*c.R+183*c.G+19*c.B)>>8;
        if(l>(old==1?106:144))bright++;
        n++;
    }
    if(bright*100>n*56)return 1;
    if(bright*100<n*44)return 2;
    return old==0?2:old;
 }
 static int left,right;
 static void Poll(){
    left=Decide(true,left);right=Decide(false,right);Set(left,right);
 }
 static void Snapshot(string label){
    string line=label;
    for(int i=0;i<24;i++)line+=" "+m.ReadInt32(4*i);
    Log(line);
    foreach(bool p in new[]{true,false}){
        var r=Area(p);if(r.IsEmpty)continue;
        using(var b=new Bitmap(r.Width,r.Height)){
            using(var g=Graphics.FromImage(b))g.CopyFromScreen(r.Location,Point.Empty,r.Size);
            b.Save(root+label+p+".png");
        }
    }
 }
 // Temporary test backgrounds only. No window is created by the sampling loop.
 class TestCard:Form{
    protected override bool ShowWithoutActivation{get{return true;}}
    protected override CreateParams CreateParams{get{var p=base.CreateParams;p.ExStyle|=0x08000080;return p;}}
    [DllImport("user32.dll")]static extern bool SetWindowPos(IntPtr w,IntPtr after,int x,int y,int width,int height,int flags);
    public void PaintCard(bool primary,bool white){
        FormBorderStyle=FormBorderStyle.None;ShowInTaskbar=false;
        BackColor=white?Color.White:Color.Black;
        var r=Area(primary);StartPosition=FormStartPosition.Manual;Bounds=r;
        SetWindowPos(Handle,Bar(primary),r.X,r.Y,r.Width,r.Height,0x50);Refresh();
    }
 }
 static void Wait(int ms){var t=Stopwatch.StartNew();while(t.ElapsedMilliseconds<ms){Application.DoEvents();Thread.Sleep(15);}}
 static void Test(){
    Wait(900);Snapshot("baseline");
    if(m.ReadInt32(24)==0)throw new Exception("Tray frames unavailable");
    using(var a=new TestCard())using(var b=new TestCard()){
        for(int j=0;j<2;j++){
            a.PaintCard(true,j==0);b.PaintCard(false,j!=0);
            Wait(300);Poll();Wait(750);Poll();Wait(500);Snapshot("auto"+j);
        }
    }
    Wait(250);Poll();Wait(650);Snapshot("live");
    Set(0,0);Wait(800);Snapshot("restored");
 }
 static void Run(bool verify){
    using(var icon=new NotifyIcon())
    using(var menu=new ContextMenuStrip())
    using(var timer=new System.Windows.Forms.Timer()){
        int mode=-1,round=0;
        string[] labels={"自动黑白","固定黑色","固定白色","恢复系统默认"};
        for(int k=0;k<labels.Length;k++){
            int chosen=new int[]{-1,1,2,0}[k];
            menu.Items.Add(labels[k],null,delegate{mode=chosen;if(mode<0)left=right=0;});
        }
        menu.Items.Add("退出并恢复",null,delegate{Application.Exit();});
        icon.Icon=SystemIcons.Application;icon.ContextMenuStrip=menu;icon.Visible=true;
        timer.Interval=650;
        timer.Tick+=delegate{
            try{
                uint pid;GetWindowThreadProcessId(Bar(true),out pid);
                if(pid==0)return;
                if(m.ReadUInt32(12)!=pid && round%10==0)Attach();
                if(mode<0)Poll();else Set(mode,mode);
                icon.Text="TrayNative 4.1 · "+labels[mode<0?0:mode==0?3:mode]+(m.ReadInt32(24)==0?" · 等待托盘":"");
                if(verify && round==5)Snapshot("running");
            }catch(System.ComponentModel.Win32Exception){Set(0,0);}
            round++;
        };
        timer.Start();Application.Run();icon.Visible=false;
    }
 }
 [STAThread]static void Main(string[] args){
    SetProcessDpiAwarenessContext(new IntPtr(-4));
    bool first;
    using(var mutex=new Mutex(true,@"Local\AdaptiveTrayShade",out first)){
        if(!first){Environment.ExitCode=2;return;}
        using(var map=MemoryMappedFile.CreateOrOpen(@"Local\TrayShadeNative4H",4096))
        using(m=map.CreateViewAccessor()){
            try{Set(0,0);Attach();if(args.Length>0 && args[0]=="--test")Test();else Run(args.Length>0 && args[0]=="--verify");}
            catch(Exception ex){Log(ex.ToString());Environment.ExitCode=1;}
            finally{Set(0,0);samples.Dispose();}
        }
    }
 }
}
