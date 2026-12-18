'use strict';
const Rules=(()=>{
 const vectors={up:[0,-1],right:[1,0],down:[0,1],left:[-1,0]};
 const seconds=n=>Math.max(60,Math.ceil((30+4*n)/15)*15);
 const cells=t=>t.cells||[[t.row,t.col]];
 function setup(b){
   const {columns:w,rows:h,tiles}=b, grid=new Int16Array(w*h).fill(-1);
   tiles.forEach((t,i)=>cells(t).forEach(([y,x])=>grid[y*w+x]=i));
   // Occupied paths never change until their arrow leaves. Cache candidates in ray order.
   const rays=tiles.map((t,i)=>{
     const [dx,dy]=vectors[t.direction], out=[],path=cells(t);
     for(let n=1,x=t.col+dx,y=t.row+dy;x>=0&&x<w&&y>=0&&y<h;x+=dx,y+=dy,n++){
       const id=grid[y*w+x];
       if(id<0 || (id===i && !path.slice(0,-n).some(([r,c])=>r===y&&c===x)))continue;
       if(!out.some(a=>a.id===id))out.push({id,x,y});
     }
     return out;
   });
   const gone=new Set(),order=[];
   let score=0,combos=0,streak=0,last='';
   function block(i){return rays[i].find(t=>!gone.has(t.id))}
   function play(i,engine){
     if(!tiles[i]||gone.has(i))throw Error('无效的箭头');
     const hit=block(i),animal=tiles[i].animal;
     const s=animal===last?streak+1:1, total=score+(s===3?40:10);
     const result=engine?engine(i):hit?-1-hit.id:total;
     if(result===-1000)throw Error('关卡状态异常');
     if(result<0)return {blocker:-1-result};
     score=result;
     if(s===3)combos++;
     streak=s%3; last=streak?animal:'';
     gone.add(i);order.push(i);
     return {delta:s===3?40:10};
   }
   return {gone,order,block,play,get score(){return score},get combos(){return combos},
     get streak(){return streak},get last(){return last},
     available:()=>tiles.map((_,i)=>i).filter(i=>!gone.has(i)&&!block(i))};
 }
 function challenge(meta,b,game){
   const c=meta.challenge;
   if(!c)return game.order.length===b.tiles.length;
   if(c.type==='combos')return game.combos>=c.minCombos;
   return game.order.slice(0,c.maxMoves).some(i=>b.tiles[i].id===c.tileId);
 }
 function settle(profile,id,run){
   if(profile.history.some(h=>h.token===run.token))return 0;
   const old=profile.best[id],bonus=old?0:20;
   profile.coins+=bonus;
   profile.best[id]={score:Math.max(old?old.score:0,run.score),ms:Math.min(old?old.ms:Infinity,run.ms),star:run.star||!!(old&&old.star)};
   profile.history.unshift({...run,id});
   profile.history.length=Math.min(100,profile.history.length);
   return bonus;
 }
 // A rigid rotation preserves tile indices and blocking order in the C room.
 function rotated(b,turns){
   const dirs=['up','right','down','left'];
   for(let i=0;i<turns%4;i++){
     const tiles=b.tiles.map(t=>({...t,row:t.col,col:b.rows-1-t.row,
       cells:cells(t).map(([r,c])=>[c,b.rows-1-r]),direction:dirs[(dirs.indexOf(t.direction)+1)%4]}));
     b={...b,rows:b.columns,columns:b.rows,tiles};
   }
   return b;
 }
 return {setup,vectors,seconds,cells,challenge,settle,rotated};
})();
if(typeof module!=='undefined')module.exports=Rules;
