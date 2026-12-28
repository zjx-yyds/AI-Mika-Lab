using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Text;
using System.Collections.Generic;
using System.Windows.Forms;
using System.Linq;

namespace Mika {
    internal partial class Station {
        static Color C(string rgb) { return ColorTranslator.FromHtml("#"+rgb); }
        static readonly Color Background=C("EEF3F3"),Ink=C("13323B"),Muted=C("536D74"),Teal=C("007B67"),
            Mint=C("8DF0CF"),White=Color.White,Line=C("DEE8E8"),Warn=C("AC451E"),Navy=C("10343A");
        static readonly Color[] Colors={Teal,C("2366B5"),C("A65C09")};
        static readonly string[] Names={"温度","相对湿度","环境光"},Units={"°C","% RH","ALS 原始值"};
        static readonly string[] Alerts={"正常","温度报警","湿度报警","温湿度报警"};
        const int W=1120,H=710;
        float scale=1,dx,dy;
        Graphics g;
        int hoverIndex=-1,focus=-1;
        Point mouse=new Point(-1,-1);
        readonly List<Tuple<Rectangle,Action>> buttons=new List<Tuple<Rectangle,Action>>();
        static GraphicsPath Shape(RectangleF r,float d) {
            var p=new GraphicsPath(); d*=2;
            p.AddArc(r.Left,r.Top,d,d,180,90); p.AddArc(r.Right-d,r.Top,d,d,270,90);
            p.AddArc(r.Right-d,r.Bottom-d,d,d,0,90); p.AddArc(r.Left,r.Bottom-d,d,d,90,90);
            p.CloseFigure(); return p;
        }
        void Box(float x,float y,float w,float h,Color c,int radius=10,Color? border=null,float width=1) {
            using(var p=Shape(new RectangleF(x,y,w,h),radius))
            using(var b=new SolidBrush(c)) {
                g.FillPath(b,p);
                if(border.HasValue) using(var pen=new Pen(border.Value,width)) g.DrawPath(pen,p);
            }
        }
        void Stroke(float x,float y,float u,float v,Color color,float lw=1) {
            using(var p=new Pen(color,lw){StartCap=LineCap.Round,EndCap=LineCap.Round}) g.DrawLine(p,x,y,u,v);
        }
        void Dot(float x,float y,float r,Color color) {
            using(var b=new SolidBrush(color)) g.FillEllipse(b,x-r,y-r,2*r,2*r);
        }
        void Label(string s,float x,float y,float w,float size,Color color,bool bold=false,int align=0,bool digits=false) {
            using(var font=new Font(digits?"Segoe UI":"Microsoft YaHei UI",size,bold?FontStyle.Bold:FontStyle.Regular,GraphicsUnit.Pixel))
            using(var b=new SolidBrush(color))
            using(var f=new StringFormat {Alignment=(StringAlignment)align, LineAlignment=StringAlignment.Center,
                FormatFlags=StringFormatFlags.NoWrap,Trimming=StringTrimming.EllipsisCharacter}) {
                g.DrawString(s,font,b,new RectangleF(x,y-size,w,size*2),f);
            }
        }
        void ActionArea(Rectangle r,Action click) {
            if(click==null)return;
            if(r.Contains(mouse)) Box(r.X,r.Y,r.Width,r.Height,Color.FromArgb(22,Teal),8);
            if(focus==buttons.Count) Box(r.X+2,r.Y+2,r.Width-4,r.Height-4,Color.Transparent,7,C("36A9FF"),2);
            buttons.Add(Tuple.Create(r,click));
        }
        void Button(int x,int y,int w,string title,Action action,bool on=false,bool nav=false,int h=38) {
            Color bg=on?(nav?Mint:Teal):nav?C("21474E"):C("F0F5F5");
            Color fg=on?(nav?Navy:White):nav?White:Ink;
            Box(x,y,w,h,bg,8);
            Label(title,x,y+h/2,w,14,action==null?Color.FromArgb(115,fg):fg,true,1);
            if(action!=null) ActionArea(new Rectangle(x,y,w,h),action);
        }
        Point ToClient(int x,int y){return new Point((int)(x*scale+dx),(int)(y*scale+dy));}
        protected override void OnMouseMove(MouseEventArgs e) {
            base.OnMouseMove(e);
            mouse=new Point((int)((e.X-dx)/scale),(int)((e.Y-dy)/scale));
            hoverIndex=mouse.X>=106 && mouse.X<=742 && mouse.Y>=366 && mouse.Y<=563 && Rows.Count>1?
                (int)Math.Round((mouse.X-106)*(Rows.Count-1)/636.0):-1;
            Cursor=buttons.Any(b=>b.Item1.Contains(mouse))?Cursors.Hand:hoverIndex>=0?Cursors.Cross:Cursors.Default;
            Invalidate();
        }
        protected override void OnMouseLeave(EventArgs e) {
            mouse=new Point(-1,-1); hoverIndex=-1; Invalidate();base.OnMouseLeave(e);
        }
        protected override void OnMouseClick(MouseEventArgs e) {
            if(e.Button==MouseButtons.Left) {
                Point pt=new Point((int)((e.X-dx)/scale),(int)((e.Y-dy)/scale));
                var b=buttons.Find(a=>a.Item1.Contains(pt));
                if(b!=null) {focus=-1;b.Item2();Invalidate();}
            }
            base.OnMouseClick(e);
        }
        protected override bool ProcessCmdKey(ref Message m,Keys key) {
            if(buttons.Count>0 && (key==Keys.Tab || key==(Keys.Tab|Keys.Shift))) {
                focus=(focus+(key==Keys.Tab?1:-1)+buttons.Count)%buttons.Count;
                Invalidate();return true;
            }
            if((key==Keys.Enter || key==Keys.Space) && focus>=0 && focus<buttons.Count) {
                buttons[focus].Item2();focus=-1;Invalidate();return true;
            }
            return base.ProcessCmdKey(ref m,key);
        }
        void Symbol(int x,int y,int n,Color c) {
            using(var pen=new Pen(c,2.1f){StartCap=LineCap.Round,EndCap=LineCap.Round}) {
                if(n==0) {
                    g.DrawArc(pen,x-3,y-10,6,6,180,180);
                    Stroke(x-3,y-7,x-3,y+1,c,2);Stroke(x+3,y-7,x+3,y+1,c,2);
                    g.DrawArc(pen,x-5,y,10,10,-53,286);Dot(x,y+5,2,c);Stroke(x,y-3,x,y+5,c,1.7f);
                } else if(n==1) {
                    g.DrawBezier(pen,x,y-10,x-1,y-7,x-8,y-1,x-7,y+3);
                    g.DrawBezier(pen,x,y-10,x+1,y-7,x+8,y-1,x+7,y+3);
                    g.DrawArc(pen,x-7,y-4,14,14,0,180);
                    g.DrawArc(pen,x-3,y,6,6,100,65);
                } else {
                    g.DrawEllipse(pen,x-5,y-5,10,10);
                    for(int i=0;i<8;i++) {
                        float a=(float)Math.Cos(i*Math.PI/4),b=(float)Math.Sin(i*Math.PI/4);
                        Stroke(x+a*8.5f,y+b*8.5f,x+a*11,y+b*11,c,1.8f);
                    }
                }
            }
        }
        void Card(int n,Sample last) {
            int x=28+358*n;
            Color color=Colors[n];
            Box(x,112,348,147,White,14,n==metric?color:Line,n==metric?1.8f:1f);
            Dot(x+38,146,18,Color.FromArgb(23,color));Symbol(x+38,146,n,color);
            Label(Names[n],x+66,146,150,16,Ink,true);
            bool error=last!=null && n<2 && (last.Flags&(16<<n))!=0;
            bool valid=last!=null && last.Value(n).HasValue;
            Dot(x+266,146,4,error?Warn:valid?color:Muted);
            Label(error?"报警":valid?"有效":last==null?"待机":"缺测",x+276,146,60,13,error?Warn:Muted);
            string value=last==null?"—":last.Show(n);
            Label(value,x+17,203,165,value.Length>5?36:46,Ink,true,0,true);
            Label(Units[n],x+22,239,190,13,Muted,true);
            if(Rows.Count>1) Curve(n,x+193,184,133,45,false);
            ActionArea(new Rectangle(x,112,348,147),()=>{metric=n;});
        }
        void Curve(int n,int x,int y,int w,int h,bool full) {
            int count=Rows.Count;
            int min=int.MaxValue,max=int.MinValue,sum=0,good=0;
            foreach(var sample in Rows) {
                var m=sample.Value(n); if(!m.HasValue) continue;
                min=Math.Min(min,m.Value);max=Math.Max(max,m.Value);sum+=m.Value;good++;
            }
            if(good==0) {
                if(full) Label(count==0?"等待采集数据":"当前通道没有有效读数",x,y+h/2,w,16,Muted,false,1);
                return;
            }
            Color c=Colors[n];
            int step=Math.Max(n==0?5:n==1?13:16,(int)Math.Ceiling((max-min)/3.0));
            int lo=Math.Max(n==0?int.MinValue:0,(min+max)/2-2*step);
            float span=step*4f;
            if(full) {
                for(int i=0;i<5;i++) {
                    int v=lo+step*i;float ay=y+h-h*i/4f;
                    Stroke(x,ay,x+w,ay,Line);
                    Label(n==2?v.ToString():(v/10.0).ToString("F1",Wire.Inv),x-74,ay,62,13,Muted,false,2,true);
                }
                for(int i=0;i<5 && i<count;i++) {
                    int j=(int)Math.Round(i*(count-1)/4.0);
                    if(count<5) j=i;
                    float ax=x+w*j/(float)Math.Max(1,count-1);
                    var range=Rows[count-1].At-Rows[0].At;
                    string format=Math.Abs(range.TotalHours)>=23?"MM-dd HH:mm":Math.Abs(range.TotalMinutes)<5?"HH:mm:ss":"HH:mm";
                    Label(Rows[j].At.ToString(format,Wire.Inv),ax-50,y+h+23,100,13,Muted,false,1,true);
                }
                double d=n==2?1:10;
                string stat=String.Format(Wire.Inv,"最低  {0:F1}      平均  {1:F1}      最高  {2:F1}",min/d,sum/d/good,max/d);
                Label(stat,48,624,465,14,Muted);
                Label(good+" / "+count+" 个有效点",504,624,248,13,Muted,false,2);
            }
            var points=new List<PointF>();
            using(var pen=new Pen(c,full?2.6f:1.8f){LineJoin=LineJoin.Round}) {
                for(int i=0;i<=count;i++) {
                    var raw=i<count?Rows[i].Value(n):null;
                    bool gap=false;
                    if(raw.HasValue && i>0 && points.Count>0) {
                        double elapsed=(Rows[i].At-Rows[i-1].At).TotalSeconds;
                        gap=elapsed<0 || (Source.StartsWith("history",StringComparison.Ordinal)?elapsed!=60:Source=="demo"?elapsed>60:elapsed>3);
                    }
                    if(raw.HasValue && !gap) {
                        float px=x+w*i/(float)Math.Max(1,count-1),py=y+h-h*(raw.Value-lo)/span;
                        points.Add(new PointF(px,py));
                        if(full && n<2 && (Rows[i].Flags&(16<<n))!=0) Dot(px,py,4,Warn);
                        if(full && i==count-1) {Dot(px,py,9,Color.FromArgb(40,c));Dot(px,py,5,c);}
                    } else if(points.Count>0) {
                        if(points.Count>1) {
                            PointF[] line=points.ToArray();
                            points.Add(new PointF(line[line.Length-1].X,y+h));points.Add(new PointF(line[0].X,y+h));
                            using(var fill=new LinearGradientBrush(new Rectangle(x,y,w,h+1),Color.FromArgb(56,c),Color.FromArgb(1,c),90f))
                                g.FillPolygon(fill,points.ToArray());
                            g.DrawLines(pen,line);
                        } else Dot(points[0].X,points[0].Y,3,c);
                        points.Clear();
                        if(gap)i--; // reprocess this point as a new segment
                    }
                }
            }
            if(full && hoverIndex>=0 && hoverIndex<count) {
                Sample a=Rows[hoverIndex];
                int px=x+w*hoverIndex/Math.Max(1,count-1),bx=px>x+w-212?px-202:px+10;
                Stroke(px,y,px,y+h,Muted);
                if(a.Value(n).HasValue) Dot(px,y+h-h*(a.Value(n).Value-lo)/span,5,c);
                Box(bx,y+12,192,86,Navy,9);
                Label(a.At.ToString("yyyy-MM-dd HH:mm:ss",Wire.Inv),bx+12,y+31,175,13,White);
                Label(a.Show(n)+"  "+Units[n],bx+12,y+55,175,16,Mint,true);
                Label((a.Flags&1)==0?"温湿度缺测":Alerts[(a.Flags>>4)&3],bx+12,y+79,175,13,White);
            }
        }
        void Row(int i,string key,string value,bool alert=false) {
            int y=355+i*34;
            Label(key,819,y,105,14,Muted);
            Label(value,898,y,171,14,alert?Warn:Ink,true,2);
        }
        protected override void OnPaint(PaintEventArgs e) { Draw(e.Graphics,ClientSize); }
        void Draw(Graphics graphics,Size size) {
            g=graphics; buttons.Clear();
            g.Clear(Background); g.SmoothingMode=SmoothingMode.AntiAlias;
            g.TextRenderingHint=TextRenderingHint.AntiAliasGridFit;
            scale=Math.Min(size.Width/(float)W,size.Height/(float)H);
            dx=(size.Width-W*scale)/2; dy=(size.Height-H*scale)/2;
            g.TranslateTransform(dx,dy);g.ScaleTransform(scale,scale);
            using(var bg=new SolidBrush(Navy))g.FillRectangle(bg,-dx/scale,0,size.Width/scale,88);
            Box(28,22,44,44,Mint,13);
            for(int j=0;j<4;j++) {
                int z=new[]{10,22,15,26}[j]; Stroke(39+j*7,45-z/2,39+j*7,45+z/2,Navy,3.5f);
            }
            Label("微候",85,43,82,26,White,true);
            Label("MIKA",157,44,81,22,Mint,true,0,true);
            Stroke(238,32,238,56,C("446267"));
            Label("桌面环境监测仪",254,44,158,15,C("D8E9E8"));
            bool offline=demo || replay;
            string state=Source=="demo"?"离线演示":replay?"文件回放":connected?"已连接":working?"连接中":live.Count>0?"已断开":"未连接";
            Dot(557,44,4.5f,offline?C("FFCE79"):connected?Mint:C("A6BCBE"));
            Label(state,569,44,98,14,offline?C("FFDA9F"):White,true);
            Button(672,25,143,(port==""?"选择串口":port)+"    ▾",working||offline?null:(Action)SelectPort,false,true);
            Button(825,25,112,stopping?"断开中":working?"断开":failed?"重试":"连接",offline||stopping?null:(Action)Connect,!working&&!offline,true);
            Button(947,25,145,offline?"退出预览":"离线演示",working?null:(Action)Demo,false,true);
            Sample last=Rows.Count==0?null:Rows[Rows.Count-1];
            for(int n=0;n<3;n++) Card(n,last);
            Box(28,279,750,373,White,14,Line);
            Label(Names[metric]+"趋势",48,316,171,21,Ink,true);
            Label(Units[metric],211,318,130,14,Muted);
            if(offline) Label(Source=="demo"?"模拟数据  ·  2 小时":Source=="history_partial"?"回放  ·  历史不完整":"CSV  ·  回放",465,317,285,15,Source=="demo"||Source=="history_partial"?Warn:Muted,true,2);
            else {
                Button(564,299,88,"实时",()=>{historical=false;hoverIndex=-1;},!historical,false,34);
                Button(659,299,95,partialLog?"历史 · 缺":"历史",history.Count==0?null:(Action)(()=>{historical=true;hoverIndex=-1;}),historical,false,34);
            }
            Curve(metric,106,366,636,197,true);
            Box(796,279,296,373,White,14,Line);
            Label(offline?"数据概况":historical?"历史概况":"设备概况",818,316,170,19,Ink,true);
            Label(offline?"离线":historical?"存档":"9600  8N1",967,316,102,13,Muted,false,2,true);
            int fl=last==null?0:last.Flags;
            bool log=Source.StartsWith("history",StringComparison.Ordinal);
            Row(0,log?"末条时间":last!=null && (fl&4)==0?"电脑时间":offline?"样本时间":"设备时间",last==null?"—":last.At.ToString("MM-dd  HH:mm:ss",Wire.Inv));
            Row(1,log?"报警记录":"接近原始值",log?Rows.Count(s=>(s.Flags&48)!=0)+" 条":last==null||!last.P.HasValue?"—":last.P.ToString());
            Row(2,"报警状态",last==null?"—":(fl&1)==0?"温湿度缺测":Alerts[(fl>>4)&3]+((fl&128)!=0?" · 已消音":""),(fl&48)!=0);
            Row(3,log?"完整性":"屏幕 / 蜂鸣",log?partialLog || Source=="history_partial"?"有缺失":"完整":last==null?"—":((fl&64)!=0?"息屏":"亮屏")+" / "+((fl&256)!=0?"关":"开"),Source=="history_partial");
            Row(4,offline||log?"记录数量":"设备历史",offline||log?Rows.Count+" 条":last==null?"—":(fl&8)==0?"存储不可用":last.Count+" 条");
            Stroke(819,512,1069,512,Line);
            bool ready=connected && !stopping && job==0;
            Button(818,530,122,job==1?"校时中…":"设备校时",ready?(Action)SetClock:null);
            Button(948,530,121,job==2?"停止下载":"下载历史",job==2 || ready?(Action)Download:null);
            Button(818,582,122,"打开 CSV",working?null:(Action)LoadCsv);
            Button(948,582,121,"导出 CSV",last==null || job!=0?null:(Action)SaveCsv,last!=null && job==0);
            Dot(36,680,4,failed?Warn:Teal);
            Label(job==2?"正在下载历史   "+read+" / "+total+" 条，实时轮询已暂停。":status,50,680,888,14,failed?Warn:Muted);
            Label("MIKA    /    1.0",926,680,166,13,Muted,true,2,true);
            g.ResetTransform();
        }
    }
}
