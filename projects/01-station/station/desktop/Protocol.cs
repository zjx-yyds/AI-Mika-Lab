using System;
using System.IO;
using System.IO.Ports;
using System.Text;
using System.Collections.Generic;
using System.Diagnostics;
using System.Threading;
using System.Globalization;

namespace Mika {
    internal class Sample {
        public DateTime At;
        public int? T, H, L, P;
        public int Flags, Count;
        public int? Value(int n) { return n==0?T:n==1?H:L; }
        public string Show(int n) {
            int? x=Value(n);
            return !x.HasValue?"—":n==2?x.Value.ToString(Wire.Inv):(x.Value/10.0).ToString("F1",Wire.Inv);
        }
    }

    internal interface ILink : IDisposable { string Request(string cmd,string prefix); }
    internal sealed class SerialLink : ILink {
        readonly SerialPort port;
        public SerialLink(string name) {
            port=new SerialPort(name,9600,Parity.None,8,StopBits.One);
            try {
                port.ReadTimeout=150; port.WriteTimeout=800;
                port.Encoding=Encoding.ASCII; port.NewLine="\n";
                port.Open(); port.DiscardInBuffer();
            } catch { port.Dispose(); throw; }
        }
        public string Request(string cmd,string prefix) {
            port.WriteLine(cmd);
            var timer=Stopwatch.StartNew();
            var b=new StringBuilder();
            bool bad=false;
            while(timer.ElapsedMilliseconds<2500) {
                int x;
                try { x=port.ReadByte(); } catch(TimeoutException) { continue; }
                if(x=='\n') {
                    string reply=b.ToString().TrimEnd('\r'); b.Clear();
                    if(!bad && (reply.StartsWith(prefix,StringComparison.Ordinal) || reply.StartsWith("ERR ",StringComparison.Ordinal))) return reply;
                    bad=false;
                } else if ((x==13 || (x>=32 && x<=126)) && b.Length<128) b.Append((char)x);
                else bad=true;
            }
            throw new TimeoutException("通信超时，请检查串口、SW2 和环境监测固件");
        }
        public void Dispose() { port.Dispose(); }
    }

    internal sealed class Wire {
        public static readonly CultureInfo Inv=CultureInfo.InvariantCulture;
        public static readonly DateTime Base=new DateTime(2000,1,1);
        readonly ILink link;
        public Wire(ILink l) { link=l; }
        static void Check(bool ok) { if(!ok) throw new InvalidDataException("设备回包格式或内容有误"); }
        public static int Num(string s,int min,int max) {
            int n; Check(int.TryParse(s,NumberStyles.AllowLeadingSign,Inv,out n) && n>=min && n<=max);
            return n;
        }
        public static string Digits(DateTime t) {
            Check(t.Year>=2000 && t.Year<2100);
            return t.ToString("yyyyMMddHHmmss",Inv)+((int)t.DayOfWeek+1).ToString(Inv);
        }
        public static DateTime Time(string s) {
            DateTime t;
            Check(s.Length==15);
            Check(DateTime.TryParseExact(s.Substring(0,14),"yyyyMMddHHmmss",Inv,DateTimeStyles.None,out t) && Digits(t)==s);
            return t;
        }
        public static string Frame(DateTime now) {
            string digits=Digits(now);
            int crc=0;
            foreach(char c in digits) {
                crc^=c;
                for(int i=0;i<8;i++) crc=((crc<<1)^((crc&128)!=0?7:0))&255;
            }
            return "!SET"+digits+"*"+crc.ToString("X2",Inv);
        }
        string Ask(string cmd,string key) {
            string result=link.Request(cmd,key);
            if(result.StartsWith("ERR ",StringComparison.Ordinal)) throw new IOException("设备报告 "+result);
            Check(result.StartsWith(key,StringComparison.Ordinal));
            return result.Substring(key.Length);
        }
        public void Hello() { Check(Ask("!HELLO","MIKA ")=="RTC1"); }
        public void Sync(Func<bool> cancelled) {
            Thread.Sleep(1000-DateTime.Now.Millisecond);
            if(cancelled()) throw new OperationCanceledException();
            string command=Frame(DateTime.Now);
            Check(Ask(command,"SET ")==command.Substring(4,15));
            DateTime first=Time(Ask("!GET","RTC "));
            Thread.Sleep(1250);
            DateTime next=Time(Ask("!GET","RTC "));
            if((next-first).TotalSeconds<1 || (next-first).TotalSeconds>2 || Math.Abs((DateTime.Now-next).TotalSeconds)>1.5)
                throw new IOException("校时后走时检查未通过，请重试");
        }
        public Sample Poll() {
            string[] a=Ask("!ENV","ENV,").Split(',');
            Check(a.Length==7);
            var s=new Sample {Flags=Num(a[5],0,511),Count=Num(a[6],0,10000)};
            if((s.Flags&4)!=0) s.At=Time(a[0]);
            else { Check(a[0]=="000000000000000"); s.At=DateTime.Now; }
            if((s.Flags&1)!=0) { s.T=Num(a[1],-32768,32767); s.H=Num(a[2],0,1000); }
            if((s.Flags&2)!=0) {
                int light=Num(a[3],0,65535), proximity=Num(a[4],0,65535);
                if(light!=65535) s.L=light;
                if(proximity!=65535) s.P=proximity;
            }
            return s;
        }
        public int Download(List<Sample> rows,Action<int,int> progress,Func<bool> cancelled) {
            // This requests a fixed index origin. Never silently join a second snapshot after a timeout.
            try {
                int total=Num(Ask("!FREEZE","FROZEN,"),0,10000);
                var watch=Stopwatch.StartNew();
                progress(0,total);
                for(int i=0;i<total && !cancelled();i++) {
                    if(watch.ElapsedMilliseconds>=8500) throw new TimeoutException("历史快照已超时");
                    watch.Restart();
                    string line=link.Request("!LOG"+i.ToString("D4",Inv),"LOG,");
                    if(line=="ERR LOG") break;
                    Check(line.StartsWith("LOG,",StringComparison.Ordinal));
                    string[] a=line.Split(',');
                    Check(a.Length==7 && Num(a[1],0,9999)==i);
                    int light=Num(a[5],0,65535);
                    var s=new Sample {At=Base.AddMinutes(Num(a[2],0,52595999)),T=Num(a[3],-32768,32767),
                        H=Num(a[4],0,1000),L=light==65535?(int?)null:light,Flags=5|(light==65535?0:2)|(Num(a[6],0,3)<<4)};
                    rows.Add(s);
                    if(i%5==0 || i+1==total) progress(i+1,total);
                }
                return total;
            } finally {
                rows.Reverse();
                Check(Ask("!LIVE","LIVE")=="");
            }
        }
    }

    internal static class Csv {
        public const string Header="source,local_time,time_source,temp_C,rh_percent,als_raw,ps_raw,flags,alert";
        static string Field(Sample row,int n) { return row.Value(n).HasValue?row.Show(n):""; }
        public static void Write(TextWriter w,List<Sample> rows,string source) {
            w.WriteLine(Header);
            foreach(Sample s in rows) {
                bool hist=source.StartsWith("history",StringComparison.Ordinal);
                w.WriteLine(string.Join(",",source,s.At.ToString("yyyy-MM-dd HH:mm:ss",Wire.Inv),
                    source=="demo"?"demo":(s.Flags&4)!=0?"rtc":"pc",Field(s,0),Field(s,1),Field(s,2),
                    s.P.ToString(),hist?"":s.Flags.ToString(Wire.Inv),((s.Flags>>4)&3).ToString(Wire.Inv)));
            }
        }
        static int? Tenths(string s,int min,int max) {
            if(s=="") return null;
            decimal v=decimal.Parse(s,NumberStyles.AllowDecimalPoint|NumberStyles.AllowLeadingSign,Wire.Inv)*10;
            if(v<min || v>max || v!=Math.Truncate(v)) throw new FormatException();
            return (int)v;
        }
        public static List<Sample> Read(TextReader r,out string source) {
            if(r.ReadLine()!=Header) throw new FormatException();
            string line; source=null;
            var rows=new List<Sample>();
            while((line=r.ReadLine())!=null) {
                string[] a=line.Split(',');
                if(a.Length!=9 || rows.Count>=10000) throw new FormatException();
                if(source==null) source=a[0];
                bool hist=source=="history" || source=="history_partial";
                if(source!=a[0] || !(hist || source=="live" || source=="demo")) throw new FormatException();
                var s=new Sample {At=DateTime.ParseExact(a[1],"yyyy-MM-dd HH:mm:ss",Wire.Inv),
                    T=Tenths(a[3],-32768,32767),H=Tenths(a[4],0,1000),
                    Flags=hist?5|(a[5]==""?0:2)|(Wire.Num(a[8],0,3)<<4):Wire.Num(a[7],0,511)};
                if(((s.Flags>>4)&3)!=Wire.Num(a[8],0,3)) throw new FormatException();
                if(a[5]!="") s.L=Wire.Num(a[5],0,65535);
                if(a[6]!="") s.P=Wire.Num(a[6],0,65535);
                if(s.T.HasValue!=((s.Flags&1)!=0) || s.H.HasValue!=s.T.HasValue ||
                   ((s.Flags&2)==0 && (s.L.HasValue || s.P.HasValue)) ||
                   (hist && (s.P.HasValue || a[7]!=""))) throw new FormatException();
                if(a[2]!=(source=="demo"?"demo":(s.Flags&4)!=0?"rtc":"pc")) throw new FormatException();
                rows.Add(s);
            }
            if(rows.Count==0) throw new FormatException();
            return rows;
        }
    }
}
