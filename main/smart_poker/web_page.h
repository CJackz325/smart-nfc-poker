// web_page.h：網頁內容（即時牌局）。資料來自 web.h 的 /api/state，不用外部網路和線上函式庫
#pragma once

const char WEB_PAGE[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="zh-Hant">
<head>
<meta charset="utf-8">
<title>智慧牌桌即時數據</title>
<meta name="viewport" content="width=device-width,initial-scale=1">
<link rel="icon" href="data:,">
<style>
:root{color-scheme:dark;--felt:#0b3626;--deep:#072519;--line:#24543f;--gold:#d8a93c;--blue:#63b3ea;--ink:#f6f1e3;--soft:#b9cbbf;--win:#7fe0a8;--lose:#e0604c;--push:#aab5ae}
*{box-sizing:border-box;min-width:0}
body{margin:0;background:var(--felt);color:var(--ink);font:16px/1.55 "Noto Sans TC","PingFang TC","Microsoft JhengHei",system-ui,sans-serif;overflow-x:clip}
header,main,footer{max-width:1240px;margin:auto;padding-inline:max(16px,3vw)}
header{display:flex;flex-wrap:wrap;gap:4px 20px;align-items:baseline;justify-content:space-between;padding-block:20px 12px}
h1{font-size:clamp(24px,3vw,34px);line-height:1.15;margin:0}
h2{font-size:21px;line-height:1.3;margin:0 0 4px}
p{margin:0}
.soft{color:var(--soft);font-size:14px}
.m1,.m2{display:inline-block;width:18px;height:4px;border-radius:2px;vertical-align:middle;margin-right:8px;background:var(--blue)}
.m2{background:var(--gold)}

/* 牌桌 */
#table{display:grid;grid-template-columns:minmax(0,1fr) 300px;background:var(--deep);border:2px solid var(--gold);border-radius:28px;overflow:hidden}
#play{padding:22px clamp(16px,3vw,36px);display:grid;gap:10px}
.hand{display:grid;grid-template-columns:112px minmax(0,1fr);gap:16px;align-items:center}
.hand b{display:block;white-space:nowrap;font-size:44px;line-height:1.1;font-weight:700}
.cards{display:flex;min-height:134px;padding-right:40px}
.card{flex:0 1 92px;height:130px;border-radius:9px;background:#fffdf6;color:#17231d;position:relative;box-shadow:0 3px 8px #0006}
.card:not(:last-child){min-width:34px}
.card:last-child{flex-shrink:0}
.card+.card{margin-left:10px}
.card.red{color:#b3261e}
.card i{position:absolute;left:9px;top:5px;font:700 25px/1 Georgia,serif;text-align:center}
.card i span{display:block;font-size:21px;margin-top:2px}
.card em{position:absolute;right:11px;bottom:6px;font:normal 50px/1 Georgia,serif}
.card.back{background:#a8302a;border:5px solid #fffdf6}
.card.back::after{content:"";position:absolute;inset:5px;border:1.5px solid var(--gold);border-radius:3px;background:radial-gradient(circle,#fffdf6 0 9px,var(--gold) 9px 11px,transparent 11px)}
.card.new{animation:deal .35s ease-out}
@keyframes deal{from{transform:translate(60px,-40px) rotate(8deg);opacity:0}}
.rule{display:flex;align-items:center;gap:14px;color:var(--gold);font-size:14px}
.rule::before,.rule::after{content:"";flex:1;height:1px;background:var(--gold);opacity:.5}
#msg{font-size:18px;font-weight:700;color:var(--ink);text-align:center}
#msg.W{color:var(--win)}#msg.L{color:var(--lose)}
#side{background:var(--felt);border-left:2px solid var(--gold);padding:22px;display:flex;flex-direction:column;gap:14px}
#side dl{margin:0;display:grid;grid-template-columns:1fr 1fr;gap:12px}
dt{color:var(--soft);font-size:14px}
dd{margin:0;font-size:26px;font-weight:700;line-height:1.2}
#adv{border-top:1px solid var(--line);padding-top:14px}
#adv strong{display:block;font-size:34px;line-height:1.25}
#adv .hid{font-size:20px}
#adv p{min-height:1.55em}
#net{display:flex;align-items:center;gap:8px;font-size:15px}
#net::before{content:"";width:10px;height:10px;border-radius:50%;background:var(--push)}
#net.ok::before{background:var(--win)}#net.bad::before{background:var(--lose)}
#note{min-height:1.55em;text-align:center;font-size:15px;color:var(--gold)}
#rec{display:grid;grid-template-columns:repeat(4,1fr);gap:12px;padding-block:24px 40px;margin:0}
#rec dd{font-size:34px}
.off #table,.off #rec{opacity:.45}
@media(max-width:860px){#table{grid-template-columns:minmax(0,1fr)}#side{border-left:0;border-top:2px solid var(--gold)}}
@media(max-width:560px){.hand{grid-template-columns:minmax(0,1fr);gap:4px}.hand>div:first-child{display:flex;align-items:baseline;gap:12px}.hand b{font-size:32px}.card{flex-basis:70px;height:100px}.card em{font-size:34px}.cards{min-height:102px}dd{font-size:22px}#rec dd{font-size:26px}}
@media(prefers-reduced-motion:reduce){.card.new{animation:none}}
</style>
</head>
<body>
<header><h1>智慧牌桌即時數據</h1><p id="net" role="status">連線中</p></header>
<main>
<div id="table">
  <div id="play">
    <div class="hand"><div>莊家<b id="dv">–</b></div><div class="cards" id="dc"></div></div>
    <p class="rule">莊家滿 17 點停牌</p>
    <div class="hand"><div>玩家<b id="pv">–</b></div><div class="cards" id="pc"></div></div>
    <p id="msg" aria-live="polite"></p>
    <p id="note" aria-live="polite"></p>
  </div>
  <div id="side">
    <p id="mode" style="font-size:20px;font-weight:700"></p>
    <dl><div><dt>局數</dt><dd id="no">–</dd></div><div><dt>牌盒剩餘</dt><dd id="left">–</dd></div><div class="two"><dt>流水數 RC</dt><dd id="rc"></dd></div><div class="two"><dt>真數 TC</dt><dd id="tc"></dd></div></dl>
    <div id="adv"></div>
  </div>
</div>
<dl id="rec"><div><dt>勝</dt><dd id="w">–</dd></div><div><dt>負</dt><dd id="l">–</dd></div><div><dt>平手</dt><dd id="t">–</dd></div><div><dt>勝率（平手不算）</dt><dd id="rate">–</dd></div></dl>
</main>
<script>
const $=i=>document.getElementById(i),R='A23456789TJQK',S='♠♥♦♣';
const sign=(x,d=0)=>{const s=Math.abs(x).toFixed(d);return(+s==0?'':x>0?'+':'−')+s};
const pt=c=>{const r=c%13;return r==0?1:r>=9?10:r+1};
const val=h=>{const s=h.reduce((a,c)=>a+pt(c),0);return h.some(c=>c%13==0)&&s+10<=21?s+10:s};
const PH={WAIT:'等待刷牌',DEAL:'發牌中',PLAYER:'輪到玩家',DEALER:'莊家補牌'},RES={W:'玩家贏',L:'莊家贏',P:'平手'};
const WHY={'Dealer BUST':'莊家爆牌','Player BUST':'玩家爆牌','Higher total':'玩家點數較大','Dealer higher':'莊家點數較大','Same total':'點數相同','Both Blackjack':'雙方 Blackjack','Blackjack!':'Blackjack','Dealer Blackjack':'莊家 Blackjack'};
const WARN={'DUPLICATE':'這張牌已經發過了','UNKNOWN':'這張牌沒有登錄過','NO READ':'沒讀到，請再刷一次','MENU OPEN':'選單開著，先關掉才能刷牌','NO STAND':'現在不能停牌','NO UNDO':'沒有可以復原的動作','IN ROUND':'這局打完才能換模式','FULL':'牌太多了','WAIT':'正在連 Wi-Fi，請等一下'};
let had={},last='',fails=0,first=true;

function hand(id,h,key){
  const was=had[id],n=was&&was.key==key?was.n:0;had[id]={key,n:h.length};
  $(id).innerHTML=h.map((c,i)=>{
    const nw=!first&&i>=n?' new':'';
    if(c<0)return`<div class="card back${nw}" role="img" aria-label="暗牌"></div>`;
    const s=c/13|0,r=R[c%13]=='T'?'10':R[c%13];
    return`<div class="card${s==1||s==2?' red':''}${nw}" role="img" aria-label="${S[s]}${r}"><i>${r}<span>${S[s]}</span></i><em>${S[s]}</em></div>`}).join('');
}
function render(g){
  const end=g.ph=='END',two=g.mode==2,key=g.boot+':'+g.no,hole=g.d.includes(-1);
  hand('dc',g.d,key);hand('pc',g.p,key);
  $('pv').textContent=g.p.length?val(g.p):'–';
  $('dv').textContent=g.d.length?val(g.d.filter(c=>c>=0))+(hole?'+?':''):'–';
  $('msg').className=end?g.r:'';
  $('msg').textContent=end?RES[g.r]+'：'+(WHY[g.why]||g.why):PH[g.ph];
  if(g.sc!='GAME'){$('msg').className='';$('msg').textContent=g.sc=='CONNECT'?'重新連線中':'請在 ESP32 上選擇模式，或直接刷牌'}
  $('note').textContent=g.warn?WARN[g.warn]||g.warn:g.menu?'選單開著，暫停刷牌':g.shuffle?`牌盒剩 ${g.left} 張，請洗牌`:'';
  $('mode').innerHTML=`<span class="m${g.mode}"></span>`+(two?'Mode 2 跟建議':'Mode 1 隨性玩');
  $('no').textContent='#'+g.no;$('left').textContent=g.left+' 張';
  document.querySelectorAll('.two').forEach(e=>e.hidden=!two);
  if(two){$('rc').textContent=sign(g.rc);$('tc').textContent=sign(g.tc,1)}
  $('adv').innerHTML='<p class="soft">系統建議</p>'+(!two?'<strong class="hid">不顯示</strong><p>由玩家自己決定</p>'
    :!g.hint?'<strong class="hid">已隱藏</strong><p>長按 STATS 按鈕可以打開</p>'
    :g.adv?`<strong>${g.adv=='HIT'?'要牌':'停牌'}</strong><p>再要一張，爆牌機率 ${g.bust}%</p>`
    :'<strong>—</strong><p>輪到玩家時顯示</p>');
  $('w').textContent=g.w;$('l').textContent=g.l;$('t').textContent=g.t;
  $('rate').textContent=g.w+g.l?Math.round(g.w/(g.w+g.l)*100)+'%':'–';
  first=false;
}
function net(ok){
  $('net').className=ok?'ok':'bad';$('net').textContent=ok?'已連上 ESP32':'連不到 ESP32（斷線或離線模式）';
  document.body.classList.toggle('off',!ok);
}
async function poll(){
  try{
    const r=await fetch('/api/state',{cache:'no-store',signal:AbortSignal.timeout(3000)});
    if(!r.ok)throw 0;
    const t=await r.text(),g=JSON.parse(t);
    if(t!=last){render(g);last=t}
    fails=0;net(true);
  }catch(e){if(++fails>=2)net(false)}
  setTimeout(poll,500);
}
poll();
</script>
</body>
</html>
)HTML";
