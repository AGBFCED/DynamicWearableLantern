// Original DWL interface artwork. Build with csc /r:System.Drawing.dll HudArt.cs
using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.Drawing.Text;
using System.IO;
class HudArt {
 static Graphics g;
 static bool ice;
 static string dir;
 static Color Hex(string x){return ColorTranslator.FromHtml("#"+x);}
 static Color Tone(string fire,string silver){return Hex(ice?silver:fire);}
 static Color A(Color c,int a){return Color.FromArgb(a,c);}
 static Color edge,bright,dark,glow,fill;
 static PointF[] Points(params float[] v){
  PointF[] p=new PointF[v.Length/2];for(int i=0;i<p.Length;i++)p[i]=new PointF(v[2*i],v[2*i+1]);return p;
 }
 static void Line(Color c,float w,params float[] v){
  using(Pen p=new Pen(c,w)){p.LineJoin=LineJoin.Round;g.DrawLines(p,Points(v));}
 }
 static void Rim(Color c,float w,params float[] v){
  using(Pen p=new Pen(c,w)){p.LineJoin=LineJoin.Round;g.DrawPolygon(p,Points(v));}
 }
 static void Poly(Color c,params float[] v){using(var b=new SolidBrush(c))g.FillPolygon(b,Points(v));}
 static void Grad(Color top,Color bot,float y,float ht,params float[] v){
  using(var b=new LinearGradientBrush(new RectangleF(0,y-.25f,100,ht+.5f),top,bot,90))g.FillPolygon(b,Points(v));
 }
 static void Orb(float x,float y,float radius,Color col){
  using(var p=new GraphicsPath()){
   p.AddEllipse(x-radius,y-radius,2*radius,2*radius);
   using(var b=new PathGradientBrush(p)){b.CenterColor=col;b.SurroundColors=new Color[]{A(col,0)};g.FillPath(b,p);}
  }
 }
 static void Jewel(float x,float y,float s,Color col){
  Poly(dark,x-s-1,y,x,y-s-1,x+s+1,y,x,y+s+1);
  Poly(col,x-s,y,x,y-s,x+s,y,x,y+s);
  Poly(A(bright,180),x-s,y,x,y-s,x+s,y,x,y+.3f);
 }
 static void Layer(string name,int w,int h,Action fn){
  using(var img=new Bitmap(4*w,4*h,PixelFormat.Format32bppArgb))
  using(g=Graphics.FromImage(img)){
   g.SmoothingMode=SmoothingMode.AntiAlias;g.PixelOffsetMode=PixelOffsetMode.HighQuality;
   g.ScaleTransform(4,4);
   fn();
   img.Save(Path.Combine(dir,name+".png"),ImageFormat.Png);
  }
 }
 static float[] outline={3,30,17,6,44,6,48,9,267,9,279,21,279,39,267,51,48,51,44,54,17,54};
 static void Background(){
  Grad(A(Tone("28231f","152536"),246),A(Tone("100f11","0c111b"),247),6,48,outline);
  Poly(A(Hex("080b10"),228),56,39,61,33,261,33,266,39,261,45,61,45);
  Orb(31,30,23,A(glow,46));
 }
 static void Frame(){
  Rim(Hex("06090b"),2.6f,outline);Rim(edge,.9f,outline);
  Line(bright,.65f,17,6,44,6,48,9,267,9,277,19);
  Line(A(edge,125),.6f,52,12,264,12,276,24,276,36,264,48,52,48);
  Line(edge,.8f,42,6,55,30,42,54);
  Line(A(bright,150),.46f,39,7,52,30,39,53);
  Line(A(bright,160),.6f,20,8,7,30,20,52);
  Rim(A(bright,190),.5f,56,39,61,33,261,33,266,39,261,45,61,45);
  Line(dark,.8f,59,44,262,44);
  for(int i=1;i<8;i++){
   float x=61+25*i;
   Line(A(dark,190),.64f,x,35,x,43);
   Line(bright,.56f,x+.5f,35,x+.5f,i%2==0?38:36.4f);
   if(i%2==0)Poly(edge,x-1.6f,33,x+1.6f,33,x,35);
  }
  Line(A(edge,180),.56f,60,31,263,31);
  Jewel(55,30,2.7f,glow);Jewel(277,30,3,edge);Jewel(4,30,2.65f,edge);
  Line(edge,.68f,267,17,272,24,269,30,272,36,267,43);
  Line(edge,.55f,149,51,158,47,167,51);
  Jewel(158,51,2.55f,edge);
 }
 static void Icon(bool on){
  // Local coordinates inside a 48 x 54 tile.
  var glass=on?glow:Tone("685b48","58677a");
  if(on)Orb(24,29,22,A(glow,143));
  using(var pen=new Pen(bright,1.35f))g.DrawEllipse(pen,20.2f,7,7.6f,7.8f);
  Line(dark,1.2f,23,13,25,13);
  Poly(dark,11,22,20,15,21,13,27,13,28,15,37,22,34,24,33,39,36,42,33,44,15,44,12,42,15,39,14,24);
  Grad(bright,edge,14,8,12,21,20,16,21,14,27,14,28,16,36,21);
  Poly(A(dark,128),24,14,27,15,36,21,27,21);
  Grad(A(glass,185),A(glass,65),23,16,15,23,33,23,31.5f,39,16.5f,39);
  if(on){
   Orb(24,31,10,glow);
   Poly(bright,24,37,20,34,20,31,23,28,24,24,28,31,28,34);
   Poly(Color.White,24,36,22,34,24,30,26,34);
  }else Line(edge,1.4f,22,36,26,36);
  Line(bright,1.15f,14,23,16,39,32,39,34,23);
  Line(edge,1.25f,17,23,18,39);Line(edge,1.25f,31,23,30,39);
  Line(bright,1.25f,12,22,36,22);Line(edge,1,12,24,36,24);
  Grad(edge,bright,40,3,12,43,16,40,32,40,36,43);
  Line(dark,1,14,44,34,44);
  Jewel(24,16,1.65f,glass);
 }
 static void Make(bool blue){
  ice=blue;dir=blue?"Moon":"Amber";dir+="/Interface/DWL/HUD";Directory.CreateDirectory(dir);
  edge=Tone("bc9052","87a9ce");bright=Tone("ffe5af","e5f8ff");dark=Tone("30211a","152537");glow=Tone("ff9128","5edfff");fill=Tone("995016","236eac");
  Layer("Background",284,60,Background);Layer("Frame",284,60,Frame);
  Layer("Lantern_ON",48,54,delegate{Icon(true);});Layer("Lantern_OFF",48,54,delegate{Icon(false);});
  Layer("FuelBar",200,8,delegate{
   Grad(bright,glow,0,3,0,0,200,0,200,3,0,3);Grad(glow,fill,3,5,0,3,200,3,200,8,0,8);
   Line(bright,.55f,0,1,200,1);
  });
  Layer("Warning",17,18,delegate{
   Poly(Hex("fa6740"),8.5f,1,16,9,8.5f,17,1,9);
   Rim(Hex("ffd2a5"),.84f,8.5f,1,16,9,8.5f,17,1,9);
   Line(dark,2,8.5f,5,8.5f,10);Line(dark,2,8.5f,11.5f,8.5f,13);
  });
  string ini="; DWL Custom HUD  /  "+(ice?"Moon":"Amber")+"\r\n; Coordinates in canvas units. RGB and opacity use 0 to 255.\r\n[Canvas]\r\nWidth=284\r\nHeight=60\r\nOpacity=255\r\n";
  string[] names={"Background","Frame","FuelBar","Lantern_ON","Lantern_OFF","Warning","Label","Percent"};
  int[,] rects={{0,0,284,60},{0,0,284,60},{61,35,200,8},{7,3,48,54},{7,3,48,54},{181,12,17,18},{60,13,119,17},{202,13,60,17}};
  for(int i=0;i<8;i++){
   var col=i<6?Color.White:(i==6?Tone("f6e7c7","e2eefb"):Tone("ffdb90","9febff"));
   ini+=String.Format("\r\n[{0}]\r\nX={1}\r\nY={2}\r\nWidth={3}\r\nHeight={4}\r\nRed={5}\r\nGreen={6}\r\nBlue={7}\r\nOpacity=255\r\n",names[i],rects[i,0],rects[i,1],rects[i,2],rects[i,3],col.R,col.G,col.B);
   if(i>=6)ini+="FontSize=15\r\n";
  }
  File.WriteAllText(dir+"/HUD.ini",ini);
 }
 static void Text(string msg,float x,float y,float size,Color c,bool right=false){
  using(var font=new Font("Malgun Gothic",size,FontStyle.Bold,GraphicsUnit.Pixel))
  using(var b=new SolidBrush(c))
  using(var format=new StringFormat()){format.Alignment=right?StringAlignment.Far:StringAlignment.Near;format.LineAlignment=StringAlignment.Center;g.DrawString(msg,font,b,x,y,format);}
 }
 static void Sample(int col,int row,int fuel,bool on){
  var state=g.Save();g.TranslateTransform(34+col*602,143+row*140);g.ScaleTransform(2,2);
  Action<string,int,int,int,int> image=(name,x,y,w,h)=>{
   using(var pic=Image.FromFile(dir+"/"+name+".png"))g.DrawImage(pic,new Rectangle(x,y,w,h),0,0,w*4,h*4,GraphicsUnit.Pixel);
  };
  image("Background",0,0,284,60);image("FuelBar",61,35,fuel*2,8);image("Frame",0,0,284,60);
  image(on?"Lantern_ON":"Lantern_OFF",7,3,48,54);
  if(fuel<30)image("Warning",181,12,17,18);
  Text(on?"랜턴 점등":"랜턴 소등",59,21,14,bright);
  Text(fuel+"%",263,21,14,Tone("ffdb90","9febff"),true);g.Restore(state);
 }
 static void Main(){
  using(var img=new Bitmap(1240,620))
  using(var v=Graphics.FromImage(img)){
   v.Clear(Hex("13191f"));v.TextRenderingHint=TextRenderingHint.AntiAliasGridFit;v.InterpolationMode=InterpolationMode.HighQualityBicubic;
   for(int col=0;col<2;col++){
    Make(col==1);g=v;
    Text(ice?"MOON    /    선택 스킨":"AMBER    /    기본 제공 스킨",54+col*602,111,19,bright);
    Sample(col,0,75,true);Sample(col,1,50,false);Sample(col,2,15,true);
   }
   Text("DWL   /   Custom HUD",50,44,30,Hex("f4ecdc"));Text("1.1.0    ·    스킨 미리보기",1184,44,19,Hex("bbc8d6"),true);
   Line(Hex("485461"),1,52,79,1188,79);
   Text("예시 렌더링    /    게임 내 글꼴과 해상도에 따라 표시가 달라질 수 있습니다.",50,581,16,Hex("9baebc"));
   img.Save("HUD_Preview.png",ImageFormat.Png);
  }
 }
}
