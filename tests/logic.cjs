const fs=require('fs'),assert=require('node:assert/strict'),R=require('../assets/rules')
const levels=Function(fs.readFileSync('assets/catalog.js','utf8')+';return levels')()
let all=[],total=0,blocked=0,seed=8
assert.equal(levels.length,48)
for(let pass=0;pass<3;pass++)levels.forEach((meta,id)=>{
 const b=require('../assets/levels/'+id+'.json'),g=R.setup(b),v=[id]
 assert.equal(b.tiles.length,meta.count)
 const rotated=R.setup(R.rotated(b,pass+1))
 while(g.gone.size<b.tiles.length){
   let a=g.available()
   assert.ok(a.length,'blocked '+id)
   assert.deepEqual(rotated.available(),a)
   const j=b.tiles.findIndex((_,k)=>!g.gone.has(k)&&g.block(k))
   if(j>=0){
    const prev=g.score, r=g.play(j)
    assert.equal(prev,g.score)
    v.push(j+':'+(-1-r.blocker));blocked++
   }
   seed=(Math.imul(seed,1664525)+1013904223)>>>0
   const i=pass===0?a[0]:pass===1?a[a.length-1]:a[seed%a.length]
   rotated.play(i);g.play(i);v.push(i+':'+g.score);total++
 }
 assert.equal(g.score,g.gone.size*10+g.combos*30)
 all.push(v.join(' '))
})
fs.mkdirSync('build',{recursive:true})
fs.writeFileSync('build/vectors.txt',all.join('\n'))
assert.equal(R.seconds(36),180)
assert.equal(R.seconds(5),60)
const p={best:{},history:[],coins:0}, win={score:80,ms:8000,star:true,token:'a'}
assert.equal(R.settle(p,36,win),20)
assert.equal(R.settle(p,36,win),0)
assert.equal(R.settle(p,36,{...win,score:50,ms:5000,token:'b'}),0)
assert.equal(p.coins,20);assert.equal(p.history.length,2);assert.equal(p.best[36].score,80);assert.equal(p.best[36].ms,5000)
console.log('48 boards x 3 orders:',total,'removed,',blocked,'blocked. Timer, duplicate and replay rewards OK')
