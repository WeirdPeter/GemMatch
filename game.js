class Game {
 constructor(seed=42,config={}){
  this.free=!!config.free;this.goal=this.free?Infinity:(config.goal??1000)
  this.rate=8;this.turns=0
  this.seed=seed;this.history=[];this.future=[];this.score=0;this.left=this.free?Infinity:(config.steps??20);this.log=[];this.resetBoard()
 }
 draw(){this.seed=(Math.imul(this.seed,1664525)+1013904223)>>>0;return this.seed%6}
 resetBoard(){
 do{
 this.b=Array.from({length:8},()=>Array(8))
 for(let r=0;r<8;r++)for(let c=0;c<8;c++){
 let x; do{x=this.draw()}while((c>=2&&this.b[r][c-1]==x&&this.b[r][c-2]==x)||(r>=2&&this.b[r-1][c]==x&&this.b[r-2][c]==x))
 this.b[r][c]=x
 }
 }while(this.scan().length||!this.hint())
 }
 get(i){return this.b[i>>3][i%8]}
 put(i,x){this.b[i>>3][i%8]=x}
 swap(i,j){let x=this.get(i);this.put(i,this.get(j));this.put(j,x)}
 // 每个三格窗口只读棋盘，交点由 Set 去重
 // 四邻接 BFS，按连通分量检查旋转后的模板。每个分量只奖最高一级。
 special(){
 const seen=new Set(),groups=[]
 for(let i=0;i<64;i++){
 if(seen.has(i)||this.get(i)==null)continue
 let cells=[i];seen.add(i)
 for(let h=0;h<cells.length;h++){
 let a=cells[h]
 for(let j of [a-8,a+8,a-1,a+1]){
 if(j<0||j>=64||seen.has(j)||Math.abs(j%8-a%8)>1||this.get(j)!==this.get(i))continue
 seen.add(j);cells.push(j)
 }
 }
 if(cells.length<4)continue
 const region=new Set(cells),hits=new Set(),names=new Set()
 let bonus=0
 for(let a of cells){
 const has=(r,c)=>r>=0&&r<8&&c>=0&&c<8&&region.has(r*8+c)
 const r=a>>3,c=a%8
 function check(name,value,offsets){
 if(!offsets.every(([y,x])=>has(r+y,c+x)))return
 names.add(name);bonus=Math.max(value,bonus)
 for(let [y,x] of offsets)hits.add(a+8*y+x)
 }
 check('小环',20,[[0,0],[0,1],[1,0],[1,1]])
 if(!has(r+1,c+1))check('大环',80,[[0,0],[0,1],[0,2],[1,0],[1,2],[2,0],[2,1],[2,2]])
 for(let [y,x] of [[1,0],[0,1],[-1,0],[0,-1]]){
 let arm=[[0,0],[y,x],[2*y,2*x],[-x,y]]
 check('L 形',40,[...arm,[-2*x,2*y]])
 check('T 形',40,[...arm,[x,-y]])
 }
 }
 if(bonus)groups.push({name:names.has('大环')?'大环':[...names].join(' / '),bonus,hits:[...hits]})
 }
 return groups
 }
 scan(groups=this.special()){
 let s=new Set()
 for(let i=0;i<64;i++)for(let d of [1,8]){
 if(d==1?i%8>5:i>=48)continue
 if(this.get(i)==this.get(i+d)&&this.get(i)==this.get(i+2*d))s.add(i).add(i+d).add(i+2*d)
 }
 for(let group of groups)for(let a of group.hits)s.add(a)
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
 const fresh=[]
 for(let c=0;c<8;c++){
 let w=7
 for(let r=7;r>=0;r--)if(this.b[r][c]!=null)this.b[w--][c]=this.b[r][c]
 while(w>=0){
  fresh.push(w*8+c)
  this.b[w--][c]=this.draw()
 }
 }
 // 按概率档位选取部分补位轮次尝试用一颗新宝石补全图形。复用种子，保证撤销后可复现。
 if((this.seed>>>16)%100>=this.rate||this.special().length)return
 // 优先补全特殊图形；若没有可行方案，采用第一组直线匹配。
 const matched=this.scan().length
 let line=null
 for(const a of fresh.slice(0,5)){
  const original=this.get(a)
  for(let k=1;k<6;k++){
   this.put(a,(original+k)%6)
   if(this.special().length)return
   if(!matched&&!line&&this.scan([]).length)line=[a,this.get(a)]
  }
  this.put(a,original)
 }
 if(line)this.put(...line)
 }
 snapshot(){
  return {turns:this.turns,b:this.b.map(row=>row.slice()),score:this.score,left:this.left,seed:this.seed,log:this.log.slice()}
 }
 // 撤销和重做沿相反方向转移快照，避免重新计算补位。
 restore(from,to){
  if(!from.length)return false
  to.push(this.snapshot())
  Object.assign(this,from.pop())
  return true
 }
 undo(){return this.restore(this.history,this.future)}
 redo(){return this.restore(this.future,this.history)}
 move(i,j){
 if(!this.left||this.score>=this.goal||![i,j].every(x=>Number.isInteger(x)&&x>=0&&x<64)||Math.abs((i>>3)-(j>>3))+Math.abs(i%8-j%8)!=1)return []
 let old=this.snapshot()
 this.swap(i,j)
 let groups=this.special(),q=this.scan(groups)
 if(!q.length){this.swap(i,j);return []}
 this.future.length=0;this.history.push(old);this.turns++
 if(!this.free)this.left--
 if(this.history.length>100)this.history.shift()
 let frames=[]
 while(q.length){
 let k=frames.length+1,bonus=groups.reduce((s,x)=>s+x.bonus,0),points=k*q.length*10+bonus
 this.score+=points
 frames.push({board:this.b.flat(),q,points,groups,bonus,score:this.score})
 this.log.push([i,j,k,q.length,points]);if(this.log.length>200)this.log.shift()
 // 队首下标向后推进，清空整批后才允许下落
 for(let h=0;h<q.length;h++)this.put(q[h],null)
 this.fall();frames[frames.length-1].after=this.b.flat();groups=this.special();q=this.scan(groups)
 if(k==100&&q.length){this.resetBoard();break}
 }
 if(!this.hint())this.resetBoard()
 return frames
 }
}
if(typeof module!='undefined')module.exports=Game



