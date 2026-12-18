'use strict';
// Isolate the creator's temporary buffers in a short-lived offline worker.
function scanWorker(){
 self.onmessage=async({data:{code,pixels,seed}})=>{
   try{
     const unsupported=()=>8;
     const {instance:{exports:e}}=await WebAssembly.instantiate(Uint8Array.from(atob(code),c=>c.charCodeAt(0)),
       {wasi_snapshot_preview1:{fd_write:unsupported,fd_close:unsupported,fd_seek:unsupported}});
     new Uint8Array(e.memory.buffer,e.input(),pixels.length).set(pixels);
     const n=e.create_level(640,640,seed);
     if(n<1)return self.postMessage({error:n===-2?'没找到清晰的线条，请画一幅深色轮廓。':'暂时排不出可解的关卡，请简化线条或补全轮廓。'});
     const a=new Int32Array(e.memory.buffer,e.output(),n);
     const [rows,columns,count,openings,outlineCount,detailCount]=a;
     let i=6;
     const tiles=[];
     for(let j=0;j<count;j++){
       const animal=['cat','rabbit','fox'][a[i++]],direction=['up','right','down','left'][a[i++]],len=a[i++];
       const cells=Array.from({length:len},()=>{const p=a[i++];return [Math.floor(p/columns),p%columns]});
       tiles.push({id:'a'+j,animal,direction,row:cells[0][0],col:cells[0][1],cells});
     }
     const outline=Array.from(a.slice(i,i+2*outlineCount));i+=2*outlineCount;
     const detail=Array.from(a.slice(i,i+4*detailCount));
     self.postMessage({id:'sketch',version:outlineCount?5:1,rulesVersion:2,rows,columns,tiles,openings,outline,detail,seed});
   }catch(err){self.postMessage({error:'识别模块无法启动，请更新系统 WebView 后重试。'})}
 };
}
function generateSketch(canvas,seed){
 const data=canvas.getContext('2d').getImageData(0,0,640,640).data;
 const pixels=new Uint8Array(640*640);
 let ink=0;
 for(let i=0;i<pixels.length;i++){
   pixels[i]=(data[4*i]*77+data[4*i+1]*150+data[4*i+2]*29)>>8;
   if(pixels[i]<180)ink++;
 }
 if(ink<60||ink>pixels.length*.56)return Promise.reject(Error('请使用浅底深线的简笔画，避免空白或大面积涂黑。'));
 return new Promise((resolve,reject)=>{
   const url=URL.createObjectURL(new Blob(['('+scanWorker.toString()+')()'],{type:'application/javascript'}));
   const w=new Worker(url);
   function end(){clearTimeout(timer);w.terminate();URL.revokeObjectURL(url)}
   const timer=setTimeout(()=>{end();reject(Error('图案太复杂，请减少细节再试。'))},20000);
   w.onmessage=({data:b})=>{
     end();if(b.error)return reject(Error(b.error));
     try{
       const g=Rules.setup(b);
       if(g.available().length<2)throw Error();
       for(let j=0;j<b.tiles.length;j++)if(g.play(j).blocker!==undefined)throw Error();
       resolve(b);
     }catch(e){reject(Error('关卡回放未通过，请换一幅线稿。'))}
   };
   w.onerror=()=>{end();reject(Error('识别模块出错，请重试。'))};
   w.postMessage({code:creatorBytes,pixels,seed},[pixels.buffer]);
 });
}
function drawInk(c,b){
 if(!b.outline||!b.outline.length)return;
 c.save();c.beginPath();
 for(let i=0;i<b.outline.length;i+=2)c.lineTo(b.outline[i]/10,b.outline[i+1]/10);
 c.closePath();c.fillStyle='#eaf4ee';c.fill();
 c.strokeStyle='#88a09e';c.lineWidth=1.15;c.beginPath();
 for(let i=0;i<b.detail.length;i+=4){
   c.moveTo(b.detail[i]/10,b.detail[i+1]/10);c.lineTo(b.detail[i+2]/10,b.detail[i+3]/10);
 }
 c.stroke();c.restore();
}
const Studio=(()=>{
 let source=document.createElement('canvas'),ctx=source.getContext('2d',{willReadFrequently:true});
 source.width=source.height=640;
 let old=[],draft=null,chosen=-1,editing=true,working=false,revision=0,matching=-1,erase=false;
 function clear(){ctx.fillStyle='white';ctx.fillRect(0,0,640,640)}
 clear();
 function refresh(){if($('paper'))$('paper').getContext('2d').drawImage(source,0,0)}
 function remember(){old.push(ctx.getImageData(0,0,640,640));if(old.length>10)old.shift();revision++}
 function sample(){
   remember();clear();
   ctx.strokeStyle='#2e3739';ctx.lineWidth=8;ctx.lineJoin=ctx.lineCap='round';
   ctx.stroke(new Path2D('M97 288 L110 82 Q112 59 135 74 L251 145 Q320 124 389 145 L505 74 Q528 59 530 82 L543 288 C645 469 476 559 320 559 S-5 469 97 288 Z M205 332 Q234 303 262 332 M378 332 Q407 303 435 332 M279 409 Q300 431 320 407 Q340 431 361 409 M320 407 L320 389 M306 375 L334 375 L320 389 Z'));
   refresh();
 }
 function loadPhoto(file){
   if(!file)return;
   if(file.size>20*1024*1024||!['image/png','image/jpeg'].includes(file.type))return say('请选择 20 MB 以内的 PNG 或 JPG');
   const img=new Image(),url=URL.createObjectURL(file);
   img.onerror=()=>{URL.revokeObjectURL(url);say('图片读取失败，请重新选择')};
   img.onload=()=>{
     URL.revokeObjectURL(url);if(!$('paper'))return;
     if(img.width*img.height>24000000)return say('图片超过 2400 万像素，请先缩小');
     remember();clear();
     const s=608/Math.max(img.width,img.height),w=s*img.width,h=s*img.height;
     ctx.drawImage(img,(640-w)/2,(640-h)/2,w,h);refresh();
   };
   img.src=url;
 }
 function edit(){
   editing=true;erase=false;
   screenView('studio','<header>'+round('back','back','返回')+'<h2>线稿工坊</h2>'+btn('artList','我的关卡','pill')+'</header>'+
    '<div class="artLead">画一个轮廓，或导入浅底深线的简笔画</div>'+
    '<div class="paper"><canvas width="640" height="640" id="paper" aria-label="手绘线稿"></canvas></div>'+
    '<div class="inkTools">'+btn('artPen','画笔','active')+btn('artErase','橡皮')+btn('artUndo','撤销')+btn('artClear','清空')+'</div>'+
    '<input id="photo" type="file" hidden accept="image/png,image/jpeg">'+
    '<div class="split">'+btn('artPhoto','导入图片')+btn('artSample','小猫示例')+'</div>'+
    btn('artMake',icon('pencil')+'识别并生成关卡','primary wide')+
    (draft?btn('artPreview','查看上次生成的关卡','quiet wide'):'')+'<div class="guide">仅在本机识别 · 支持 PNG 和 JPG</div>');
   const c=$('paper');refresh();
   $('photo').onchange=e=>{loadPhoto(e.target.files[0]);e.target.value=''};
   let pen=null;
   function pt(e){const r=c.getBoundingClientRect();return [(e.clientX-r.left)*640/r.width,(e.clientY-r.top)*640/r.height]}
   c.oncontextmenu=e=>e.preventDefault();
   c.onpointerdown=e=>{
     if(pen!==null||working)return;
     pen=e.pointerId;c.setPointerCapture(pen);remember();
     ctx.lineCap=ctx.lineJoin='round';ctx.lineWidth=erase?35:7;ctx.strokeStyle=erase?'white':'#283638';
     ctx.beginPath();ctx.moveTo(...pt(e));ctx.lineTo(pt(e)[0]+.1,pt(e)[1]);ctx.stroke();refresh();
   };
   c.onpointermove=e=>{
     if(e.pointerId!==pen)return;
     ctx.lineTo(...pt(e));ctx.stroke();ctx.beginPath();ctx.moveTo(...pt(e));refresh();
   };
   c.onpointerup=c.onpointercancel=c.onlostpointercapture=e=>{if(e.pointerId===pen)pen=null};
 }
 function preview(){
   editing=false;
   const n=draft.tiles.length;
   levels[-1]={j:0,k:0,title:'我的线稿',count:n,challenge:null};
   screenView('studio proof','<header>'+round('artEdit','pencil','返回画板')+'<h2>关卡预览</h2>'+btn('artList','我的关卡','pill')+'</header>'+
     '<div class="artLead">已验证可解 · '+n+' 支箭头 · 开局可移出 '+draft.openings+' 支</div>'+
     '<div class="arena"><canvas id="proof"></canvas></div><div class="guide">双指缩放查看细节 · 长按半秒查看路线</div>'+
     '<div class="split">'+(matching===revision?btn('artMake',icon('refresh')+'换个布局'):btn('artEdit','画新线稿'))+
     btn('artSave',chosen>=0?icon('check')+'已保存':'保存关卡')+'</div>'+
     btn('artPlay',icon('play')+'开始试玩','primary wide')+btn('home','返回首页','quiet wide'));
   board=new Board($('proof'),draft,Rules.setup(draft),-1,()=>say('点「开始试玩」进入关卡'));
 }
 async function make(){
   if(working)return;
   working=true;
   panel('creating','正在识别','<p>正在提取笔画、排列箭头并回放检查…</p>',false);
   try{
     const next=await generateSketch(source,(draft?draft.seed+1:1)>>>0);
     draft=next;chosen=-1;matching=revision;preview();
   }catch(e){hide();say(e.message)}
   finally{working=false}
 }
 function read(i){const s=phone?phone.design(i):localStorage.getItem('design.'+i);return s?JSON.parse(s):null}
 function write(i,b){
   const json=b?JSON.stringify(b):'';
   if(phone){if(!phone.keep(i,json))throw Error()}
   else if(b)localStorage.setItem('design.'+i,json);
   else localStorage.removeItem('design.'+i);
 }
 function save(){
   if(chosen>=0)return say('已保存在「我的关卡」');
   for(let i=0;i<12;i++)if(!read(i)){
     write(i,draft);chosen=i;preview();say('已保存为「线稿 '+pad(i+1)+'」');return;
   }
   say('已存满 12 关，请先删除不需要的关卡');
 }
 function list(){
   let rows='';
   for(let i=0;i<12;i++){
     const b=read(i);if(!b)continue;
     rows+='<div class="savedRow">'+btn('artOpen-'+i,'线稿 '+pad(i+1)+'　'+b.tiles.length+' 支箭头 '+icon('next'))+btn('artDelete-'+i,'删除')+'</div>';
   }
   panel('drawings','我的关卡',rows||'<p>还没有关卡。生成后点「保存关卡」，下次就能继续玩。</p>');
 }
 function action(a,n){
   if(working)return;
   try{
     switch(a){
       case 'artSample':return sample();
       case 'artPhoto':return $('photo').click();
       case 'artPen':case 'artErase':
         erase=a==='artErase';for(const b of document.querySelectorAll('.inkTools button'))b.classList.toggle('active',b.dataset.do===a);return;
       case 'artUndo':if(!old.length)return say('没有可撤销的笔画');revision++;ctx.putImageData(old.pop(),0,0);return refresh();
       case 'artClear':remember();clear();return refresh();
       case 'artMake':return make();
       case 'artEdit':return edit();
       case 'artPreview':return preview();
       case 'artPlay':return start(-1,false,'custom');
       case 'artSave':return save();
       case 'artList':return list();
       case 'artOpen':draft=read(+n);chosen=+n;matching=-1;return preview();
       case 'artDelete':return panel('delete','删除线稿 '+pad(+n+1)+'？','<p>删除后无法恢复。</p><div class="split">'+btn('artList','取消')+btn('artConfirm-'+n,'确认删除')+'</div>');
       case 'artConfirm':write(+n,null);if(chosen===+n){chosen=-1;preview()}return list();
     }
   }catch(e){say('本机存储不可用，请检查剩余空间')}
 }
 function playBoard(){
   if(phone){
     const {id,version,rulesVersion,rows,columns,tiles}=draft;
     if(!phone.openDesign(JSON.stringify({id,version,rulesVersion,rows,columns,tiles})))return null;
   }
   return draft;
 }
 return {open:()=>editing?edit():preview(),back:()=>editing?home():edit(),action,playBoard};
})();
