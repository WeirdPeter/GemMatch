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
g.undo();assert.equal(JSON.stringify(g),old);assert.deepEqual(g.move(11,12),f)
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
