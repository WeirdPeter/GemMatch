#include "game.cpp"
#define CHECK(expr) do{if(!(expr))return __LINE__;}while(false)
int main(){
 init(2,20,1000,0);
 CHECK(!playMove(0,1)&&!playMove(7,8)&&!playMove(-1,0)&&!playMove(63,64));
 CHECK(playMove(11,12)==4&&info(0)==300&&info(1)==19);
 for(int k=0;k<4;k++)CHECK(frameInfo(k,1)==30*(k+1));
 CHECK(back()&&info(0)==0&&forwardStep()&&info(0)==300);
 CHECK(back()&&playMove(11,12)==4&&!forwardStep());
 int shapes[][9]={{19,26,27,28,35,-1},{0,1,8,9,-1},{0,1,2,8,10,16,17,18,-1},{0,8,16,17,18,-1},{0,1,2,9,17,-1}};
 int bonuses[]={0,20,80,40,40};
 for(int t=0;t<5;t++)for(int rotate=0;rotate<4;rotate++){
  for(int i=0;i<64;i++)game.s.board[i]=(i/8+i%8)%5;
  Mask expected=0;
  for(int& x:shapes[t]){
   if(x<0)break;
   game.s.board[x]=5;expected|=1ull<<x;x=8*(x%8)+7-x/8;
  }
  Match m=game.scan();CHECK(m.hits==expected&&m.bonus==bonuses[t]);
 }
 for(int seed=0;seed<100;seed++){
  init(seed,20,1000,0);
  int edges[][2]={{0,1},{7,15},{48,56},{62,63}};
  for(auto& pair:edges){
   playMove(pair[0],pair[1]);CHECK(!game.scan().hits&&suggestion()>=0);
   for(int i=0;i<64;i++)CHECK(unsigned(game.s.board[i])<6);
  }
 }
 init(186,20,1000,0);CHECK(playMove(13,14)&&frameInfo(0,1)==60);
 init(2,1,100,0);CHECK(playMove(11,12)&&!playMove(11,12));
 int rates[]={0,8,55};
 for(int r:rates){
  init(2,20,1000,1);difficulty(r);
  for(int i=0;i<125;i++){int p=suggestion();CHECK(p>=0&&playMove(p/64,p%64));}
  CHECK(info(0)>1000&&info(3)==100&&back()&&forwardStep());
 }
 return 0;
}
