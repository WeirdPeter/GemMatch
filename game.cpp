// C++17 游戏核心。固定容量容器让原生测试与浏览器使用同一份实现。
#ifdef __wasm__
extern "C" void* memcpy(void* p,const void* q,unsigned n){
 for(unsigned i=0;i<n;i++) ((volatile char*)p)[i]=((const char*)q)[i];
 return p;
}
extern "C" void* memset(void* p,int v,unsigned n){
 for(unsigned i=0;i<n;i++) ((volatile char*)p)[i]=char(v);
 return p;
}
#endif
using Mask=unsigned long long;
constexpr int N=8, Size=64;
int absval(int n){return n<0?-n:n;}
bool adjacent(int i,int j){
 return unsigned(i)<64 && unsigned(j)<64 && absval(i/8-j/8)+absval(i%8-j%8)==1;
}
struct Board{
 int cells[8][8];
 int& operator[](int i){return cells[i/8][i%8];}
 void swap(int i,int j){int t=(*this)[i];(*this)[i]=(*this)[j];(*this)[j]=t;}
};
struct Event{int a,b,round,count,points;};
struct State{
 Board board;
 unsigned seed;
 int score,left,turns,events;
 Event log[200];
 int draw(){seed=seed*1664525u+1013904223u;return seed%6;}
};
struct Stack{
 State data[100];
 int first,n;
 void push(const State& x){
  if(n==100){first=(first+1)%100;--n;}
  data[(first+n++)%100]=x;
 }
};
struct Group{int flags,bonus;};
struct Match{
 Mask hits;
 Group groups[16];
 int count,bonus;
};
struct Frame{
 Board before,after;
 Match match;
 int q[64],length,points,score;
};
struct Game{
 State s;
 Stack past,future;
 Frame frames[100];
 int rate,goal;
 bool endless;
 bool restore(Stack& from,Stack& to){
  if(!from.n)return false;
  to.push(s);s=from.data[(from.first+--from.n)%100];return true;
 }
 // 64 位集合表示格号。横纵三格窗口取并集，交点只计一次。
 Mask lines(){
  Mask hits=0;
  auto& b=s.board;
  for(int i=0;i<64;i++){
   if(i%8<6&&b[i]==b[i+1]&&b[i]==b[i+2])hits|=7ull<<i;
   if(i<48&&b[i]==b[i+8]&&b[i]==b[i+16])hits|=0x10101ull<<i;
  }
  return hits;
 }
 // 每个连通分量独立识别旋转模板，奖励取最高值。
 Match scan(){
  Match result{}; result.hits=lines();
  auto& b=s.board;
  Mask seen=0;
  const int delta[]={-8,8,-1,1};
  for(int i=0;i<64;i++){
   if(seen&(1ull<<i))continue;
   int q[64]={i},n=1;
   Mask region=1ull<<i;
   for(int h=0;h<n;h++)for(int d:delta){
    int j=q[h]+d;
    if(adjacent(q[h],j)&&b[j]==b[i]&&!(region&(1ull<<j))){
     region|=1ull<<j;q[n++]=j;
    }
   }
   seen|=region;
   if(n<4)continue;
   int flags=0;
   for(int k=0;k<n;k++){
    int a=q[k];
    auto at=[&](int y,int x)->Mask{
     int r=a/8+y,c=a%8+x;
     if(unsigned(r)>=8||unsigned(c)>=8)return 0;
     return region&(1ull<<(8*r+c));
    };
    auto check=[&](int flag,auto... cells){
     if((... && bool(cells))){
      flags|=flag;result.hits|=(... | cells);
     }
    };
    check(1,at(0,0),at(0,1),at(1,0),at(1,1));
    if(!at(1,1))check(8,at(0,0),at(0,1),at(0,2),at(1,0),at(1,2),at(2,0),at(2,1),at(2,2));
    for(int d:delta){
     int y=d/8,x=d%8;
     if(!at(y,x)||!at(2*y,2*x)||!at(-x,y))continue;
     Mask arm=at(0,0)|at(y,x)|at(2*y,2*x)|at(-x,y);
     check(2,arm,at(-2*x,2*y));
     check(4,arm,at(x,-y));
    }
   }
   if(flags){
    int bonus=(flags&8)?80:(flags&6)?40:20;
    result.groups[result.count++]={flags,bonus};result.bonus+=bonus;
   }
  }
  return result;
 }
 int hint(){
  for(int a=0;a<64;a++)for(int d=1;d<=8;d+=7){
   int b=a+d;if(!adjacent(a,b))continue;
   s.board.swap(a,b);bool ok=scan().hits;s.board.swap(a,b);
   if(ok)return a*64+b;
  }
  return -1;
 }
 void reset(){
  auto& b=s.board.cells;
  do{
   for(int r=0;r<8;r++)for(int c=0;c<8;c++){
    int x;
    do{x=s.draw();}while((c>=2&&b[r][c-1]==x&&b[r][c-2]==x)||(r>=2&&b[r-1][c]==x&&b[r-2][c]==x));
    b[r][c]=x;
   }
  }while(scan().hits||hint()<0);
 }
 // 列底写指针压缩，概率调整只允许修改本轮生成的格子。
 void fall(){
  int fresh[64],n=0;
  Board& b=s.board;
  for(int c=0;c<8;c++){
   int w=56+c;
   for(int r=w;r>=0;r-=8)if(b[r]>=0){b[w]=b[r];w-=8;}
   while(w>=0){fresh[n++]=w;b[w]=s.draw();w-=8;}
  }
  if(int((s.seed>>16)%100)>=rate||scan().count)return;
  bool matched=lines();int pos=-1,value=0;
  for(int i=0;i<n&&i<5;i++){
   int a=fresh[i],orig=b[a];
   for(int k=1;k<6;k++){
    b[a]=(orig+k)%6;
    Match t=scan();if(t.count)return;
    if(!matched&&pos<0&&t.hits){pos=a;value=b[a];}
   }
   b[a]=orig;
  }
  if(pos>=0)b[pos]=value;
 }
 int move(int a,int b){
  if(!adjacent(a,b)||(!endless&&(!s.left||s.score>=goal)))return 0;
  State old=s;
  s.board.swap(a,b);
  Match m=scan();
  if(!m.hits){s.board.swap(a,b);return 0;}
  past.push(old);future.n=0;s.turns++;if(!endless)--s.left;
  int k=0;
  while(m.hits&&k<100){
   Frame& f=frames[k++];
   f.before=s.board;f.match=m;f.length=0;
   for(int i=0;i<64;i++)if(m.hits&(1ull<<i))f.q[f.length++]=i;
   f.points=k*f.length*10+m.bonus;f.score=s.score+=f.points;
   s.log[s.events++%200]={a,b,k,f.length,f.points};
   for(int h=0;h<f.length;h++)s.board[f.q[h]]=-1;
   fall();f.after=s.board;m=scan();
  }
  if(m.hits||hint()<0)reset();
  return k;
 }
};
static Game game;
extern "C" {
#ifdef __wasm__
__attribute__((export_name("init")))
#endif
void init(unsigned seed,int steps,int goal,int freeMode){
 game.s=State{};game.s.seed=seed;game.s.left=steps;game.goal=goal;game.endless=freeMode;
 game.rate=8;game.past.n=game.future.n=0;game.reset();
}
#ifdef __wasm__
__attribute__((export_name("difficulty")))
#endif
void difficulty(int r){game.rate=r;}
#ifdef __wasm__
__attribute__((export_name("playMove")))
#endif
int playMove(int a,int b){return game.move(a,b);}
#ifdef __wasm__
__attribute__((export_name("suggestion")))
#endif
int suggestion(){return game.hint();}
#ifdef __wasm__
__attribute__((export_name("back")))
#endif
int back(){return game.restore(game.past,game.future);}
#ifdef __wasm__
__attribute__((export_name("forwardStep")))
#endif
int forwardStep(){return game.restore(game.future,game.past);}
#ifdef __wasm__
__attribute__((export_name("info")))
#endif
int info(int key){
 int data[]={game.s.score,game.s.left,game.s.turns,game.past.n,game.future.n};
 return data[key];
}
#ifdef __wasm__
__attribute__((export_name("boardData")))
#endif
int* boardData(){return &game.s.board[0];}
#ifdef __wasm__
__attribute__((export_name("frameData")))
#endif
int* frameData(int k,int part){
 Frame& f=game.frames[k];
 return part==0?&f.before[0]:part==1?&f.after[0]:f.q;
}
#ifdef __wasm__
__attribute__((export_name("frameInfo")))
#endif
int frameInfo(int k,int key){
 Frame& f=game.frames[k];
 int data[]={f.length,f.points,f.score,f.match.count,f.match.bonus};
 if(key<5)return data[key];
 Group& group=f.match.groups[(key-5)/2];
 return (key-5)%2?group.bonus:group.flags;
}
}

