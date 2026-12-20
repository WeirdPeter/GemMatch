const G=require('./game'),assert=require('node:assert/strict')
let g=new G(2),old=JSON.stringify(g)
for(let pair of [[0,1],[7,8],[-1,0],[63,64],[0,9]]){
 assert.equal(g.move(...pair).length,0);assert.equal(JSON.stringify(g),old)
}
console.log('PASS rollback and invalid coordinates')
let f=g.move(11,12)
assert.deepEqual(f.map(x=>x.points),[30,60,90,120]);assert.equal(g.score,300);assert.equal(g.left,19)
assert(!g.scan().length&&g.b.flat().every(Number.isInteger))
console.log('PASS 4 waves, 300 points, 19 moves left')
g.undo();assert.deepEqual(g.snapshot(),new G(2).snapshot());assert.deepEqual(g.move(11,12),f)
console.log('PASS undo and replay')
g.b=g.b.map((a,r)=>a.map((_,c)=>(r+c)%5))
for(let i of [19,26,27,28,35])g.put(i,5)
assert.deepEqual(g.scan().sort(),[19,26,27,28,35])
console.log('PASS cross: 5 unique cells')
for(let s=0;s<100;s++){
 g=new G(s)
 for(let [a,b] of [[0,1],[7,15],[48,56],[62,63]]){
 g.move(a,b);assert(!g.scan().length);assert(g.hint());assert(g.b.flat().every(Number.isInteger))
 }
}
console.log('PASS 100 seeds x 4 edge moves')
for(let [name,ids,value] of [['小环',[0,1,8,9],20],['大环',[0,1,2,8,10,16,17,18],80],['L 形',[0,8,16,17,18],40],['T 形',[0,1,2,9,17],40]]){
 for(let turn=0;turn<4;turn++){
 g.b=g.b.map((a,r)=>a.map((_,c)=>(r+c)%5))
 ids.forEach(i=>g.put(i,5))
 assert.equal(g.special()[0].name,name)
 assert.equal(g.special()[0].bonus,value)
 assert.deepEqual(g.scan().sort(),ids.slice().sort())
 ids=ids.map(i=>8*(i%8)+7-(i>>3))
 }
}
console.log('PASS rings, L and T in four orientations')
g=new G(186);f=g.move(13,14)
assert.equal(f[0].points,60);assert.equal(f[0].bonus,20)
console.log('PASS small ring exchange and bonus')

g=new G(2)
assert(!g.redo())
g.move(11,12)
const first=g.snapshot()
g.move(...g.hint())
const second=g.snapshot()
assert(g.undo()&&g.undo()&&!g.undo())
g.move(0,1)
assert(g.redo());assert.deepEqual(g.snapshot(),first)
assert(g.redo());assert.deepEqual(g.snapshot(),second)
assert(!g.redo())
g.undo();g.undo()
let branch=false
for(let i=0;i<64&&!branch;i++)for(let j of [i+1,i+8]){
 if(i!==11&&g.move(i,j).length){branch=true;break}
}
assert(branch&&!g.redo())
console.log('PASS multiple undo/redo, invalid move and new branch')
g=new G(2,{steps:1,goal:100})
g.move(11,12)
assert.equal(g.left,0);assert.equal(g.score,300);assert(!g.move(...g.hint()).length)
assert(g.undo()&&g.redo())
console.log('PASS custom goal, step limit and game end')
for(let rate of [0,8,55]){
 g=new G(2,{free:true});g.rate=rate
 for(let t=0;t<125;t++)assert(g.move(...g.hint()).length)
 assert(g.score>1000&&g.turns===125&&g.left===Infinity&&g.history.length===100)
 assert(g.undo()&&g.redo())
}
console.log('PASS endless play beyond 1000 points at all three rates')
