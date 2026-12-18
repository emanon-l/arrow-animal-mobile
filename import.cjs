// Run only when updating the frozen desktop pack. Input is a git archive of main.
const fs = require('node:fs'), root=process.argv[2]+'/', read=f=>fs.readFileSync(root+f,'utf8')
const desktop='apps/desktop/', profile=read(desktop+'native/profile.c')
const faces=[...read(desktop+'challenge/portraits.h').matchAll(/\{\{([^}]+)\},\s*(\d+),\s*(\d+),\s*(\d+),\s*(\d+)\s*\}/g)].map(m=>[...m.slice(2).map(Number),m[1].split(',').map(Number).slice(0,-1)])
if(faces.length!==12)throw Error('portrait count '+faces.length)
const meta=[]
fs.mkdirSync('assets/levels',{recursive:true})
for(const [k,pack] of ['wildlife','flow','orbit','classic'].entries()){
 const rows=k===3? JSON.parse(read('fixtures/level-catalog.json')) :
 [...profile.split('static const Level '+pack+'[] = {')[1].split('};')[0].matchAll(/\{"(level-\d+)", "([^"]+)", (\d+)\}/g)].map(([,levelId,title,n])=>({levelId,title,challenge:{type:'combos',minCombos:+n}}))
 if(rows.length!==12)throw Error(pack+rows.length)
 for(const [j,r] of rows.entries()){
  const board=read((k===3?'fixtures/levels/':desktop+(k===2?'challenge':pack)+'/')+r.levelId+'.json')
  const {tiles,version}=JSON.parse(board)
  fs.writeFileSync('assets/levels/'+meta.length+'.json',board)
  meta.push({...r,k,j,count:tiles.length,version,face:k===0?faces[j]:null})
 }
}
fs.writeFileSync('assets/catalog.js','const levels = '+JSON.stringify(meta,null,1)+';\n')
console.log(meta.length+' levels, '+meta.reduce((n,l)=>n+l.count,0)+' arrows')
