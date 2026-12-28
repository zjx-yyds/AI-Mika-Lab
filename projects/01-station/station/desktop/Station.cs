using System;
using System.Drawing;
using System.IO;
using System.IO.Ports;
using System.Collections.Generic;
using System.Windows.Forms;
using System.Text;
using System.Threading;
using System.Runtime.InteropServices;
using System.Reflection;
[assembly: AssemblyTitle("微候  MIKA")]
[assembly: AssemblyVersion("1.0.0.0")]

namespace Mika {
    internal partial class Station : Form {
        List<Sample> live=new List<Sample>();
        List<Sample> savedLive, savedHistory;
        bool savedPartial, savedView;
        List<Sample> history=new List<Sample>();
        bool demo, replay, historical, partialLog, connected, working, stopping, failed;
        string port="", fileSource="", status="选择设备串口并连接，或打开演示查看示例数据。";
        volatile bool quit, cancel;
        int job, pending;
        int metric, read, total;
        List<Sample> Rows {get{return historical?history:live;}}
        string Source {get{return demo?"demo":replay?fileSource:historical?(partialLog?"history_partial":"history"):"live";}}
        string[] Ports() {
            try { string[] v=SerialPort.GetPortNames(); Array.Sort(v); return v; }
            catch(Exception ex) { Notice(ex.Message,true); return new string[0]; }
        }
        [DllImport("cfgmgr32.dll", CharSet=CharSet.Unicode, ExactSpelling=true)]
        static extern uint CM_Locate_DevNodeW(out uint node, string deviceId, uint flags);
        [DllImport("cfgmgr32.dll", ExactSpelling=true)]
        static extern uint CM_Get_DevNode_Status(out uint status, out uint problem, uint node, uint flags);
        bool automatic;
        // Preselect only a unique active MCP2221. Never scan unrelated serial devices.
        static string MikaPort(string[] active) {
            try {
                var ports=new HashSet<string>(active,StringComparer.OrdinalIgnoreCase);
                var hits=new HashSet<string>(StringComparer.OrdinalIgnoreCase);
                using(var key=Microsoft.Win32.Registry.LocalMachine.OpenSubKey(@"SYSTEM\CurrentControlSet\Enum\USB\VID_04D8&PID_00DD&MI_00")){
                    if(key!=null) foreach(string id in key.GetSubKeyNames()) {
                        uint node, state, problem;
                        if(CM_Locate_DevNodeW(out node,@"USB\VID_04D8&PID_00DD&MI_00\"+id,0)!=0 ||
                           CM_Get_DevNode_Status(out state,out problem,node,0)!=0 ||
                           (state & 8u)==0 || problem!=0) continue; // DN_STARTED
                        using(var dev=key.OpenSubKey(id+@"\Device Parameters")){
                            if(dev!=null){var p=dev.GetValue("PortName") as string;if(p!=null&&ports.Contains(p))hits.Add(p);}
                        }
                    }
                }
                if(hits.Count==1)foreach(var p in hits)return p;
            }catch(Exception){ /* Keep manual selection available. */ }
            return "";
        }
        public Station(bool preview) {
            Text="微候  /  MIKA    ·    桌面环境监测仪";
            DoubleBuffered=true;
            SetStyle(ControlStyles.ResizeRedraw,true);
            AutoScaleMode=AutoScaleMode.None;
            StartPosition=FormStartPosition.CenterScreen;
            BackColor=Background;
            MinimumSize=new Size(820,555);
            ClientSize=new Size(1120,710);
            if(!preview) {
                Rectangle area=Screen.PrimaryScreen.WorkingArea;
                using(var g=CreateGraphics()) {
                    float ratio=Math.Min(g.DpiX/96f, Math.Min((area.Width-36)/1120f,(area.Height-52)/710f));
                    ClientSize=new Size((int)(1120*ratio),(int)(710*ratio));
                }
                string[] found=Ports();
                port=MikaPort(found);
            }
            FormClosing+=delegate {quit=true;};
            var ico=Icon.ExtractAssociatedIcon(Application.ExecutablePath);
            if(ico!=null) Icon=ico;
        }
        void Notice(string msg,bool error=false) { status=msg; failed=error; Invalidate(); }
        void ResetData() {
            historical=partialLog=demo=replay=false; live.Clear(); history.Clear();
            hoverIndex=-1; fileSource="";
        }
        void BeginPreview() {
            if(!demo && !replay) {
                savedLive=live; savedHistory=history;
                savedPartial=partialLog; savedView=historical;
            }
            live=new List<Sample>(); history=new List<Sample>(); ResetData();
        }
        void Demo() {
            if(demo || replay) {
                ResetData();
                live=savedLive; history=savedHistory;
                partialLog=savedPartial; historical=savedView;
                savedLive=savedHistory=null;
                Notice(live.Count>0?"已返回上次采集记录。":"已返回设备模式。请选择串口并连接。");
                return;
            }
            BeginPreview();
            demo=true;
            var rng=new Random(21);
            DateTime now=new DateTime(2026,6,18,15,30,0);
            for(int i=0;i<=120;i++) {
                double x=i/10.0;
                live.Add(new Sample {At=now.AddMinutes(i-120),T=(int)Math.Round(238+6*Math.Sin(x*1.25)+i*.14+2.6*Math.Sin(3*x)+rng.NextDouble()*1.4),
                    H=(int)(576-38*Math.Sin(x*.8)-i*.48+rng.NextDouble()*5), L=(int)(750+180*Math.Cos(x)+44*Math.Sin(2*x)+rng.NextDouble()*32),
                    P=29+i%17, Flags=15,Count=i+1});
            }
            Notice("离线演示使用模拟数据，未连接设备。导出的 CSV 会标注 demo。");
        }
        void SelectPort() {
            var menu=new ContextMenuStrip{Font=new Font("Microsoft YaHei UI",10)};
            string[] ports=Ports();
            foreach(string value in ports) {
                var item=new ToolStripMenuItem(value){Checked=port==value};
                item.Click+=delegate {port=value; Notice("已选择 "+value+"，点击连接开始采集。");};
                menu.Items.Add(item);
            }
            if(ports.Length==0) {port="";menu.Items.Add("未找到串口，插入设备后重试").Enabled=false;}
            menu.Closed+=delegate {BeginInvoke((Action)(()=>menu.Dispose()));};
            menu.Show(this,ToClient(672,68));
        }
        void Connect() {Connect(false);}
        void Connect(bool autoStart) {
            if(working) {quit=stopping=true; Notice("正在结束串口会话…");return;}
            if(port=="") {SelectPort(); return;}
            automatic=autoStart;
            ResetData(); quit=cancel=stopping=false; working=true; job=pending=0;
            Notice("正在连接 "+port+"，等待监测仪响应…");
            var worker=new Thread(Run){IsBackground=false,Name="MikaSerial"};
            worker.Start();
        }
        void SendUI(Action f) {
            try { if(!IsDisposed && IsHandleCreated) BeginInvoke(f); }
            catch(InvalidOperationException) {}
        }
        void Run() {
            string error=null;
            try {
                if(automatic && MikaPort(SerialPort.GetPortNames())!=port)
                    throw new IOException("设备已变化，请手动选择串口。");
                using(var device=new SerialLink(port)) {
                    if(automatic && MikaPort(SerialPort.GetPortNames())!=port)
                        throw new IOException("设备已变化，已取消通信。");
                    Wire w=new Wire(device);
                    w.Hello();
                    bool first=true;
                    while(!quit) {
                        int request=Interlocked.Exchange(ref pending,0); if(request==1) {
                            w.Sync(()=>quit);
                            SendUI(()=>{job=0; Notice("校时成功，已通过两次回读和走时检查。");});
                        } else if(request==2) {
                            var list=new List<Sample>();
                            int expected=-1;
                            try {
                                expected=w.Download(list,(n,m)=>SendUI(()=>{read=n;total=m;Invalidate();}),()=>quit||cancel);
                            } finally {
                                SendUI(()=>{
                                    job=0;
                                    partialLog=list.Count!=expected;
                                    history=list; historical=history.Count>0; hoverIndex=-1;
                                    Notice(partialLog?"历史不完整，保留 "+list.Count+" 条记录。":list.Count==0?"设备暂无历史记录。":"已下载 "+list.Count+" 条历史记录，可导出当前视图。",partialLog);
                                });
                            }
                        }
                        if(quit) break;
                        Sample s=w.Poll(); bool init=first; first=false;
                        SendUI(()=>{
                            if(init) {connected=true; Notice("已连接 "+port+"，正在采集环境数据。");}
                            live.Add(s); if(live.Count>3600) live.RemoveAt(0);
                            Invalidate();
                        });
                        for(int i=0;i<20 && !quit && Thread.VolatileRead(ref pending)==0;i++) Thread.Sleep(50);
                    }
                }
            } catch(Exception ex) {error=ex.Message;}
            finally {
                SendUI(()=>{
                    connected=working=stopping=false; job=0;
                    Notice(quit?"已断开，保留本次数据。":("连接中断 · "+error+"   点击重试。"),!quit);
                });
            }
        }
        void Download() {
            if(job==2) {cancel=true;Notice("正在停止下载…");return;}
            read=total=0; cancel=false; job=2; Interlocked.Exchange(ref pending,2); Notice("正在读取设备历史，完成后自动恢复实时采集。");
        }
        void SetClock() {
            if(MessageBox.Show(this,"将设备时间设为电脑本地时间 "+DateTime.Now.ToString("yyyy-MM-dd HH:mm:ss zzz",Wire.Inv)+" ？\n调整时间可能使历史时间戳跳变。","设备校时",MessageBoxButtons.OKCancel,MessageBoxIcon.Question)==DialogResult.OK && connected && job==0) {
                job=1; Interlocked.Exchange(ref pending,1); Notice("正在写入时钟并验证走时…");
            }
        }
        void SaveCsv() {
            using(var dlg=new SaveFileDialog{Filter="CSV 文件|*.csv",FileName="MIKA_"+Source+"_"+DateTime.Now.ToString("yyyyMMdd_HHmmss",Wire.Inv)+".csv"}) {
                if(dlg.ShowDialog(this)!=DialogResult.OK) return;
                try {
                    using(var w=new StreamWriter(dlg.FileName,false,new UTF8Encoding(true))) Csv.Write(w,Rows,Source);
                    Notice("已导出 "+Rows.Count+" 条记录至 "+dlg.FileName);
                } catch(Exception ex) {Notice("保存失败 · "+ex.Message,true);}
            }
        }
        void LoadCsv() {
            using(var dlg=new OpenFileDialog{Filter="MIKA 导出文件|*.csv"}) {
                if(dlg.ShowDialog(this)!=DialogResult.OK) return;
                try {
                    string src;
                    List<Sample> data;
                    if(new FileInfo(dlg.FileName).Length>4000000) throw new FormatException();
                    using(var r=new StreamReader(dlg.FileName,Encoding.UTF8)) data=Csv.Read(r,out src);
                    BeginPreview(); replay=true; fileSource=src; live.AddRange(data);
                    Notice("已载入 "+data.Count+" 条记录 · "+Path.GetFileName(dlg.FileName));
                } catch(Exception) {Notice("读取失败，请选择本软件导出的原始 CSV 文件。",true);}
            }
        }
        [DllImport("user32.dll")] static extern bool SetProcessDPIAware();
        [STAThread]
        public static int Main(string[] args) {
            SetProcessDPIAware();
            Application.EnableVisualStyles(); Application.SetCompatibleTextRenderingDefault(false);
            if(args.Length!=0 && args[0]=="--test") return Test.Run();
            using(var win=new Station(false)){
                if(args.Length==1&&args[0]=="--connect"&&win.port!="")
                    win.Shown+=delegate {win.Connect(true);};
                Application.Run(win);
            }
            return 0;
        }
    }
}
