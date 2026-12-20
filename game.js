class Game {
 constructor(seed=42){
  this.seed=seed;this.history=[];this.score=0;this.left=20;this.log=[];this.resetBoard()
 }
 draw(){this.seed=(Math.imul(this.seed,1664525)+1013904223)>>>0;return this.seed%6}
 resetBoard(){
 do{
 this.b=Array.from({length:8},()=>Array(8))
 for(let r=0;r<8;r++)for(let c=0;c<8;c++){
 let x; do{x=this.draw()}while((c>=2&&this.b[r][c-1]==x&&this.b[r][c-2]==x)||(r>=2&&this.b[r-1][c]==x&&this.b[r-2][c]==x))
 this.b[r][c]=x
 }
 }while(!this.hint())
 }
 get(i){return this.b[i>>3][i%8]}
 put(i,x){this.b[i>>3][i%8]=x}
 swap(i,j){let x=this.get(i);this.put(i,this.get(j));this.put(j,x)}
 // 每个三格窗口只读棋盘，交点由 Set 去重
 scan(){
 let s=new Set()
 for(let i=0;i<64;i++)for(let d of [1,8]){
 if(d==1?i%8>5:i>=48)continue
 if(this.get(i)==this.get(i+d)&&this.get(i)==this.get(i+2*d))s.add(i).add(i+d).add(i+2*d)
 }
 return [...s]
 }
 hint(){
 for(let i=0;i<64;i++)for(let j of [i+1,i+8]){
 if(j>=64||j==i+1&&j%8==0)continue
 this.swap(i,j);let ok=this.scan().length;this.swap(i,j)
 if(ok)return [i,j]
 }
 }
 fall(){
 for(let c=0;c<8;c++){
 let w=7
 for(let r=7;r>=0;r--)if(this.b[r][c]!=null)this.b[w--][c]=this.b[r][c]
 while(w>=0)this.b[w--][c]=this.draw()
 }
 }
 undo(){if(this.history.length)Object.assign(this,this.history.pop())}
 move(i,j){
 if(!this.left||this.score>=1000||![i,j].every(x=>Number.isInteger(x)&&x>=0&&x<64)||Math.abs((i>>3)-(j>>3))+Math.abs(i%8-j%8)!=1)return []
 let old={b:structuredClone(this.b),score:this.score,left:this.left,seed:this.seed,log:this.log.slice()}
 this.swap(i,j)
 let q=this.scan()
 if(!q.length){this.swap(i,j);return []}
 this.history.push(old);this.left--
 let frames=[]
 while(q.length){
 let k=frames.length+1,points=k*q.length*10
 this.score+=points
 frames.push({board:this.b.flat(),q,points,score:this.score})
 this.log.push([i,j,k,q.length,points])
 // 队首下标向后推进，清空整批后才允许下落
 for(let h=0;h<q.length;h++)this.put(q[h],null)
 this.fall();q=this.scan()
 if(k==100&&q.length){this.resetBoard();break}
 }
 if(!this.hint())this.resetBoard()
 return frames
 }
}
if(typeof module!='undefined')module.exports=Game
