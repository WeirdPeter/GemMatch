#define _WIN32_WINNT 0x0601
#define NOMINMAX
#define UNICODE
#define _UNICODE
#include <windows.h>
#include <windowsx.h>
#include <shlobj.h>
#include <gdiplus.h>
#include <cmath>
#include <string>
#include <vector>
#include <algorithm>
#include <cstdio>
extern "C" FILE* __cdecl _wfopen(const wchar_t*, const wchar_t*);
#include "game.cpp"
using namespace Gdiplus;
using S=std::wstring;
using std::min;
using std::max;
constexpr float pi=3.14159265f;
const DWORD white=0xffecf6ff,aqua=0xff74f4e1,gold=0xffffd979,soft=0xffacc9ee;
S num(int v){wchar_t b[32];wsprintf(b,L"%d",v);return b;}
HWND wnd;
Graphics* pen;
float scaleUI=1,dx=0,dy=0;
int mx=-1,my=-1;
DWORD now,boot,clockStart,wonAt;
enum Screen{Home,Settings,Odds,Play,Records,ExitAsk,Won,Rules};
Screen page=Home,previous=Home;
int steps=20,target=1000,level=1,field=0,filterMode=0,offset=0;
bool freePlay=false,first=true,editing=false,testing=false,stored=true;
S levels[]={L"低",L"中",L"高"},message;
int rates[]={0,8,55};
int selected=-1,down=-1,ox,oy,h1=-1,h2=-1;
bool dragging=false;
struct Action{int x,y,w,h,id;};
std::vector<Action> buttons;
struct Record{SYSTEMTIME date;int mode,points,turns,goal,status;};
std::vector<Record> rows;
S db;
bool active=false;
void loadScores(){
 wchar_t path[MAX_PATH];
 if(SHGetFolderPath(0,CSIDL_LOCAL_APPDATA,0,0,path)!=S_OK){stored=false;return;}
 db=S(path)+L"\\GemMatch";
 CreateDirectory(db.c_str(),NULL);db+=L"\\scores.dat";
 FILE* f=_wfopen(db.c_str(),L"rb");
 if(f){Record r;while(fread(&r,sizeof r,1,f)==1)if(r.status>=0&&r.status<=4)rows.push_back(r);fclose(f);}
}
bool success(){return !game.endless&&game.s.score>=game.goal;}
bool stopped(){return success()||(!game.endless&&!game.s.left);}
void save(int status=0){
 if(!active)return;
 Record& r=rows.back();r.points=game.s.score;r.turns=game.s.turns;
 r.status=success()?1:stopped()?2:status;
 if(testing||db.empty())return;
 FILE* f=_wfopen(db.c_str(),L"r+b");if(!f)f=_wfopen(db.c_str(),L"w+b");
 if(!f){stored=false;return;}
 stored=fseek(f,long((rows.size()-1)*sizeof r),SEEK_SET)==0&&fwrite(&r,sizeof r,1,f)==1;
 if(fclose(f))stored=false;
}
Bitmap* logos[2]; IStream* streams[2];
void logo(int k){
 auto res=FindResource(NULL,MAKEINTRESOURCE(101+k),RT_RCDATA);
 if(!res)return;
 DWORD len=SizeofResource(NULL,res);HGLOBAL buf=GlobalAlloc(GMEM_MOVEABLE,len);
 if(!buf)return;
 CopyMemory(GlobalLock(buf),LockResource(LoadResource(NULL,res)),len);GlobalUnlock(buf);
 if(CreateStreamOnHGlobal(buf,TRUE,&streams[k])!=S_OK){GlobalFree(buf);return;}
 Bitmap source(streams[k]);if(source.GetLastStatus()!=Ok)return;
 int w=k?152:320,h=k?152:86;
 logos[k]=new Bitmap(w,h);
 {Graphics gr(logos[k]);gr.SetInterpolationMode(InterpolationModeHighQualityBicubic);
 gr.DrawImage(&source,Rect(0,0,w,h),0,k?0:157,source.GetWidth(),k?source.GetHeight():186,UnitPixel);}
 for(int y=0;y<h;y++)for(int x=0;x<w;x++){
  Color c;logos[k]->GetPixel(x,y,&c);
  int alpha=k?max(0,int(c.GetR())-c.GetG()-5):max(0,235-int(c.GetR()));
  logos[k]->SetPixel(x,y,Color(alpha,k?94+y/2:120,k?236-y/2:194,255));
 }
}
void box(float x,float y,float w,float h,DWORD color,float r=13,DWORD edge=0){
 GraphicsPath p;float d=2*r;
 p.AddArc(x,y,d,d,180,90);p.AddArc(x+w-d,y,d,d,270,90);
 p.AddArc(x+w-d,y+h-d,d,d,0,90);p.AddArc(x,y+h-d,d,d,90,90);p.CloseFigure();
 SolidBrush b(color);pen->FillPath(&b,&p);if(edge){Pen e(edge,1.6f);pen->DrawPath(&e,&p);}
}
void label(S t,float x,float y,float size,DWORD col=white,bool bold=false){
 Font font(L"Microsoft YaHei UI",size,bold?FontStyleBold:FontStyleRegular,UnitPixel);
 StringFormat fmt;fmt.SetAlignment(StringAlignmentCenter);fmt.SetLineAlignment(StringAlignmentCenter);
 SolidBrush b(col);pen->DrawString(t.c_str(),-1,&font,PointF(x,y),&fmt,&b);
}
void button(int id,S t,int x,int y,int w,int h=46,bool hot=false,bool enabled=true){
 bool over=mx>=x&&mx<x+w&&my>=y&&my<y+h&&enabled;
 if(enabled)buttons.push_back({x,y,w,h,id});
 box(x,y,w,h,hot?0xff79ebeb:over?0xff304f79:0xff1c3559,12,over?white:0x554f91c8);
 label(t,x+w/2,y+h/2,18,!enabled?0xff657f9e:hot?0xff0b2140:white,true);
}
void paintGem(int v,float x,float y,float r){
 if(v<0||v>5||r<.5)return;
 DWORD colors[]={0xffff4777,0xff3be3ef,0xffffb328,0xffbd86ff,0xff64e877,0xff549eff};
 GraphicsPath p;
 if(v==1)p.AddEllipse(x-r,y-r,2*r,2*r);
 else{
  int n=v==3?8:v==4?6:v==2?3:4;PointF pts[8];
  for(int j=0;j<n;j++){
   float a=2*pi*j/n-pi/2+(v==5?pi/4:0);
   float rr=r*(v==3&&j%2?.41f:v==5?1.12f:v==2?1.14f:1.f);
   pts[j]=PointF(x+rr*cosf(a),y+rr*sinf(a)+(v==2?r*.16f:0));
  }
  p.AddPolygon(pts,n);
 }
 Color c(colors[v]);LinearGradientBrush brush(PointF(x,y-r),PointF(x+r*.25f,y+r),Color(255,255,255),c);
 Color cs[]={Color(255,255,255),c,Color(c.GetR()/2,c.GetG()/2,c.GetB()/2)};
 REAL at[]={0,.42f,1};brush.SetInterpolationColors(cs,at,3);
 pen->FillPath(&brush,&p);Pen e(colors[v],1.4f);pen->DrawPath(&e,&p);
}
// Pre-render the six regular pieces at the current display scale.
Bitmap* tiles[6]={};
void releaseTiles(){for(auto& t:tiles){delete t;t=nullptr;}}
void jewel(int v,float x,float y,float r){
 if(r!=17||v<0||v>=6){paintGem(v,x,y,r);return;}
 int side=int(44*scaleUI+.5f);
 if(!tiles[v]){
  auto saved=pen;
  tiles[v]=new Bitmap(side,side,PixelFormat32bppPARGB);
  Graphics g(tiles[v]);g.Clear(Color(0,0,0,0));g.SetSmoothingMode(SmoothingModeAntiAlias);
  pen=&g;paintGem(v,side*.5f,side*.5f,17*scaleUI);pen=saved;
 }
 auto state=pen->Save();pen->ResetTransform();
 pen->DrawImage(tiles[v],int(dx+x*scaleUI-side*.5f+.5f),int(dy+y*scaleUI-side*.5f+.5f),side,side);
 pen->Restore(state);
}
void title(float x,float y,float size){
 S name=L"宝石消消乐";
 for(int i=0;i<5;i++){
  float u=x+(i-2)*size*1.06f,z=y+abs(i-2)*size*.05f;
  label(name.substr(i,1),u,z+size*.08f,size,0xff16458c,true);
  label(name.substr(i,1),u,z,size,i<2?0xff82eaff:gold,true);
 }
}
int a,b,frames=0;
bool anim=false,rebound=false;int fromX,fromY;
Board original;
int X(int i){return 104+68*(i%8);}
int Y(int i){return 174+68*(i/8);}
int cell(int x,int y){return x<70||x>=614||y<140||y>=684?-1:(y-140)/68*8+(x-70)/68;}
void clearInput(){selected=down=h1=h2=-1;dragging=false;}
void startGame(){
 if(active)save(3);
 init(first?2:GetTickCount(),steps,target,freePlay);first=false;difficulty(rates[level]);
 clearInput();page=Play;message=L"拖动宝石，或依次点击相邻两格";
 Record r{};GetLocalTime(&r.date);r.mode=freePlay;r.goal=target;rows.push_back(r);active=true;save();
}
void swapTry(int i,int j){
 clearInput();
 if(!adjacent(i,j)){rebound=true;anim=true;frames=0;a=i;fromX=mx;fromY=my;clockStart=GetTickCount();message=L"只能交换上下左右相邻的宝石";return;}
 rebound=false;original=game.s.board;a=i;b=j;frames=playMove(i,j);clockStart=GetTickCount();anim=true;
 if(frames)save();
}
void finishMove(){
 anim=false;
 if(success()){page=Won;wonAt=now;}
 message=!frames?L"交换无效，未扣步数":stopped()?L"步数用尽，可撤销或开始新局":num(frames)+L" 轮共得 "+num(game.s.score-game.frames[0].score+game.frames[0].points)+L" 分";
}
void drawBoard(){
 int elapsed=now-clockStart,round=(elapsed-300)/1050,t=(elapsed-300)%1050;
 if(anim&&elapsed>=(frames?300+1050*frames:rebound?280:650))finishMove();
 bool swapping=anim&&(!frames||elapsed<300);
 Frame* f=anim&&!swapping?&game.frames[round]:nullptr;
 int points=swapping&&frames?game.frames[0].score-game.frames[0].points:f?f->score:game.s.score;
 for(int i=0;i<64;i++){
  bool mark=i==selected||i==h1||i==h2||(dragging&&i==cell(mx,my));
  bool hit=f&&t<550&&(f->match.hits&(1ull<<i));
  if(mark||hit)box(X(i)-31,Y(i)-31,62,62,mark?0xff395780:hit?0xff455575:0xff192b49,11,mark||hit?white:0);
 }
 auto state=pen->Save();pen->SetClip(Rect(70,140,544,544));
 if(swapping&&rebound){
  for(int i=0;i<64;i++)if(i!=a)jewel(game.s.board[i],X(i),Y(i),17);
  pen->Restore(state);state=pen->Save();
  float p=elapsed/280.f;jewel(game.s.board[a],fromX+(X(a)-fromX)*p,fromY+(Y(a)-fromY)*p,17);
 }else if(swapping){
  float p=min(1.f,elapsed/300.f);if(!frames&&elapsed>350)p=max(0.f,(650-elapsed)/300.f);
  for(int i=0;i<64;i++){
   int j=i==a?b:i==b?a:i;
   jewel(original[i],X(i)+(X(j)-X(i))*p,Y(i)+(Y(j)-Y(i))*p,17);
  }
 }else if(f&&t>=550){
  float p=(t-550)/500.f;
  for(int c=0;c<8;c++){
   int gap=0;
   for(int i=56+c;i>=0;i-=8){
    if(f->match.hits&(1ull<<i)){++gap;continue;}
    jewel(f->before[i],X(i),Y(i)+68*gap*p*p,17);
   }
   for(int r=0;r<gap;r++){int i=r*8+c;jewel(f->after[i],X(i),Y(i)-68*gap*(1-p*p),17);}
  }
 }else for(int i=0;i<64;i++){
  if(dragging&&down==i)continue;
  float r=17;
  if(f&&t>280&&(f->match.hits&(1ull<<i)))r*=1-(t-280)/270.f;
  jewel(f?f->before[i]:game.s.board[i],X(i),Y(i),r);
 }
 pen->Restore(state);
 box(656,131,270,562,0xdd10203e,19,0x554991b9);
 label(L"本局得分",791,170,17,soft);label(num(points),791,214,39,aqua,true);
 label(freePlay?L"已走 "+num(game.s.turns)+L" 步":L"目标 "+num(target)+L"   剩余 "+num(game.s.left)+L" 步",791,258,17);
 button(10,L"提示",676,300,230);
 button(11,L"撤销",676,357,110,46,false,game.past.n);button(12,L"重做",796,357,110,46,false,game.future.n);
 button(3,L"图形概率    "+levels[level],676,414,230);
 button(13,L"玩法说明",676,471,230);
 if(!freePlay)button(14,L"新局",676,528,230);
 button(15,freePlay?L"终止":L"返回菜单",676,585,230);
 S status=message;
 if(swapping&&!rebound)status=L"交换中";
 if(f){
  status=L"第 "+num(round+1)+L" 轮    消除 "+num(f->length)+L" 颗    +"+num(f->points);
  for(int i=0;i<min(3,f->match.count);i++){
   int m=f->match.groups[i].flags;status+=m&8?L"   大环":m&4?L"   T 形":m&2?L"   L 形":L"   小环";
  }
 }
 label(status,342,724,18,gold);
 if(dragging)jewel(game.s.board[down],mx,my,19);
}
void crystal(){
  float p=min(1.f,(now-boot)/1000.f);
  auto st=pen->Save();pen->TranslateTransform(480,157+6*sinf(now*.002f));pen->RotateTransform((p-1)*160);
  Pen orbit(0x6675e9fb,1.5f);pen->DrawEllipse(&orbit,-142,-39,284,78);
  jewel(1,0,0,0);jewel(0,-142,0,9);jewel(3,142,0,12);
  DWORD spinTime=now-boot;
  if(spinTime>1000)pen->RotateTransform(((spinTime-1000)%10000)*0.036f);
  PointF points[]={{0,-94},{61,-36},{62,29},{0,89},{-62,29},{-61,-36}};
  DWORD faces[]={0xff8dfaff,0xff2371bb,0xff9078fa,0xff499dec,0xff1863c7,0xff49ecfc};
  for(int i=0;i<6;i++){
   PointF tri[]={points[i],points[(i+1)%6],PointF(-15.f,5.f)};
   LinearGradientBrush fill(PointF(0,-90),PointF(0,90),Color(faces[i]),Color(0xff4039ad));
   pen->FillPolygon(&fill,tri,3);pen->DrawPolygon(&orbit,tri,3);
  }
  jewel(3,-15,5,10);pen->Restore(st);
}
void drawMenu(){
 if(logos[0])pen->DrawImage(logos[0],28,26,230,62);
 if(logos[1])pen->DrawImage(logos[1],806,598,112,112);
 if(page==Home){
  title(480,308,57);
  button(1,L"开始游戏",302,391,356,59,true);
  button(2,freePlay?L"模式选择     无尽":L"模式选择    "+num(steps)+L" 步 / "+num(target)+L" 分",302,465,356,53);
  button(3,L"图形概率       "+levels[level],302,532,356,53);
  button(4,L"历史战绩",302,599,356,53);
  if(!rows.empty())label(L"上局得分   "+num(rows.back().points),480,695,18,soft);
  return;
 }
 box(202,106,556,552,0xf0142849,26,0x886db5eb);
 if(page==Settings){
  label(L"模式选择",480,163,31,white,true);
  button(20,L"关卡模式",270,229,200,50,!freePlay);button(21,L"无尽模式",490,229,200,50,freePlay);
  if(!freePlay){
   label(L"可用步数",351,346,18);label(L"目标分数",351,415,18);
   button(22,num(steps),460,321,210,50,field==1);button(23,num(target),460,390,210,50,field==2);
   label(L"点击数值后输入数字，或使用 ↑ ↓ 调整",480,480,16,soft);
  }else label(L"不限制步数，点击终止即可结算",480,380,20,soft);
  button(24,L"保存设置",300,525,360,46,true);button(25,L"取消",300,586,360);
 }else if(page==Odds){
  label(L"图形概率",480,194,30,white,true);
  for(int i=0;i<3;i++)button(30+i,levels[i],308,278+80*i,344,58,level==i);
  label(L"Esc 返回",480,578,15,soft);
 }else if(page==Records){
  label(L"历史战绩",480,148,28,aqua,true);
  const wchar_t* types[]={L"全部",L"关卡",L"无尽"};
  for(int i=0;i<3;i++)button(40+i,types[i],249+i*158,187,146,40,filterMode==i);
  int count=0,top=0;long long total=0;
  const wchar_t* result[]={L"未完成",L"通关",L"步数用尽",L"重新开局",L"已结束"};
  for(auto it=rows.rbegin();it!=rows.rend();++it){
   auto& r=*it;if(filterMode&&r.mode!=filterMode-1)continue;
   top=max(top,r.points);total+=r.points;int i=count++-offset;
   if(i<0||i>=6)continue;
   auto& d=r.date;wchar_t date[64];wsprintf(date,L"%04d/%02d/%02d %02d:%02d",d.wYear,d.wMonth,d.wDay,d.wHour,d.wMinute);
   label(date,311,310+i*40,14,soft);
   label(S(r.mode?L"无尽 ":L"关卡 ")+result[r.status],444,310+i*40,15);
   label(num(r.turns)+L"步",557,310+i*40,15);label(num(r.points)+L"分",662,310+i*40,16,gold,true);
  }
  label(count?L"共 "+num(count)+L" 局     最高 "+num(top)+L" 分     平均 "+num(int(total/count))+L" 分":L"暂无战绩",480,263,17,soft);
  button(43,L"上一页",252,562,142,45,false,offset>0);button(44,L"下一页",566,562,142,45,false,count>offset+6);
  button(45,L"返回",409,562,142,45,true);
  if(!stored)label(L"本地记录写入失败",480,632,15,gold);
 }else if(page==ExitAsk){
  label(L"结束本局？",480,228,32,white,true);label(num(game.s.score)+L" 分   ·   "+num(game.s.turns)+L" 步",480,325,24,aqua);
  button(50,L"确认结束并返回主菜单",300,415,360,54,true);button(51,L"继续游戏",300,486,360,54);
 }else if(page==Won){
  float t=min(1.f,(now-wonAt)/1800.f);
  for(int i=0;i<54&&t<1;i++)jewel(i%6,480+420*sinf(i*2.4f)*t,274+350*cosf(i*2.4f)*t+260*t*t,9*(1-t));
  jewel(2,480,204,35+12*sinf(t*pi));label(L"恭喜通关",480,300,44,gold,true);
  label(num(game.s.score)+L" 分",480,372,30,aqua,true);label(L"目标 "+num(target)+L" 分   ·   用了 "+num(game.s.turns)+L" 步",480,421,18);
  button(52,L"再玩一局",300,475,360,54,true);button(50,L"返回主菜单",300,544,360,54);
 }else{
  label(L"玩法说明",480,175,29,white,true);
  const wchar_t* lines[]={L"拖动或点选相邻两格，横竖三连即可消除",L"每颗得 10 分 × 轮次，无效交换不扣步",L"2×2 小环 +20，3×3 异色中心大环 +80",L"L 形、T 形各 +40，同一区域取最高奖励",L"撤销和重做最多保存 100 步",L"改变概率会影响下一步的补位"};
  for(int i=0;i<6;i++)label(lines[i],480,251+i*47,18,soft);
  button(51,L"继续游戏",300,555,360,50,true);
 }
}
int oldSteps,oldTarget;bool oldMode;
void action(int id){
 clearInput();
 switch(id){
 case 1:case 14:case 52:startGame();break;
 case 2:oldSteps=steps;oldTarget=target;oldMode=freePlay;field=0;page=Settings;break;
 case 3:previous=page;page=Odds;break;
 case 4:page=Records;offset=filterMode=0;break;
 case 10:if(!stopped()){int p=suggestion();h1=p/64;h2=p%64;message=L"交换两个白框中的宝石";}break;
 case 11:case 12:if(id==11?back():forwardStep()){
  save();message=id==11?L"已撤销":L"已重做";if(success()){page=Won;wonAt=now;}
 }break;
 case 13:page=Rules;break;
 case 15:page=ExitAsk;break;
 case 20:case 21:freePlay=id==21;field=0;break;
 case 22:case 23:field=id-21;editing=false;break;
 case 25:steps=oldSteps;target=oldTarget;freePlay=oldMode;page=Home;break;
 case 24:steps=max(1,steps);target=max(1,target);page=Home;break;
 case 30:case 31:case 32:level=id-30;difficulty(rates[level]);page=previous;break;
 case 40:case 41:case 42:filterMode=id-40;offset=0;break;
 case 43:offset-=6;break;case 44:offset+=6;break;
 case 45:page=Home;break;
 case 50:save(4);active=false;page=Home;break;
 case 51:page=Play;break;
 }
 buttons.clear();
}
void keyboard(int key){
 if(anim||down>=0)return;
 if(key==VK_ESCAPE){
  if(page==Settings)action(25);else if(page==Odds)page=previous;
  else if(page==Play)action(15);else if(page==ExitAsk||page==Rules)action(51);
  else if(page==Records)action(45);else if(page==Won)action(50);
 }else if(page==Settings&&!freePlay&&field){
  int& v=field==1?steps:target;int cap=field==1?9999:99999999;
  if(key>=VK_NUMPAD0&&key<=VK_NUMPAD9)key+=48-VK_NUMPAD0;
  if(key>=48&&key<=57){v=min(cap,(editing?v*10:0)+key-48);editing=true;}
  if(key==VK_BACK){v/=10;editing=true;}
  if(key==VK_UP)v=min(cap,v+1);
  if(key==VK_DOWN)v=max(1,v-1);
  if(key==VK_RETURN)action(24);
 }
}
// Keep both pixel buffers until the client size changes.
std::vector<BYTE> pixels,base;
int width=0,height=0,cache=-1;
bool dirty=true,lastHome=false;
std::vector<Action> menuButtons;
void setup(Graphics& gr){
 pen=&gr;gr.SetSmoothingMode(SmoothingModeAntiAlias);gr.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
}
void render(int w,int h){
 if(w!=width||h!=height){
  width=w;height=h;pixels.resize(w*h*4);base.resize(pixels.size());releaseTiles();dirty=true;
  scaleUI=min(w/960.f,h/760.f);dx=(w-960*scaleUI)/2;dy=(h-760*scaleUI)/2;
 }
 int key=page==Home?0:page==Play?(freePlay?1:2):3;
 buttons.clear();
 if(dirty||cache!=key){
  lastHome=false;
  Bitmap background(w,h,w*4,PixelFormat32bppPARGB,base.data());
  Graphics gr(&background);setup(gr);
 LinearGradientBrush bg(Point(0,0),Point(w,h),Color(0xff08152e),Color(0xff241847));gr.FillRectangle(&bg,0,0,w,h);

 gr.TranslateTransform(dx,dy);gr.ScaleTransform(scaleUI,scaleUI);
 for(int i=0;i<160;i++){
  float p=1+max(0.f,1-(now-boot)/1300.f);
  SolidBrush dot(Color(60+i%125,146,203,255));float r=i%3*.6f+1;
  gr.FillEllipse(&dot,480+(i*167%1223-610)*p,380+(i*197%827-410)*p,r,r);
 }

  if(page==Home){drawMenu();menuButtons=buttons;}
  if(page==Play){
 title(234,70,43);label(freePlay?L"无尽模式":L"关卡模式",538,77,20,aqua,true);
 box(61,131,562,562,0xd9061228,20,0x664991b9);

   for(int i=0;i<64;i++)box(X(i)-31,Y(i)-31,62,62,0xff192b49,11);
  }
  cache=key;dirty=page==Home&&now-boot<1300;
 }
 if(page==Home&&!dirty&&cache==0&&lastHome){
  int x0=int(dx+320*scaleUI),x1=int(dx+640*scaleUI);
  for(int y=int(dy+32*scaleUI);y<int(dy+269*scaleUI);y++){
   size_t index=(y*w+x0)*4;
   memcpy(pixels.data()+index,base.data()+index,(x1-x0)*4);
  }
 }else memcpy(pixels.data(),base.data(),pixels.size());
 lastHome=page==Home&&!dirty;
 Bitmap surface(w,h,w*4,PixelFormat32bppPARGB,pixels.data());
 Graphics gr(&surface);setup(gr);gr.TranslateTransform(dx,dy);gr.ScaleTransform(scaleUI,scaleUI);
 if(page==Home){buttons=menuButtons;crystal();}
 else if(page==Play)drawBoard();else drawMenu();
}
void draw(Graphics& gr,int w,int h){
 render(w,h);Bitmap surface(w,h,w*4,PixelFormat32bppPARGB,pixels.data());gr.DrawImage(&surface,0,0,w,h);
}
int hovered(int x,int y){
 for(const auto& btn:buttons)if(x>=btn.x&&x<btn.x+btn.w&&y>=btn.y&&y<btn.y+btn.h)return btn.id;
 return -1;
}
void release(){
 if(down<0)return;
 int i=down,j=cell(mx,my);down=-1;ReleaseCapture();
 if(dragging){dragging=false;swapTry(i,j);return;}
 if(selected==i){clearInput();return;}
 if(adjacent(selected,i))swapTry(selected,i);
 else{selected=i;h1=h2=-1;message=L"请选择相邻的一格";}
}
LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){
 if(m==WM_MOUSEMOVE||m==WM_LBUTTONDOWN||m==WM_LBUTTONUP){
  int oldHover=hovered(mx,my);
  mx=int((GET_X_LPARAM(l)-dx)/scaleUI);my=int((GET_Y_LPARAM(l)-dy)/scaleUI);
  if(anim)return 0;
  if(m==WM_MOUSEMOVE&&down<0&&oldHover==hovered(mx,my))return 0;
  if(page==Home)dirty=true;
  if(m==WM_LBUTTONDOWN){
   for(auto btn:buttons)if(mx>=btn.x&&mx<btn.x+btn.w&&my>=btn.y&&my<btn.y+btn.h){action(btn.id);InvalidateRect(h,0,0);return 0;}
   if(page==Play&&!stopped()&&(down=cell(mx,my))>=0){ox=mx;oy=my;SetCapture(h);}
  }else if(m==WM_MOUSEMOVE&&down>=0&&abs(mx-ox)+abs(my-oy)>5)dragging=true;
  else if(m==WM_LBUTTONUP)release();
  InvalidateRect(h,NULL,FALSE);return 0;
 }
 switch(m){
 case WM_CAPTURECHANGED:if(down>=0)clearInput();return 0;
 case WM_KEYDOWN:keyboard(int(w));InvalidateRect(h,0,FALSE);return 0;
 case WM_GETMINMAXINFO:((MINMAXINFO*)l)->ptMinTrackSize={640,540};return 0;
 case WM_ERASEBKGND:return 1;
 case WM_TIMER:{
  if(IsIconic(h))return 0;
  now=GetTickCount();
  if(page==Home&&!dirty&&cache==0){
   RECT part={LONG(dx+320*scaleUI),LONG(dy+32*scaleUI),LONG(dx+640*scaleUI),LONG(dy+269*scaleUI)};
   InvalidateRect(h,&part,FALSE);
  }else if(anim||page==Home||(page==Won&&now-wonAt<2050))InvalidateRect(h,NULL,FALSE);
  return 0;
 }
 case WM_PAINT:{
  PAINTSTRUCT ps;HDC dc=BeginPaint(h,&ps);RECT r;GetClientRect(h,&r);
  if(r.right&&r.bottom){
   now=GetTickCount();render(r.right,r.bottom);
   BITMAPINFO bi{};auto& hdr=bi.bmiHeader;hdr.biSize=sizeof hdr;hdr.biWidth=width;hdr.biHeight=-height;
   hdr.biPlanes=1;hdr.biBitCount=32;hdr.biCompression=BI_RGB;
   SetDIBitsToDevice(dc,0,0,width,height,0,0,0,height,pixels.data(),&bi,DIB_RGB_COLORS);
  }
  EndPaint(h,&ps);return 0;
 }
 case WM_DESTROY:save();PostQuitMessage(0);return 0;
 }
 return DefWindowProc(h,m,w,l);
}
#ifdef SELFTEST
int verify(){
 testing=true;
 CLSID png={0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0,0,0xf8,0x1e,0xf3,0x2e}};
 auto snap=[&](const wchar_t* path){
  Bitmap b(960,760);{Graphics g(&b);draw(g,960,760);}b.Save(path,&png,NULL);
 };
 now=boot+2000;snap(L"home-native.png");
 action(1);action(10);snap(L"board-native.png");
 if(h1!=11||h2!=12)return 1;
 swapTry(0,1);now=clockStart+700;snap(L"invalid.png");
 if(game.s.left!=20)return 2;
 swapTry(11,12);now=clockStart+1000;snap(L"fall.png");now=clockStart+5000;snap(L"after.png");
 if(game.s.score!=300||anim)return 3;
 action(11);if(game.s.score)return 4;action(12);if(game.s.score!=300)return 5;
 action(15);action(50);action(2);action(23);keyboard('1');action(24);action(1);
 int pair=suggestion();swapTry(pair/64,pair%64);now=clockStart+150000;snap(L"end.png");
 if(page!=Won)return 6;
 now+=800;snap(L"won.png");action(50);action(2);action(21);action(24);action(1);
 action(3);action(32);
 if(!game.endless||game.rate!=55)return 7;
 action(15);action(50);action(4);snap(L"records.png");
 return rows.size()==3?0:8;
}
#endif
int WINAPI WinMain(HINSTANCE inst,HINSTANCE,LPSTR,int cmd){
 auto dpi=(BOOL(WINAPI*)())GetProcAddress(GetModuleHandle(L"user32.dll"),"SetProcessDPIAware");if(dpi)dpi();GdiplusStartupInput opt;ULONG_PTR token;
 if(GdiplusStartup(&token,&opt,NULL)!=Ok)return 1;
 logo(0);logo(1);boot=GetTickCount();int result=0;
#ifdef SELFTEST
 result=verify();
#else
 loadScores();
 WNDCLASS cls{};cls.lpfnWndProc=proc;cls.hInstance=inst;cls.hCursor=LoadCursor(0,IDC_ARROW);
 cls.lpszClassName=L"GemMatchNative";cls.hIcon=LoadIcon(NULL,IDI_APPLICATION);
 RegisterClass(&cls);
 RECT work;SystemParametersInfo(SPI_GETWORKAREA,0,&work,0);
 int w=min(1110,int(work.right-work.left-32)),h=min(920,int(work.bottom-work.top-24));
 wnd=CreateWindow(cls.lpszClassName,L"宝石消消乐",WS_OVERLAPPEDWINDOW,(work.left+work.right-w)/2,(work.top+work.bottom-h)/2,w,h,0,0,inst,0);
 if(!wnd)return 2;
 ShowWindow(wnd,cmd);SetTimer(wnd,1,15,NULL);MSG msg;
 while(GetMessage(&msg,NULL,0,0)>0){TranslateMessage(&msg);DispatchMessage(&msg);}
#endif
 releaseTiles();
 for(int i=0;i<2;i++){delete logos[i];if(streams[i])streams[i]->Release();}
 GdiplusShutdown(token);return result;
}




