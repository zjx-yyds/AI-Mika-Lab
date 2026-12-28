using System;
using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Imaging;
using System.IO;
using System.Text;
using System.Windows.Forms;
namespace Mika {
    internal partial class Station {
        sealed class Script : ILink {
            readonly Queue<string> data;
            public Script(params string[] exchanges) {data=new Queue<string>(exchanges);}
            public string Request(string command,string prefix) {
                if(data.Dequeue()!=command) throw new Exception("unexpected request: "+command);
                return data.Dequeue();
            }
            public void Dispose() { if(data.Count!=0) throw new Exception("incomplete script"); }
        }
        sealed class ClockSim : ILink {
            public int Reads;
            DateTime start;
            public string Request(string command,string prefix) {
                if(command.StartsWith("!SET",StringComparison.Ordinal)) {
                    start=Wire.Time(command.Substring(4,15));
                    if(command!=Wire.Frame(start)) throw new Exception("set frame");
                    return "SET "+Wire.Digits(start);
                }
                if(command!="!GET" || start==DateTime.MinValue) throw new Exception("missing set");
                Reads++;
                return "RTC "+Wire.Digits(DateTime.Now);
            }
            public void Dispose() {}
        }
        internal static class Test {
            static readonly List<string> messages=new List<string>();
            static void Assert(bool b,string label) {
                if(!b) throw new Exception(label);
                messages.Add("PASS "+label);
            }
            static bool Reject(Action work) {
                try {work();} catch(InvalidDataException) {return true;} return false;
            }
            public static int Run() {
                string dir=AppDomain.CurrentDomain.BaseDirectory;
                int code=0;
                try {
                    foreach(string frame in new[]{"!SET200001010000007*2B","!SET202402292359595*5F","!SET202602180447584*AF","!SET202612312359595*1B","!SET209912312359595*6E"})
                        Assert(Wire.Frame(Wire.Time(frame.Substring(4,15)))==frame,frame);
                    Assert(Reject(()=>Wire.Time("202402292359594")),"bad weekday rejected");
                    using(var clock=new ClockSim()) {
                        new Wire(clock).Sync(()=>false);
                        Assert(clock.Reads==2,"SET and two GET readbacks");
                    }
                    using(var mock=new Script("!HELLO","MIKA RTC1","!ENV","ENV,202402292359595,-9,567,65534,12,511,1000",
                        "!ENV","ENV,000000000000000,100,200,3,4,0,0","!ENV","ENV,202402292359595,15,1001,300,4,7,12")) {
                        var dev=new Wire(mock);dev.Hello();
                        Sample a=dev.Poll(),b=dev.Poll();
                        Assert(a.Show(0)=="-0.9" && a.Show(1)=="56.7" && a.L==65534 && a.P==12 && a.Flags==511 && a.Count==1000,"ENV units / raw ALS / flags");
                        Assert(!b.T.HasValue && !b.H.HasValue && !b.L.HasValue && !b.P.HasValue,"missing channels");
                        Assert(Reject(()=>dev.Poll()),"bad RH rejected");
                    }
                    using(var mock=new Script("!ENV","ENV,202402292359595,243,754,27,65535,511,12")) {
                        var a=new Wire(mock).Poll();
                        var output=new StringWriter(Wire.Inv);
                        Csv.Write(output,new List<Sample>{a},"live");
                        string name;
                        var b=Csv.Read(new StringReader(output.ToString()),out name)[0];
                        Assert(a.P==null && b.P==null && b.Flags==511 && (b.Flags&128)!=0 && (b.Flags&256)!=0,"unavailable PS and 9-bit flags survive CSV");
                    }
                    Action<int,int> noop=(a,b)=>{};
                    var whole=new List<string>{"!FREEZE","FROZEN,1000"};
                    for(int i=0;i<1000;i++) {
                        whole.Add("!LOG"+i.ToString("D4",Wire.Inv));
                        whole.Add("LOG,"+i+","+(1000-i)+",225,453,333,"+(i%4));
                    }
                    whole.Add("!LIVE");whole.Add("LIVE");
                    using(var mock=new Script(whole.ToArray())) {
                        var batch=new List<Sample>();
                        int n=new Wire(mock).Download(batch,noop,()=>false);
                        Assert(n==1000 && batch.Count==1000 && batch[0].At==Wire.Base.AddMinutes(1) && batch[999].At==Wire.Base.AddMinutes(1000),"1000-row full snapshot and release");
                    }
                    var rows=new List<Sample>();
                    using(var mock=new Script("!FREEZE","FROZEN,3","!LOG0000","LOG,0,1441,240,450,120,2","!LOG0001","LOG,1,1440,-11,990,65535,3","!LOG0002","ERR LOG","!LIVE","LIVE")) {
                        int n=new Wire(mock).Download(rows,noop,()=>false);
                        Assert(n==3 && rows.Count==2 && rows[0].At==new DateTime(2000,1,2) && rows[0].T==-11 && rows[0].L==null && (rows[1].Flags&48)==32,"partial snapshot / order / epoch / alert");
                    }
                    var sw=new StringWriter(Wire.Inv);Csv.Write(sw,rows,"history_partial");
                    string mode;
                    var copy=Csv.Read(new StringReader(sw.ToString()),out mode);
                    Assert(mode=="history_partial" && copy[0].L==null && copy[0].T==-11 && (copy[0].Flags&48)==48 && copy[1].L==120,"CSV round-trip including missing light / alarms");
                    using(var mock=new Script("!FREEZE","FROZEN,200","!LIVE","LIVE")) {
                        var batch=new List<Sample>();
                        Assert(new Wire(mock).Download(batch,noop,()=>true)==200 && batch.Count==0,"cancel releases snapshot");
                    }
                    using(var mock=new Script("!FREEZE","FROZEN,2","!LOG0000","LOG,1,1,23,450,0,1","!LIVE","LIVE")) {
                        Assert(Reject(()=>new Wire(mock).Download(new List<Sample>(),noop,()=>false)),"wrong log index releases snapshot");
                    }
                    using(var mock=new Script("!FREEZE","FROZEN,2","!LOG0000","LOG,0,1,23,450,0,1","!LOG0001","ERR RX","!LIVE","LIVE")) {
                        var batch=new List<Sample>();
                        Assert(Reject(()=>new Wire(mock).Download(batch,noop,()=>false)) && batch.Count==1,"interrupted transfer keeps valid part");
                    }
                    using(var app=new Station(true)) using(var bmp=new Bitmap(W,H)) using(var g=Graphics.FromImage(bmp)) {
                        app.Draw(g,bmp.Size);
                        Assert(!app.working && app.Rows.Count==0 && app.buttons.Count>0,"initial state disconnected");
                        app.live.Add(new Sample{At=Wire.Base,Flags=0});
                        app.Demo(); app.Draw(g,bmp.Size);
                        bmp.Save(Path.Combine(dir,"preview.png"),ImageFormat.Png);
                        Assert(app.Rows.Count==121 && app.Source=="demo","offline demo and rendering");
                        app.buttons.Find(b=>b.Item1.Contains(460,185)).Item2();
                        app.hoverIndex=50;app.Draw(g,bmp.Size);
                        Assert(app.metric==1,"switch to humidity and inspect sample");
                        var sampleCsv=new StringWriter(Wire.Inv);
                        Csv.Write(sampleCsv,app.Rows,app.Source);
                        Assert(Csv.Read(new StringReader(sampleCsv.ToString()),out mode).Count==121 && mode=="demo","demo CSV keeps simulation label");
                        app.Demo();
                        Assert(app.Rows.Count==1 && app.Rows[0].At==Wire.Base,"preview retains previous session");
                        app.history=copy;app.historical=true;app.partialLog=true;
                        app.metric=2; app.Draw(g,bmp.Size);
                        Assert(app.Source=="history_partial","partial history render");
                        app.ResetData();app.live.Add(new Sample{At=DateTime.Now,Flags=0});app.Draw(g,bmp.Size);
                        Assert(app.Rows[0].Show(2)=="—","invalid sample render");
                    }
                } catch(Exception ex) {messages.Add("FAIL "+ex);code=1;}
                File.WriteAllLines(Path.Combine(dir,"test.log"),messages,Encoding.UTF8);
                return code;
            }
        }
    }
}
