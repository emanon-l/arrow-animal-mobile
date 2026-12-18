'use strict';
const $=s=>document.getElementById(s),app=$('app'),veil=$('veil'),phone=window.Phone;
const chapters=['动物迷踪','流光曲境','高难挑战','经典篇'],animals={cat:'小猫',rabbit:'兔子',bear:'小熊',fox:'狐狸'};
const icons={
 pencil:'M4 15L16 3L21 8L9 20L3 21ZM14 5L19 10M4 15L9 20',
 infinity:'M12 12C15 7 16 6 18 6C24 6 24 18 18 18C14 18 10 6 6 6C0 6 0 18 6 18C8 18 10 15 12 12',
 play:'M7 4L20 12L7 20Z',back:'M20 12H4M11 5L4 12L11 19',pause:'M8 5V19M16 5V19',
 heart:'M12 21C-7 9 6 -1 12 7C18 -1 31 9 12 21Z',grid:'M3 3H10V10H3ZM14 3H21V10H14ZM3 14H10V21H3ZM14 14H21V21H14Z',
 hint:'M8 16C8 13 5 13 5 9A7 7 0 0 1 19 9C19 13 16 13 16 16ZM10 20H14',
 bag:'M4 7H20L22 21H2ZM8 9V6A4 4 0 0 1 16 6V9',
 star:'M12 2L15 8L22 9L17 14L18 21L12 18L6 21L7 14L2 9L9 8Z',
 coin:'M12 2A10 10 0 1 0 12 22A10 10 0 1 0 12 2M12 7L14 11L17 12L14 13L12 17L10 13L7 12L10 11Z',
 clock:'M12 2A10 10 0 1 0 12 22A10 10 0 1 0 12 2M12 6V12L16 14',
 help:'M12 2A10 10 0 1 0 12 22A10 10 0 1 0 12 2M9 9A3 3 0 1 1 13 12L12 13V14M12 17V17.2',
 eye:'M2 12Q12 -3 22 12Q12 27 2 12M12 9A3 3 0 1 0 12 15A3 3 0 1 0 12 9',
 lock:'M5 10H19V21H5ZM8 10V7A4 4 0 1 1 16 7V10',
 close:'M5 5L19 19M19 5L5 19',plus:'M4 12H20M12 4V20',minus:'M4 12H20',
 refresh:'M3 12A9 9 0 1 0 6 5L3 8M3 2V8H9',next:'M8 5L15 12L8 19',
 archive:'M5 4H19V21H5ZM9 9H15M9 13H15M9 17H12',check:'M4 12L10 18L20 6',
 home:'M2 11L12 3L22 11M5 10V21H19V10M10 21V15H14V21'
};
const icon=n=>'<svg class="ico '+n+'" viewBox="0 0 24 24"><path d="'+icons[n]+'"/></svg>';
const btn=(action,html,cls='',label='')=>'<button class="'+cls+'" data-do="'+action+'" '+(label?'aria-label="'+label+'"':'')+'>'+html+'</button>';
const round=(a,i,label)=>btn(a,icon(i),'round',label),pad=n=>String(n).padStart(2,'0');
const clock=n=>pad(Math.floor(n/60))+':'+pad(n%60),key='jieguo.mobile.1';
let model={coins:0,hints:0,best:{},history:[],last:0,save:null};
let disk=true;
try{const raw=phone?phone.read():localStorage.getItem(key);if(raw)Object.assign(model,JSON.parse(raw))}catch(e){disk=false}
let page,chapter=0,board,roundData,modal='',toastTimer,stamp=0,savedAt=0,focused=0;
function say(s){$('toast').textContent=s;$('toast').hidden=false;clearTimeout(toastTimer);toastTimer=setTimeout(()=>$('toast').hidden=true,1800)}
function store(){
 try{
  const data=JSON.stringify(model);
  if(!disk)throw Error();
  if(phone){if(!phone.write(data))throw Error()}else localStorage.setItem(key,data);
 }catch(e){say('存档不可用，当前进度仅本次有效')}
}
const wallet=()=>btn('shop',icon('coin')+model.coins+' 积分 '+icon('plus'),'pill');
const record=id=>model.best[id],unlocked=id=>id%12===0||!!record(id-1);
const title=id=>pad(levels[id].j+1)+'　'+levels[id].title;
const count=k=>levels.filter((l,id)=>l.k===k&&record(id)).length;
function topBar(label){return '<header>'+round('back','back','返回')+'<h2>'+label+'</h2>'+wallet()+'</header>'}
function hide(){veil.hidden=true;modal=''}
function screenView(p,html){
 hide();$('toast').hidden=true;if(board){board.close();board=null}roundData=null;
 page=p;app.className=p;app.innerHTML=html;app.scrollTop=0;
}
function home(){
 const id=model.save?model.save.id:model.last,l=levels[id],n=count(l.k);
 screenView('homePage','<header>'+btn('help',icon('help')+' 玩法说明','pill')+wallet()+'</header>'+
 '<div class="hero"><h1>借过<span>一</span>下</h1>'+$('mascot').innerHTML+'</div>'+
 '<div class="launch"><div class="current">'+chapters[l.k]+'<i></i><strong>'+title(id)+'</strong></div>'+
 '<div class="progress">'+Array.from({length:12},(_,i)=>'<b class="'+(record(l.k*12+i)?'done':'')+'"></b>').join('')+'<em>'+pad(n)+' / 12</em></div>'+
 btn('start',icon('play')+(model.save?'继续闯关':'开始闯关'),'primary wide')+
 '<div class="split shortcuts">'+btn('levels',icon('grid')+'选择关卡')+btn('workshop',icon('pencil')+'线稿工坊')+btn('infinite',icon('infinity')+'无尽模式')+btn('history',icon('archive')+'通关记录')+'</div></div>');
 if(!disk)say('浏览器未开放存档，本次可正常试玩');
}
function picker(k){
 chapter=k;
 const tabs=chapters.map((s,i)=>btn('tab-'+i,s,i===k?'active':'')).join('');
 const cards=levels.slice(k*12,k*12+12).map((l,j)=>{
   const id=k*12+j,r=record(id);
   const status=r?icon(r.star?'star':'check'):unlocked(id)?icon('play'):icon('lock');
   return btn('level-'+id,'<div><b>'+pad(j+1)+'</b>'+status+'</div><strong>'+l.title+'</strong><small>'+(r?r.score+' 分':unlocked(id)?l.count+' 支箭头':'自由试玩')+'</small>',r?'passed':unlocked(id)?'ready':'locked');
 }).join('');
 screenView('picker',topBar('选择关卡')+'<nav>'+tabs+'</nav><div class="strip"><strong>'+chapters[k]+'</strong><span>已通关 '+count(k)+' / 12</span></div><div class="cards">'+cards+'</div><p class="foot">各篇独立解锁 · 自由试玩不计成绩</p>');
}
function historyView(){
 screenView('history',topBar('通关记录')+'<div class="strip"><strong>已完成 '+Object.keys(model.best).length+' / 48 关</strong><span>最近 100 局</span></div>'+
 (model.history.length?model.history.map(r=>'<article><div><strong>'+levels[r.id].title+'</strong><small>'+chapters[levels[r.id].k]+' · '+new Date(r.date).toLocaleDateString()+'</small></div><div><b>'+r.score+' 分</b><small>'+clock(Math.ceil(r.ms/1000))+' · '+r.combos+' 次三连</small></div></article>').join(''):
 '<div class="empty">'+icon('archive')+'<h3>还没有通关记录</h3><p>完成一次正式闯关，成绩就会出现在这里。</p>'+btn('levels','选择关卡','primary')+'</div>'));
}
function panel(type,name,html,close=true){
 $('toast').hidden=true;if(board)board.cancelTouch();modal=type;veil.hidden=false;$('sheet').innerHTML=(close?round('close','close','关闭'):'')+'<h2>'+name+'</h2>'+html;$('sheet').scrollTop=0;
}
function help(){
 panel('help','玩法说明','<p><b>找到出口</b><br>轻点箭尖或箭身，让箭头沿方向离开。前方碰到其他箭身会扣一颗心。长按半秒预览路线，绿线表示畅通，红叉标出阻挡。松手不发射，也不消耗提示。</p><p><b>看清棋盘</b><br>双指缩放，放大后单指拖动。点「可移动」免费突出显示畅通的箭头。</p><p><b>争取三连</b><br>每支箭头 10 分。连续移出三支同色箭头，额外得 30 分。首次过关还能拿 20 积分。</p>'+btn('tutorial','从经典篇第一关练习','primary wide'));
}
function info(id){
 const l=levels[id],r=record(id),isOpen=unlocked(id);
 focused=id;
 const pending=model.save&&model.save.id===id;
 panel('level',l.title,'<p>'+chapters[l.k]+' · 第 '+pad(l.j+1)+' 关 · '+l.count+' 支箭头</p><p>挑战目标　'+goal(l)+'</p>'+
 (r?'<p>最高分 '+r.score+'　最快 '+clock(Math.ceil(r.ms/1000))+'</p>':'')+
 (!isOpen?'<p>通过上一关可解锁。自由试玩不限时、不扣心，不发放奖励。</p>':'')+
 (isOpen&&model.save&&!pending?'<p>开始新关将替换「'+levels[model.save.id].title+'」的未完成进度。</p>':'')+
 btn('open',pending?'继续闯关':isOpen?'开始闯关':'自由试玩','primary wide')+btn('duo','同屏双人 · 轮流操作','wide'));
}
function infinite(){
 panel('infinite','无尽模式','<p>选择篇章，从第一关连续清盘。每盘额外加 100 分，每过 12 盘棋盘旋转 90°。退出本轮后保留最高纪录。</p><p>最高 '+(model.bestRun||0)+' 分　最多 '+(model.rounds||0)+' 盘</p>'+
 chapters.map((name,k)=>btn('run-'+k,name+icon('next'),'wide')).join(''));
}
function goal(l){
 const c=l.challenge;
 return !c?'移出所有箭头':c.type==='combos'?'完成 '+c.minCombos+' 次三连':'前 '+c.maxMoves+' 步移出标星箭头';
}
function shop(){
 const supply=roundData&&!roundData.free&&!roundData.finished;
 panel('shop','补给商店','<p>积分余额 <b>'+model.coins+'</b>　提示库存 <b>'+model.hints+'</b></p>'+
 btn('buy',icon('hint')+'提示 × 1 <em>10 积分</em>','supply')+
 (supply?btn('time',icon('clock')+'本局加 30 秒 <em>10 积分</em>','supply')+btn('heart',icon('heart')+'本局恢复 1 颗心 <em>10 积分</em>','supply'):'')+
 '<p>每关首次通关奖励 20 积分。加时与回血仅本局有效。</p>'+btn('close',supply?'返回对局':'知道了','primary wide'));
}
function purchase(a){
 const r=roundData;
 if(model.coins<10)return say('积分不足，首次通关可得 20 积分');
 if(a==='heart'&&r.health>=3)return say('生命已满');
 model.coins-=10;
 if(a==='buy')model.hints++;else if(a==='heart')r.health++;else r.limit+=30000;
 if(r)saveRound();else store();shop();say('兑换成功');
}
function start(id,resume=false,mode='',lap=1,bank=0){
 const l=levels[id],free=!!mode||!unlocked(id);
 const source=mode==='custom'?Studio.playBoard():phone?JSON.parse(phone.start(id)||'null'):window.boards[id];
 if(!source||source.tiles.length!==l.count){say('关卡读取失败');return}
 const turns=mode==='run'?Math.floor((lap-1)/12)%4:0;
 const b=Rules.rotated(source,turns);
 const name=mode==='custom'?'自建试玩':mode==='duo'?'同屏双人':mode==='run'?'无尽模式':free?'自由试玩':chapters[l.k];
 const g=Rules.setup(b),engine=phone?i=>phone.move(i):null;
 const s=resume&&model.save&&model.save.id===id?model.save:null;
 if(s)for(const i of s.order)if(g.play(i,engine).blocker!==undefined)throw Error('读档失败');
 chapter=l.k;
 screenView('game','<header>'+round('pause','pause','暂停')+'<div class="heading"><small>'+name+(mode==='custom'?'':' · '+pad(mode==='run'?lap:l.j+1))+'</small><h2>'+l.title+'</h2></div>'+round('shop','bag','补给商店')+'</header>'+
 '<div class="stats"><div><small>分数</small><b id="score"></b></div><div><small>已移出</small><b id="removed"></b></div><div><small>'+(free?'用时':'剩余时间')+'</small><b id="timer"></b></div><div id="hearts"></div></div>'+
 '<div class="arena"><canvas id="board" aria-label="箭头棋盘"></canvas></div><div class="status" id="status"></div>'+
 '<div class="tools">'+btn('filter',icon('eye')+'可移动','tool')+btn('hint',icon('hint')+'提示','tool')+
 '<div class="scale">'+btn('minus',icon('minus'),'','缩小')+btn('reset','<b id="zoom">100%</b>','','恢复全图')+btn('plus',icon('plus'),'','放大')+'</div></div>'+
 '<div class="guide">按住 0.5 秒看路线　·　双指缩放　·　单指拖动</div>');
 roundData={id,l,b,g,engine,free,mode,lap,bank,finished:false,health:s?s.health:3,limit:s?s.limit:Rules.seconds(l.count)*1000,elapsed:s?s.elapsed:0,token:s?s.token:Date.now()+'-'+id};
 if(!free)model.last=id;
 board=new Board($('board'),b,g,id,select,turns);
 stamp=performance.now();savedAt=stamp;saveRound();hud();if(exhausted())pause();
}
function saveRound(){
 const r=roundData;
 if(r&&!r.free&&!r.finished){
   const {id,token,health,limit,elapsed,g}=r;
   model.save={id,token,health,limit,elapsed:Math.round(elapsed),order:g.order.slice()};
 }
 store();
}
function hud(){
 const {l,b,free,g,limit,elapsed,health}=roundData;
 $('score').textContent=g.score+roundData.bank;$('removed').textContent=g.order.length+' / '+l.count;
 $('hearts').innerHTML=roundData.mode==='duo'?'玩家 '+(g.order.length%2+1):roundData.mode==='run'?'第 '+roundData.lap+' 盘':free?'练习':Array.from({length:3},(_,i)=>'<span class="'+(i>=health?'lost':'')+'">'+icon('heart')+'</span>').join('');
 const met=Rules.challenge(l,b,g),c=l.challenge;
 $('status').innerHTML='<span class="'+(met?'met':'')+'">'+icon('star')+(c&&c.type==='combos'?'三连 '+g.combos+' / '+c.minCombos:goal(l))+'</span><span style="color:'+(palette[g.last]||'#58777b')+'">'+(g.streak?animals[g.last]+'　'+(g.streak===2?'● ● ○':'● ○ ○'):'同色三连 +30')+'</span>';
 if(roundData.mode==='duo')$('status').firstElementChild.textContent='已移出　P1 '+Math.ceil(g.order.length/2)+' · P2 '+Math.floor(g.order.length/2);
 if(roundData.mode==='run')$('status').firstElementChild.textContent='清盘 +100 分';
 timeText();
}
function timeText(){
 const {free,limit,elapsed}=roundData,t=$('timer');
 t.textContent=clock(free?Math.floor(elapsed/1000):Math.max(0,Math.ceil((limit-elapsed)/1000)));
 t.className=!free&&limit-elapsed<=15000?'low':'';
}
function exhausted(){const r=roundData;return !r.free&&(r.health<1||r.elapsed>=r.limit)}
function tick(){
 const r=roundData;if(!r||modal||r.finished)return false;
 const now=performance.now();r.elapsed+=now-stamp;stamp=now;timeText();
 if(exhausted()){pause();return false}
 if(!r.free&&now-savedAt>5000){saveRound();savedAt=now}
 return true;
}
function pause(){
 const r=roundData;if(!r||r.finished)return;
 if(!modal){const now=performance.now();r.elapsed+=now-stamp;stamp=now}
 saveRound();hud();
 const fail=exhausted();
 panel('pause',fail?(r.health<1?'生命用完了':'时间到了'):'已暂停',
 '<p>'+r.l.title+'　'+(r.g.score+r.bank)+' 分　已移出 '+r.g.order.length+' / '+r.l.count+'</p>'+
 (fail?'':btn('resume','继续游戏','primary wide'))+(!r.free?btn('shop','加时 / 回血　·　'+model.coins+' 积分','wide'):'')+
 '<div class="split">'+btn('retry','重新开始')+(r.mode==='custom'?btn('workshop','返回工坊'):btn('levels','选择关卡'))+'</div>'+btn('home','返回首页','quiet wide'),false);
}
function resume(){if(exhausted())return pause();hide();stamp=performance.now();hud();board.resize()}
function select(i){
 if(!tick())return;
 const r=roundData,out=r.g.play(i,r.engine);
 const hit=out.blocker!==undefined;
 board.move(i,hit);if(phone)phone.tick();
 if(hit){if(!r.free)r.health--;say(r.free?'出口被挡住了':'路线受阻，失去 1 颗心')}
 else if(out.delta===40)say('同色三连！ +40');
 hud();
 if(r.g.order.length===r.l.count)return finish();
 saveRound();if(exhausted())pause();
}
function finish(){
 const r=roundData;r.finished=true;
 const star=Rules.challenge(r.l,r.b,r.g);
 let bonus=0;
 if(r.mode==='run'){
   r.total=r.bank+r.g.score+100;
   model.bestRun=Math.max(model.bestRun||0,r.total);
   model.rounds=Math.max(model.rounds||0,r.lap);
   store();
 }
 if(!r.free){
   bonus=Rules.settle(model,r.id,{token:r.token,date:Date.now(),score:r.g.score,combos:r.g.combos,ms:Math.round(r.elapsed),star});
   model.save=null;model.last=r.l.j===11?r.id:r.id+1;store();
 }
 setTimeout(()=>{
   if(roundData!==r)return;
   if(r.mode==='custom')return panel('result','自建关卡完成','<div class="big">'+r.g.score+' <small>分</small></div><p>'+r.g.order.length+' 支箭头 · '+r.g.combos+' 次三连 · 不计正式成绩</p>'+btn('workshop','返回工坊','wide primary')+btn('retry','再玩一次','wide'),false);
   if(r.mode){
     const both=r.mode==='duo',n=r.g.order.length;
     return panel('result',both?'合作成功！':'第 '+r.lap+' 盘完成','<div class="big">'+(both?r.g.score:r.total)+' <small>分</small></div><p>'+(both?'玩家 1 移出 '+Math.ceil(n/2)+' 支 · 玩家 2 移出 '+Math.floor(n/2)+' 支':'清盘奖励 +100 · 最高 '+model.bestRun+' 分')+'</p>'+
       (both?btn('retry','再玩一次','primary wide'):btn('more','下一盘','primary wide'))+btn('home','返回首页','quiet wide'),false);
   }
   panel('result',r.free?'试玩完成':'顺利通关！','<div class="big">'+r.g.score+' <small>分</small></div><p>'+r.l.title+'　'+clock(Math.ceil(r.elapsed/1000))+'　'+r.g.combos+' 次三连</p>'+
   '<p>'+(star?'挑战已达成':'已清盘 · 挑战未达成')+(r.free?' · 不计成绩':bonus?' · 首通 +20 积分':' · 已更新记录')+'</p>'+
   (!r.free&&r.l.j!==11?btn('next','下一关 '+icon('next'),'primary wide'):'')+'<div class="split">'+btn('retry','再玩一次')+(r.mode==='custom'?btn('workshop','返回工坊'):btn('levels','选择关卡'))+'</div>'+btn('home','返回首页','quiet wide'),false);
 },410);
}
function dismiss(){
 if(roundData){if(modal==='result')return roundData.mode==='custom'?Studio.open():picker(chapter);return resume()}
 if(modal==='shop'){if(page==='picker')picker(chapter);else if(page==='history')historyView();else home()}
 else hide();
}
function goBack(){
 if(modal==='creating')return;
 if(modal)return dismiss();
 if(roundData)return pause();
 if(page==='studio')return Studio.back();
 if(page!=='homePage')return home();
 if(phone)phone.leave();
}
function suspendGame(){if(roundData&&!modal&&!roundData.finished)pause()}
document.addEventListener('visibilitychange',()=>{if(document.hidden)suspendGame()});
window.addEventListener('pagehide',suspendGame);
document.addEventListener('keydown',e=>{if(e.key==='Escape')goBack()});
document.addEventListener('click',e=>{
 const el=e.target.closest('[data-do]');if(!el)return;
 const [a,n]=el.dataset.do.split('-'),r=roundData;
 if(r&&r.finished&&!modal)return;
 if(a==='workshop')return Studio.open();
 if(a.startsWith('art'))return Studio.action(a,n);
 switch(a){
  case 'start':return start(model.save?model.save.id:model.last,true);
  case 'levels':return picker(r?chapter:levels[model.save?model.save.id:model.last].k);
  case 'tab':return picker(+n);
  case 'level':return info(+n);
  case 'open':return start(focused,true);
  case 'tutorial':return info(36);
  case 'help':return help();
  case 'history':return historyView();
  case 'home':return home();
  case 'back':return goBack();
  case 'close':return dismiss();
  case 'pause':return pause();
  case 'resume':return resume();
  case 'next':return start(r.id+1);
  case 'infinite':return infinite();
  case 'duo':return start(focused,false,'duo');
  case 'run':return start(12*Number(n),false,'run');
  case 'more':return start(r.l.k*12+r.lap%12,false,'run',r.lap+1,r.total);
  case 'retry':return start(r.mode==='run'?r.l.k*12:r.id,false,r.mode);
  case 'shop':if(r&&!modal){if(!tick())return;saveRound()}return shop();
  case 'heart':case 'time':case 'buy':return purchase(a);
  case 'minus':return board.scale(.8);
  case 'plus':return board.scale(1.25);
  case 'reset':return board.scale(1/board.zoom);
  case 'filter':board.filter=!board.filter;el.classList.toggle('active',board.filter);board.draw();return;
  case 'hint':{
    if(!tick())return;
    if(!r.free&&!model.hints){saveRound();shop();return}
    const a=r.g.available(),i=a.find(i=>r.b.tiles[i].animal===r.g.last);
    if(!a.length)return;
    if(!r.free){model.hints--;saveRound()}
    board.focus=i===undefined?a[0]:i;board.scale(1/board.zoom);return;
  }
 }
});
setInterval(tick,180);
home();
