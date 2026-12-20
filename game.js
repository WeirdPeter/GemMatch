// 浏览器适配层：只传递输入、读取 C++ 快照和动画帧。
const engineModule=new WebAssembly.Module(typeof window==='undefined'
 ?require('fs').readFileSync(__dirname+'/game.wasm')
 :Uint8Array.from(atob('WASM_DATA'),c=>c.charCodeAt(0)))
class Game{
 constructor(seed=42,config={}){
  this.api=new WebAssembly.Instance(engineModule).exports
  this.free=!!config.free
  this.goal=this.free?Infinity:(config.goal??1000)
  this.api.init(seed,config.steps??20,this.goal,+this.free)
 }
 set rate(value){this.api.difficulty(value)}
 get score(){return this.api.info(0)}
 get left(){return this.free?Infinity:this.api.info(1)}
 get turns(){return this.api.info(2)}
 get history(){return {length:this.api.info(3)}}
 get future(){return {length:this.api.info(4)}}
 read(ptr,n=64){return Array.from(new Int32Array(this.api.memory.buffer,ptr,n))}
 get b(){
  const cells=this.read(this.api.boardData())
  return Array.from({length:8},(_,i)=>cells.slice(i*8,i*8+8))
 }
 hint(){const a=this.api.suggestion();if(a>=0)return [a>>6,a%64]}
 undo(){return !!this.api.back()}
 redo(){return !!this.api.forwardStep()}
 move(a,b){
  if(![a,b].every(x=>Number.isInteger(x)&&x>=0&&x<64))return []
  const e=this.api
  return Array.from({length:e.playMove(a,b)},(_,k)=>{
   const info=i=>e.frameInfo(k,i)
   const groups=Array.from({length:info(3)},(_,i)=>{
    const flags=info(5+2*i)
    const name=flags&8?'大环':['小环','L 形','T 形'].filter((_,j)=>flags&(1<<j)).join(' / ')
    return {name,bonus:info(6+2*i)}
   })
   return {board:this.read(e.frameData(k,0)),after:this.read(e.frameData(k,1)),
    q:this.read(e.frameData(k,2),info(0)),points:info(1),score:info(2),groups,bonus:info(4)}
  })
 }
}
if(typeof module!='undefined')module.exports=Game
