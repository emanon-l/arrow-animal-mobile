'use strict';
const palette={cat:'#216d79',fox:'#c15a32',rabbit:'#595e92',bear:'#90634d'};
const clamp=(a,lo,hi)=>Math.min(hi,Math.max(lo,a));
const dist=(a,b)=>Math.hypot(a.x-b.x,a.y-b.y);
const lerp=(a,b,u)=>({x:a.x+(b.x-a.x)*u,y:a.y+(b.y-a.y)*u});
function geometry(t){
 let points=Rules.cells(t).map(([y,x])=>({x:x+.5,y:y+.5}));
 const [x,y]=Rules.vectors[t.direction],dir={x,y};
 if(points.length===1)points=[{x:points[0].x+x*.29,y:points[0].y+y*.29},{x:points[0].x-x*.29,y:points[0].y-y*.29}];
 else if(points.length>12){
   for(let k=0;k<3;k++)points=points.map((p,i)=>{
     const r=Math.min(i,points.length-1-i,3);
     let a=0,b=0;
     for(let j=i-r;j<=i+r;j++){a+=points[j].x;b+=points[j].y}
     return {x:a/(2*r+1),y:b/(2*r+1)};
   });
 }
 let length=0;
 points.forEach((p,i)=>{if(i)length+=dist(p,points[i-1]);p.s=length});
 return {points,length,dir,color:palette[t.animal]||palette.cat};
}
function face(ctx,meta,w){
 if(!meta.face)return;
 ctx.save();
 const [x,y,d,nose,outline]=meta.face;
 ctx.translate(4.5,4.5);ctx.scale((w-9)/100,(w-9)/100);
 ctx.beginPath();
 ctx.moveTo((outline[0]+outline[outline.length-2])/2,(outline[1]+outline[outline.length-1])/2);
 for(let i=0;i<outline.length;i+=2)ctx.quadraticCurveTo(outline[i],outline[i+1],(outline[i]+outline[(i+2)%outline.length])/2,(outline[i+1]+outline[(i+3)%outline.length])/2);
 ctx.fillStyle='#e9f4ee';ctx.fill();
 function dot(x,y,r,c){ctx.fillStyle=c;ctx.beginPath();ctx.arc(x,y,r,0,7);ctx.fill()}
 for(let a of d?[x-d,x+d]:[x]){
   dot(a,y,1.84,'#17203b');dot(a-.5,y-.6,.55,'white');
 }
 if(nose){
   ctx.beginPath();ctx.moveTo(48,nose-1);ctx.lineTo(52,nose-1);ctx.lineTo(50,nose+1);ctx.fillStyle='#c46439';ctx.fill();
   ctx.beginPath();ctx.moveTo(46,nose+1);ctx.quadraticCurveTo(48,nose+3.5,50,nose+1);ctx.quadraticCurveTo(52,nose+3.5,54,nose+1);ctx.lineWidth=.48;ctx.strokeStyle='#513c34';ctx.stroke();
 }
 ctx.restore();
}
class Board {
 constructor(canvas,b,g,id,select,turns=0){
   this.turns=turns;
   Object.assign(this,{canvas,b,g,id,select,ctx:canvas.getContext('2d'),paths:b.tiles.map(geometry),motions:new Map(),zoom:1,x:0,y:0,focus:-1,filter:false});
   this.gestures(); this.resize();this.observer=new ResizeObserver(()=>this.resize());this.observer.observe(canvas);
 }
 close(){clearTimeout(this.hold);this.observer.disconnect();cancelAnimationFrame(this.frame)}
 resize(){
   const c=this.canvas,d=Math.min(devicePixelRatio||1,3);
   this.w=c.clientWidth;this.h=c.clientHeight;if(!this.w||!this.h)return;
   c.width=Math.round(this.w*d);c.height=Math.round(this.h*d);
   this.d=d;this.unit=Math.min((this.w-22)/this.b.columns,(this.h-22)/this.b.rows);
   // Fit the actual path extents on boards that have generous design margins.
   if(this.id<36){
     let dx=1,dy=1;
     for(const path of this.paths)for(const p of path.points){
       dx=Math.max(dx,Math.abs(p.x-this.b.columns/2));dy=Math.max(dy,Math.abs(p.y-this.b.rows/2));
     }
     this.unit=Math.min((this.w-35)/(2*dx),(this.h-35)/(2*dy));
   }
   this.update();
 }
 update(){
   this.s=this.unit*this.zoom;
   let a=Math.max(0,(this.b.columns*this.s-this.w)/2+16),b=Math.max(0,(this.b.rows*this.s-this.h)/2+16);
   this.x=this.zoom===1?0:clamp(this.x,-a,a);this.y=this.zoom===1?0:clamp(this.y,-b,b);
   this.ox=this.w/2+this.x-this.b.columns*this.s/2;this.oy=this.h/2+this.y-this.b.rows*this.s/2;
   this.thick=this.id>=36?clamp(.15*this.s,2.4,10):clamp(1.85*this.s,Math.min(3,this.w/124),7);
   this.head=this.id>=36?clamp(.20*this.s,3.6,16):clamp(2.55*this.s,Math.min(4.3,this.w/86),12);
   const z=document.getElementById('zoom');if(z)z.textContent=Math.round(this.zoom*100)+'%';
   this.draw();
 }
 scale(f,at={x:this.w/2,y:this.h/2},to=at){
   const old=this.zoom;this.zoom=clamp(old*f,1,6);
   this.x=to.x-this.w/2-(at.x-this.w/2-this.x)*this.zoom/old;
   this.y=to.y-this.h/2-(at.y-this.h/2-this.y)*this.zoom/old;
   this.update();
 }
 point(p){return {x:this.ox+p.x*this.s,y:this.oy+p.y*this.s}}
 pick(p){
   const x=(p.x-this.ox)/this.s,y=(p.y-this.oy)/this.s;
   let near=Math.max(this.id>=36?Math.min(this.s*.42,28):9,this.thick+3)/this.s,chosen=-1;
   this.paths.forEach(({points},i)=>{
     if(this.g.gone.has(i))return;
     for(let k=1;k<points.length;k++){
       const a=points[k-1],b=points[k],dx=b.x-a.x,dy=b.y-a.y;
       const u=clamp(((x-a.x)*dx+(y-a.y)*dy)/(dx*dx+dy*dy||1),0,1);
       const n=Math.hypot(x-a.x-u*dx,y-a.y-u*dy);
       if(n<near){chosen=i;near=n}
     }
   });
   return chosen;
 }
 gestures(){
   const c=this.canvas, pts=new Map();
   const HOLD_MS=500, SLOP=9;
   let start,downAt,pressed,ignore,prev,held=false;
   c.oncontextmenu=e=>e.preventDefault();
   this.cancelTouch=()=>{
     clearTimeout(this.hold);pts.clear();ignore=true;held=false;this.focus=-1;
   };
   const local=e=>{const r=c.getBoundingClientRect();return {x:e.clientX-r.left,y:e.clientY-r.top}};
   const pair=()=>{const [a,b]=pts.values();return {mid:lerp(a,b,.5),span:Math.max(5,dist(a,b))}};
   c.onpointerdown=e=>{
     c.setPointerCapture(e.pointerId);const p=local(e);pts.set(e.pointerId,p);clearTimeout(this.hold);
     if(pts.size===1){
       ignore=held=false;start=p;downAt=e.timeStamp;pressed=this.pick(p);
       this.hold=setTimeout(()=>{
         if(ignore||pts.size!==1)return;
         held=true;this.focus=pressed;this.draw();
         if(pressed>=0&&phone)phone.tick();
       },HOLD_MS);
     }else{ignore=true;held=false;this.focus=-1;prev=pair();this.draw()}
   };
   c.onpointermove=e=>{
     if(!pts.has(e.pointerId))return;
     const p=local(e),old=pts.get(e.pointerId);pts.set(e.pointerId,p);
     if(pts.size>=2){const curr=pair();this.scale(curr.span/prev.span,prev.mid,curr.mid);prev=curr}
     else if(ignore||dist(p,start)>SLOP){
       ignore=true;clearTimeout(this.hold);this.focus=-1;this.scale(1,old,p);
     }
   };
   c.onpointerup=c.onpointercancel=c.onlostpointercapture=e=>{
     if(!pts.has(e.pointerId))return;
     clearTimeout(this.hold);pts.delete(e.pointerId);
     // Event time also guards against a delayed timer when a frame is busy.
     this.focus=-1;
     if(!ignore&&!held&&e.type==='pointerup'&&e.timeStamp-downAt<HOLD_MS&&dist(local(e),start)<=SLOP&&pressed>=0){
       this.select(pressed);
     }
     this.draw();
   };
   c.onwheel=e=>{e.preventDefault();this.scale(e.deltaY<0?1.2:1/1.2,local(e))};
 }
 move(i,hit){
   this.focus=-1;
   this.motions.set(i,{time:performance.now(),hit});this.draw();
 }
 route(i,hit){
   const a=this.point(this.paths[i].points[0]),v=this.paths[i].dir,c=this.ctx;
   const far=Math.max(this.w,this.h)*8;
   const end=hit?this.point({x:hit.x+.5,y:hit.y+.5}):{x:a.x+v.x*far,y:a.y+v.y*far};
   c.save();c.strokeStyle=hit?'#dc573f':'#0c947c';c.lineWidth=2.5;
   c.setLineDash([6,4]);c.beginPath();c.moveTo(a.x,a.y);c.lineTo(end.x,end.y);
   const ink=c.strokeStyle;c.strokeStyle='#fffdf4';c.lineWidth=5;c.stroke();c.strokeStyle=ink;c.lineWidth=2.8;c.stroke();
   if(hit){c.setLineDash([]);c.beginPath();for(let m of [-1,1]){c.moveTo(end.x-5,end.y+m*5);c.lineTo(end.x+5,end.y-m*5)}c.stroke()}
   c.restore();
 }
 draw(){
   const c=this.ctx;cancelAnimationFrame(this.frame);
   c.setTransform(this.d,0,0,this.d,0,0);c.clearRect(0,0,this.w,this.h);
   c.save();c.translate(this.ox,this.oy);c.scale(this.s,this.s);const w=this.b.columns,h=this.b.rows;
   c.translate([0,w,w,0][this.turns],[0,0,h,h][this.turns]);c.rotate(this.turns*Math.PI/2);
   if(this.id===-1)drawInk(c,this.b);
   else face(c,levels[this.id],this.turns%2?h:w);
   c.restore();
   const now=performance.now();
   c.lineCap=c.lineJoin='round';
   this.paths.forEach((path,i)=>{
     const motion=this.motions.get(i);
     if(!motion&&this.g.gone.has(i))return;
     const {dir:v,points,length}=path,head=this.point(points[0]),u=this.head;
     let tail=this.point(points[points.length-1]),trim=0,bump=0;
     if(motion){
       const t=clamp((now-motion.time)/(motion.hit?360:450),0,1);
       if(t>=1){this.motions.delete(i);if(!motion.hit)return}
       if(motion.hit)bump=Math.sin(t*2*Math.PI)*5*(1-t);
       else trim=t*t*(length+Math.max(this.w,this.h)/this.s);
     }
     head.x+=v.x*(trim*this.s+bump);head.y+=v.y*(trim*this.s+bump);
     if(trim>=length)tail={x:head.x-v.x*length*this.s,y:head.y-v.y*length*this.s};
     c.save();
     if((this.filter&&this.g.block(i))||(this.focus>=0&&this.focus!==i))c.globalAlpha=.19;
     const color=motion&&motion.hit?'#ee4231':path.color;
     if(this.focus===i){c.shadowColor='#ffbf36';c.shadowBlur=10}
     c.strokeStyle=color;c.lineWidth=this.thick;c.beginPath();c.moveTo(head.x,head.y);
     if(trim<length){
       const end=length-trim;
       for(let j=0;j<points.length;j++){
         const p=points[j];
         if(p.s>end){const prev=points[j-1];tail=this.point(lerp(prev,p,(end-prev.s)/(p.s-prev.s)));break}
         const q=this.point(p);c.lineTo(q.x,q.y);
       }
     }
     c.lineTo(tail.x,tail.y);c.stroke();
     c.beginPath();c.moveTo(head.x-u*(v.x+v.y),head.y-u*(v.y-v.x));c.lineTo(head.x,head.y);
     c.lineTo(head.x-u*(v.x-v.y),head.y-u*(v.y+v.x));c.stroke();
     c.lineWidth=Math.max(1.3,this.thick*.38);c.fillStyle='#fffaf0';c.beginPath();
     c.arc(tail.x,tail.y,this.thick*.56,0,7);c.fill();c.stroke();c.restore();
     if(motion&&motion.hit)this.route(i,this.g.block(i));
   });
   const goal=levels[this.id].challenge;
   if(goal&&goal.type==='rescue'){
     const from=this.b.tiles.findIndex(t=>t.id===goal.tileId);
     if(from>=0&&!this.g.gone.has(from)){
       const pos=this.point(this.paths[from].points[0]);
       c.fillStyle='#9f531b';c.strokeStyle='white';c.lineWidth=3;c.font='bold 16px sans-serif';
       c.strokeText('★',pos.x+3,pos.y-5);c.fillText('★',pos.x+3,pos.y-5);
     }
   }
   if(this.focus>=0)this.route(this.focus,this.g.block(this.focus));
   if(this.motions.size)this.frame=requestAnimationFrame(()=>this.draw());
 }
}
