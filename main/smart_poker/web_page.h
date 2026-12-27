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
:root{color-scheme:dark;--felt:#0b3626;--deep:#072519;--line:#24543f;--gold:#d8a93c;--blue:#63b3ea;--ink:#f6f1e3;--soft:#b9cbbf;--win:#7fe0a8;--lose:#ff8570;--push:#c3b1f5}
*{box-sizing:border-box;min-width:0}
body{margin:0;background:var(--felt);color:var(--ink);font:16px/1.55 "Noto Sans TC","PingFang TC","Microsoft JhengHei",system-ui,sans-serif;overflow-x:clip}
header,main,footer{max-width:1240px;margin:auto;padding-inline:max(16px,3vw)}
header{display:flex;flex-wrap:wrap;gap:4px 20px;align-items:baseline;justify-content:space-between;padding-block:20px 12px}
h1{font-size:clamp(24px,3vw,34px);line-height:1.15;margin:0}
h2{font-size:21px;line-height:1.3;margin:0 0 4px}
p{margin:0}
.soft{color:var(--soft);font-size:14px}
.m1,.m2,.m3{display:inline-block;width:18px;height:4px;border-radius:2px;vertical-align:middle;margin-right:8px;background:var(--blue)}
.m2{background:var(--gold)}.m3{background:linear-gradient(90deg,var(--ink) 7px,transparent 7px 11px,var(--ink) 11px)}

/* 牌桌 */
#table{display:grid;grid-template-columns:minmax(0,1fr) 300px;background:var(--deep);border:2px solid var(--gold);border-radius:28px;overflow:hidden}
#play{padding:22px clamp(16px,3vw,36px) 0;display:grid;gap:10px;grid-template-rows:auto auto auto 1fr}
#say{display:flex;flex-direction:column;justify-content:center;min-height:76px;padding-bottom:10px}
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
#msg{font-size:20px;font-weight:700;color:var(--ink);text-align:center}
#msg.W,#msg.L,#msg.P{color:var(--c)}
#side{background:var(--felt);border-left:2px solid var(--gold);padding:22px;display:flex;flex-direction:column;gap:14px}
#side dl{margin:0;display:grid;grid-template-columns:1fr 1fr;gap:12px}
dt{color:var(--soft);font-size:14px}
dd{margin:0;font-size:26px;font-weight:700;line-height:1.2}
#adv{border-top:1px solid var(--line);padding-top:14px}
#adv strong{display:block;font-size:34px;line-height:1.25}
#adv .hid{font-size:20px}
#adv p{min-height:1.55em}
button{font:inherit;min-height:44px;padding:6px 18px;border-radius:22px;border:1.5px solid var(--gold);background:transparent;color:var(--ink);cursor:pointer}
button:hover{background:#ffffff14}button:disabled{opacity:.5;cursor:default}
:focus-visible{outline:3px solid var(--ink);outline-offset:2px}
#stat{display:flex;flex-wrap:wrap;gap:4px 22px}#stat p{display:flex;align-items:center;gap:8px;font-size:15px}
#stat p::before{content:"";width:10px;height:10px;border-radius:50%;background:var(--soft)}
#stat p.ok::before{background:var(--win)}#stat p.bad::before{background:var(--lose)}#stat p.busy::before{background:var(--gold)}
section{border-top:1px solid var(--line);padding-block:26px}
.two{display:grid;grid-template-columns:minmax(0,1.55fr) minmax(0,1fr);gap:16px}
.two>div{background:var(--deep);border:1px solid var(--line);border-radius:14px;padding:18px 20px}
.key{display:flex;flex-wrap:wrap;gap:8px;margin:12px 0 10px}.key b{font-size:22px;line-height:1.2;margin-left:8px}
.key button{border-color:var(--line);background:var(--felt)}.key button:hover{border-color:var(--soft)}
.key [aria-pressed=false]{background:transparent;border-style:dashed;color:var(--soft);text-decoration:line-through}.key [aria-pressed=false] span{background:var(--soft)}
.plot{position:relative}svg{display:block;width:100%;height:240px}svg text{fill:var(--soft);font-size:13px}
.tip{position:absolute;top:4px;pointer-events:none;background:var(--felt);border:1px solid var(--gold);border-radius:8px;padding:6px 10px;font-size:14px;white-space:nowrap}
.res{margin-top:16px}.res p{display:flex;justify-content:space-between;gap:10px;flex-wrap:wrap}
.bar{display:flex;gap:2px;margin:6px 0 4px;height:28px}
.bar span{border-radius:4px;color:#0a1a12;font-weight:700;font-size:14px;line-height:28px;padding-left:8px;white-space:nowrap;overflow:hidden}
.W{--c:var(--win)}.L{--c:var(--lose)}.P{--c:var(--push)}.Y{--c:#f7d85c}.N{--c:#8b9d93}.bar span,.dot{background:var(--c)}.num{color:var(--c);font-weight:700}
.dot{display:inline-block;width:10px;height:10px;border-radius:50%;margin-right:6px}
.top{display:flex;flex-wrap:wrap;gap:10px 20px;align-items:center;justify-content:space-between;margin-bottom:12px}
#scroll{max-height:430px;overflow:auto;border:1px solid var(--line);border-radius:12px;background:var(--deep)}
table{width:100%;border-collapse:collapse;font-variant-numeric:tabular-nums}
th{position:sticky;top:0;background:#0f4231;font-weight:400;color:var(--soft);font-size:14px;text-align:left}
th,td{padding:9px 14px;border-bottom:1px solid var(--line);white-space:nowrap}td.red,td .red{color:#ff9a8a}
#none{padding:28px;text-align:center;color:var(--soft)}
#note{text-align:center;font-size:15px;color:var(--gold)}
#rec{display:grid;grid-template-columns:repeat(5,1fr);gap:12px;padding-block:20px 26px;margin:0}
#rec div{background:var(--deep);border:1px solid var(--line);border-radius:14px;padding:12px 18px 14px}
#rec dd{font-size:40px;font-variant-numeric:tabular-nums}#rec :is(.W,.L,.P)>*{color:var(--c)}
.off #table,.off #rec{opacity:.45}
@media(max-width:860px){#table,section.two{grid-template-columns:minmax(0,1fr)}#side{border-left:0;border-top:2px solid var(--gold)}}
@media(max-width:560px){.two>div{padding:14px 12px}#rec{grid-template-columns:repeat(6,1fr);gap:8px}#rec div{grid-column:span 2;padding:8px 12px 10px}#rec .all{grid-column:span 3;order:-1}th,td{padding:8px 10px;font-size:14px}.hand{grid-template-columns:minmax(0,1fr);gap:4px}.hand>div:first-child{display:flex;align-items:baseline;gap:12px}.hand b{font-size:32px}.card{flex-basis:70px;height:100px}.card em{font-size:34px}.cards{min-height:102px}dd{font-size:22px}#rec dd{font-size:30px}}
@media(prefers-reduced-motion:reduce){.card.new{animation:none}}
</style>
</head>
<body>
<header><h1>智慧牌桌即時數據</h1><div id="stat" role="status"><p id="net">連線中</p><p id="nt">Notion</p></div></header>
<main>
<div id="table">
  <div id="play">
    <div class="hand"><div>莊家<b id="dv">–</b></div><div class="cards" id="dc"></div></div>
    <p class="rule">莊家滿 17 點停牌</p>
    <div class="hand"><div>玩家<b id="pv">–</b></div><div class="cards" id="pc"></div></div>
    <div id="say"><p id="msg" aria-live="polite"></p><p id="note" aria-live="polite"></p></div>
  </div>
  <div id="side">
    <p id="mode" style="font-size:20px;font-weight:700"></p>
    <dl><div><dt>局數</dt><dd id="no">–</dd></div><div><dt>牌盒剩餘</dt><dd id="left">–</dd></div><div class="m2o"><dt>流水數 RC</dt><dd id="rc"></dd></div><div class="m2o"><dt>真數 TC</dt><dd id="tc"></dd></div></dl>
    <div id="adv"></div>
  </div>
</div>
<dl id="rec"><div class="all"><dt>總局數</dt><dd id="n">–</dd></div><div class="W"><dt>勝</dt><dd id="w">–</dd></div><div class="L"><dt>負</dt><dd id="l">–</dd></div><div class="P"><dt>平手</dt><dd id="t">–</dd></div><div class="all"><dt>勝率（平手不算）</dt><dd id="rate">–</dd></div></dl>
<section class="two">
  <div>
    <h2>累積勝率比較</h2>
    <p class="soft">勝率＝勝 ÷（勝＋負），平手不算。橫軸是該類玩到第幾局。<br>按名稱可以顯示或隱藏那條線。</p>
    <div class="key" id="k1"><button aria-pressed="true"></button><button aria-pressed="true"></button><button aria-pressed="true"></button></div>
    <div class="plot"><svg id="c1" role="img" aria-label="一般模式、跟隨提示、偏離提示的累積勝率折線圖，逐局資料見下方表格"></svg></div>
  </div>
  <div>
    <h2>勝負比例</h2>
    <p class="soft"><span class="dot W"></span>勝　<span class="dot L"></span>負　<span class="dot P"></span>平手</p>
    <div id="res"></div>
    <p class="soft" style="margin-top:16px">提示模式分成兩類：整局都跟提示一樣是「跟隨提示」，有一次不同就是「偏離提示」。不用決定的局（例如直接 Blackjack）算跟隨。</p>
  </div>
</section>
<section>
  <div class="top"><div><h2>歷史紀錄</h2><p class="soft" id="cnt"></p><p class="soft">時間（時:分:秒）是這局確定、寫入紀錄的那一刻。<br>跟隨次數＝跟提示一樣的次數 / 決定次數：<span class="num W">全部跟隨</span>、<span class="num Y">部分跟隨</span>、<span class="num L">完全沒跟</span>、<span class="num N">0 / 0 不用決定</span>。</p></div><button id="load">從 Notion 載入歷史紀錄</button></div>
  <div id="scroll" tabindex="0"><table><thead><tr><th>局</th><th>時間</th><th>模式</th><th>玩家</th><th>莊家</th><th>結果</th><th>跟隨次數</th><th>Notion</th></tr></thead><tbody id="log"></tbody></table><p id="none"></p></div>
</section>
</main>
<script>
const $=i=>document.getElementById(i),R='A23456789TJQK',S='♠♥♦♣';
const sign=(x,d=0)=>{const s=Math.abs(x).toFixed(d);return(+s==0?'':x>0?'+':'−')+s};
const pt=c=>{const r=c%13;return r==0?1:r>=9?10:r+1};
const val=h=>{const s=h.reduce((a,c)=>a+pt(c),0);return h.some(c=>c%13==0)&&s+10<=21?s+10:s};
const PH={WAIT:'等待刷牌',DEAL:'發牌中',PLAYER:'輪到玩家',DEALER:'莊家補牌'},RES={W:'玩家贏',L:'莊家贏',P:'平手'};
const WHY={'Dealer BUST':'莊家爆牌','Player BUST':'玩家爆牌','Higher total':'玩家點數較大','Dealer higher':'莊家點數較大','Same total':'點數相同','Both Blackjack':'雙方 Blackjack','Blackjack!':'Blackjack','Dealer Blackjack':'莊家 Blackjack'};
const WARN={'DUPLICATE':'這張牌已經發過了','UNKNOWN':'這張牌沒有登錄過','NO READ':'沒讀到，請再刷一次','MENU OPEN':'選單開著，先關掉才能刷牌','NO STAND':'現在不能停牌','NO UNDO':'沒有可以復原的動作','IN ROUND':'這局打完才能換模式','FULL':'牌太多了','WAIT':'正在連 Wi-Fi，請等一下'};
const MN=['','一般模式','提示模式'],KN=['','一般模式','跟隨提示','偏離提示'],KS=[1,2,3];   // KN：畫圖用的三類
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
  $('mode').innerHTML=`<span class="m${g.mode}"></span>`+MN[g.mode];
  $('no').textContent='#'+g.no;$('left').textContent=g.left+' 張';
  document.querySelectorAll('.m2o').forEach(e=>e.hidden=!two);
  if(two){$('rc').textContent=sign(g.rc);$('tc').textContent=sign(g.tc,1)}
  $('adv').innerHTML='<p class="soft">系統建議</p>'+(!two?'<strong class="hid">不顯示</strong><p>由玩家自己決定</p>'
    :!g.hint?'<strong class="hid">已隱藏</strong><p>長按 STATS 按鈕可以打開</p>'
    :g.adv?`<strong>${g.adv=='HIT'?'要牌':'停牌'}</strong><p>再要一張，爆牌機率 ${g.bust}%</p>`
    :'<strong>—</strong><p>輪到玩家時顯示</p>');
  $('n').textContent=g.w+g.l+g.t;$('w').textContent=g.w;$('l').textContent=g.l;$('t').textContent=g.t;
  $('rate').textContent=g.w+g.l?Math.round(g.w/(g.w+g.l)*100)+'%':'–';
  first=false;
}

/* ===== 每局紀錄：ESP32 這次的＋從 Notion 載入的 ===== */
const GOLD='#d8a93c',BLUE='#63b3ea',UP=['未上傳','排隊中','上傳中','已存','沒存到'],pct=(a,b)=>b?Math.round(a/b*100)+'%':'—';
let now=[],old=[],all=[],ver=null,hist='idle';
function parse(l,up){const[v,id,t,n,m,p,d,r,why,same,dec]=l.split('|');return{id,t:+t,n:+n,m:+m,p:p.split(',').map(Number),d:d.split(',').map(Number),r,why,same:+same,dec:+dec,up,k:m==1?1:+same<+dec?3:2}}
const cards=h=>h.map(c=>{const s=c/13|0,x=S[s]+'\uFE0E'+(R[c%13]=='T'?'10':R[c%13]);return s==1||s==2?`<span class="red">${x}</span>`:x}).join(' ')+`（${val(h)}）`;
const when=t=>{if(!t)return'—';const d=new Date(t*1e3),z=x=>String(x).padStart(2,'0');return`${d.getMonth()+1}/${d.getDate()} ${z(d.getHours())}:${z(d.getMinutes())}:${z(d.getSeconds())}`};
function merge(){
  const ids=new Set(now.map(x=>x.id)),seen=new Set();
  all=old.filter(x=>!ids.has(x.id)&&!seen.has(x.id)&&seen.add(x.id)).sort((a,b)=>a.t-b.t).concat(now);
  const st=KS.map(m=>{const g=all.filter(x=>x.k==m),n=k=>g.filter(x=>x.r==k).length;return{n:g.length,W:n('W'),L:n('L'),P:n('P')}});
  st.forEach((s,i)=>key[i].innerHTML=`<span class="m${i+1}"></span>${KN[i+1]}<b>${pct(s.W,s.W+s.L)}</b>`);
  $('res').innerHTML=st.map((s,i)=>`<div class="res"><p><span><span class="m${i+1}"></span>${KN[i+1]}</span><span class="soft">${s.n?`${s.n} 局：<span class="num W">${s.W} 勝</span> <span class="num L">${s.L} 負</span> <span class="num P">${s.P} 平手</span>`:'還沒有紀錄'}</span></p>${s.n?`<div class="bar">${['W','L','P'].filter(k=>s[k]).map(k=>`<span class="${k}" style="flex:${s[k]} 0 0">${s[k]/s.n>.1?s[k]:''}</span>`).join('')}</div>`:''}</div>`).join('');
  $('cnt').textContent=all.length?`共 ${all.length} 局${old.length?`，其中 ${all.length-now.length} 局從 Notion 載入`:''}`:'';
  $('none').textContent=all.length?'':'還沒有紀錄。玩完一局，按 YES 或刷下一局的牌就會出現在這裡。';
  $('log').innerHTML=[...all].reverse().map(x=>`<tr><td>#${x.n}</td><td>${when(x.t)}</td><td><span class="m${x.k}"></span>${KN[x.k]}</td><td>${cards(x.p)}</td><td>${cards(x.d)}</td><td><span class="num ${x.r}">${{W:'勝',L:'負',P:'平手'}[x.r]}</span>，${WHY[x.why]||x.why}</td><td class="num ${!x.dec?'N':!x.same?'L':x.same<x.dec?'Y':'W'}">${x.same} / ${x.dec}</td><td${x.up==4?' class="red"':''}>${UP[x.up]}</td></tr>`).join('');
  drawChart();
}
// 按名稱開關那條線；全部關掉就全部重新打開。橫軸只看還開著的線
const key=[...$('k1').children],on=[true,true,true];
key.forEach((b,i)=>b.onclick=()=>{on[i]=!on[i];if(!on.includes(true))on.fill(true);key.forEach((k,j)=>k.setAttribute('aria-pressed',on[j]));drawChart()});
let drawChart;
function chart(id,get){
  const svg=$(id),tip=document.createElement('div');tip.className='tip';tip.hidden=true;svg.after(tip);
  let hover=null;
  const draw=()=>{
    const{series,lo,hi,ticks,fmt,xname,xmax}=get(),W=svg.clientWidth,H=svg.clientHeight,L=44,T=10,B=26,RT=12;if(!W)return;
    const X=v=>L+(v-xmax[0])/Math.max(1,xmax[1]-xmax[0])*(W-L-RT),Y=v=>T+(hi-v)/(hi-lo)*(H-T-B);
    let o=ticks.map(t=>`<line x1="${L}" x2="${W-RT}" y1="${Y(t)}" y2="${Y(t)}" stroke="${t==0&&lo<0?'#5d8674':'#24543f'}"/><text x="${L-8}" y="${Y(t)+4}" text-anchor="end">${fmt(t)}</text>`).join('');
    const len=xmax[1]-xmax[0],st=len<8?1:Math.ceil(len/30)*5;
    for(let x=Math.ceil(xmax[0]/st)*st;x<=xmax[1];x+=st)o+=`<text x="${X(x)}" y="${H-6}" text-anchor="middle">${x}</text>`;
    for(const s of series){if(!s.pts.length)continue;const e=s.pts.at(-1);
      o+=`<polyline points="${s.pts.map(p=>X(p[0])+','+Y(p[1])).join(' ')}" fill="none" stroke="${s.c}" stroke-width="2.5"${s.k==3?' stroke-dasharray="7 5"':''} stroke-linejoin="round" stroke-linecap="round"/><circle cx="${X(e[0])}" cy="${Y(e[1])}" r="5" fill="${s.c}" stroke="#072519" stroke-width="2"/>`}
    tip.hidden=hover==null;
    if(hover!=null){
      const v=Math.round(Math.min(xmax[1],Math.max(xmax[0],xmax[0]+(hover-L)/(W-L-RT)*(xmax[1]-xmax[0]))));
      o+=`<line x1="${X(v)}" x2="${X(v)}" y1="${T}" y2="${H-B}" stroke="#b9cbbf"/>`;
      tip.innerHTML=`${xname(v)}<br>`+series.map(s=>{const p=s.pts.find(q=>q[0]==v);return p?`<span class="m${s.k}"></span>${s.n} ${fmt(p[1],1)}`:''}).filter(Boolean).join('<br>');
      tip.style.left=Math.max(0,Math.min(W-tip.offsetWidth,X(v)+(X(v)>W/2?-tip.offsetWidth-12:12)))+'px';
    }
    svg.innerHTML=o;
  };
  svg.onpointermove=svg.onpointerdown=e=>{hover=e.clientX-svg.getBoundingClientRect().left;draw()};
  svg.onpointerleave=()=>{hover=null;draw()};
  const ro=new ResizeObserver(draw);ro.observe(svg);drawChart=draw;
}
chart('c1',()=>{
  const line=m=>{let w=0,n=0;const pts=[];all.filter(x=>x.k==m).forEach((x,i)=>{if(x.r!='P')n++;if(x.r=='W')w++;if(n)pts.push([i+1,w/n*100])});return pts};
  const series=KS.filter(k=>on[k-1]).map(k=>({k,n:KN[k],c:['',BLUE,GOLD,'#f6f1e3'][k],pts:line(k)}));
  return{series,lo:0,hi:100,ticks:[0,25,50,75,100],fmt:v=>Math.round(v)+'%',xname:v=>`第 ${v} 局`,xmax:[1,Math.max(2,...series.map(s=>s.pts.at(-1)?.[0]||0))]}});
const NT={unset:['','Notion 沒有設定'],checking:['busy','正在連 Notion'],ok:['ok','已連上 Notion'],nonet:['bad','連不到 Notion（沒有外網？）'],badkey:['bad','Notion 金鑰不對'],noaccess:['bad','Notion 資料庫沒有分享給這個連線'],error:['bad','Notion 回應錯誤']};
function notion(g){
  const x=now.at(-1);let[c,t]=NT[g.notion];
  if(x&&(x.up==1||x.up==2)){c='busy';t=`Notion：第 ${x.n} 局上傳中`}
  else if(x&&x.up==3&&g.notion=='ok')t=`Notion：第 ${x.n} 局已存`;
  else if(x&&x.up==4){c='bad';t+=`，第 ${x.n} 局沒存到`}
  $('nt').className=c;$('nt').textContent=t;
  $('load').disabled=g.hist=='loading'||g.notion=='unset';
  $('load').textContent=g.hist=='loading'?'載入中':hist=='failed'?'載入失敗，再試一次':'從 Notion 載入歷史紀錄';
}
const get=async u=>{const r=await fetch(u,{cache:'no-store',signal:AbortSignal.timeout(8000)});if(!r.ok)throw 0;return r.json()};
async function sync(g){
  const v=g.boot+':'+g.ver;
  if(v!=ver){now=(await get('/api/log')).map(x=>parse(...x));ver=v;merge()}
  if(g.hist!=hist){if(g.hist=='done'){old=(await get('/api/history')).map(x=>parse(x,3));merge()}hist=g.hist}
  notion(g);
}
$('load').onclick=async()=>{$('load').disabled=true;try{await fetch('/api/history',{method:'POST'})}catch(e){}};
merge();

function net(ok){
  if(!ok){$('nt').className='';$('nt').textContent='Notion 狀態不明'}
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
    await sync(g);
  }catch(e){if(++fails>=2)net(false)}
  setTimeout(poll,500);
}
poll();
</script>
</body>
</html>
)HTML";
