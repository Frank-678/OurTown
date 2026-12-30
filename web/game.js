'use strict';
(() => {
const $=s=>document.querySelector(s), dialog=$('dialog');
const esc=value=>String(value).replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
const demo={practice:true,seats:[['小麦',1,2],['阿蓝',1,2],['大橘',2,5]].map(([name,team,hp])=>({name,team,hp,agree:true,auto:true}))};
const id=i=>String.fromCharCode(65+i), idx=k=>k.charCodeAt(0)-65;
const key='our-town.offline.v3';
let config, state, send, list=false, log=[], steps=[], timer;
const name=k=>config.seats[idx(k)].name;
const who=k=>esc(name(k));
const team=k=>k.slice(1)+' 队';
const get=k=>state.players.find(p=>p.id===k), actor=()=>get(state.actor);
const ground={tower:['tower:1:outside','tower:1:inside','tower:2','tower:3'],church:['church'],arena:['arena']};
const labels={tower:'中心塔','tower:1:outside':'塔外','tower:1:inside':'塔内一层','tower:2':'塔二层','tower:3':'塔顶三层',church:'教堂',arena:'竞技场'};
const suffix={inside:'屋内',outside:'门外',roof:'屋顶'};
const title=k=>labels[k]||name(k)+'家';
const place=k=>labels[k]||title(k[0])+' · '+suffix[k.split(':')[1]];
const nodes=k=>ground[k]||Object.keys(suffix).map(s=>k+':'+s);
const sites=()=>[...state.players.map(p=>p.id),...Object.keys(ground)];
const doors={open:'门开着',closed:'门关着',destroyed:'门已毁',locked:'门已锁'};
const item=s=>s.replace(/knife(#\d+):flying/,'飞刀$1').replace(/knife(#\d+):normal/,'小刀$1')
  .replace(/bullet(#\d+):ap/i,'穿甲弹$1').replace(/bullet(#\d+):normal/,'普通弹$1')
  .replace('gun','枪').replace('[]','[空]').replace('normal','普').replace('normal','普').replace(/ap/gi,'穿').replace('wand','魔杖');
const inventory=bag=>bag.length?bag.map(item).join('、'):'空手';
const aim=p=>p.aim?'瞄准 '+esc(place(p.aim.at))+' #'+p.aim.id+({door:' · 穿门',window:' · 穿窗'}[p.aim.via]||''):'';
const status=p=>p.absent?'缺席':p.dq?'取消资格':!p.alive?'倒下':p.s?'眩晕 '+p.s:'';
const hp=p=>`<span class="hp"><b aria-hidden="true">♥</b> <span aria-label="生命">${p.hp}</span></span>`;
const icon=k=>`<i>${art.icon(k)}</i>`;
const btn=(go,html,cls='',param='')=>`<button type="button" class="${cls}" data-go="${go}" data-val="${esc(param)}">${html}</button>`;
const chip=(k,label)=>`<span class="mark" style="background:${art.paints[idx(k)%6]}">${label||k}</span>`;
const select=(key,label,pairs,preferred)=>`<label>${esc(label)}<select id="${key}">${pairs.map(([v,l])=>`<option value="${esc(v)}"${v===preferred?' selected':''}>${esc(l)}</option>`).join('')}</select></label>`;
const players=()=>state.players.map(p=>[p.id,p.id+' · '+name(p.id)]);
const classic=[['small-knife','小刀一把'],['rush-home','冲进你家'],['pants','把你裤衩'],['finish','把你咔嚓']];
const hands=[['rock','石头'],['scissors','剪刀'],['paper','布']];
function message(s){
  clearTimeout(timer);$('#toast').textContent=s;
  timer=setTimeout(()=>$('#toast').textContent='',3400);
}
function error(s){
  if(dialog.open)$('#err').textContent=s;
  else message(s);
}
function explain(s){
  if(/eligible opponent/.test(s))return '只有具备资格的其他阵营玩家可以抢举报。';
  if(/not available|no active/i.test(s))return '这一步目前不能执行。';
  if(/Choose peace/.test(s))return '第三次祈祷需要当场选择效果。';
  if(/Choose admit/.test(s))return "被举报者请先选择认错或反抗。";
  if(/not alive|ineligible/.test(s))return '该玩家没有资格参与本次操作。';
  if(/jump-only/.test(s))return '这一步需要选择「跳跃」。';
  if(/ordinary movement/.test(s))return '这段路请用「移动」。';
  if(/jump edge/.test(s))return '这两个地点之间没有跳跃路线。';
  if(/marked/i.test(s))return '合法动作不能标为故意违规，请取消勾选。';
  if(/not currently executable/.test(s))return '这次不能使用该招式，仍可选择其他动作。';
  if(/same person|yourself|self-report/i.test(s))return '不能举报自己。';
  if(/Unknown action|Usage:|parameter|identifier/i.test(s))return '请检查动作、编号及参数。'+s;
  return '输入未生效。'+s;
}
function modal(text,html,focus){
  $('#title').textContent=text;$('#body').innerHTML=html;$('#err').textContent='';
  if(!dialog.open)dialog.showModal();
  dialog.scrollTop=0;
  (focus?$(focus):$('.heading button')).focus({preventScroll:true});
}
function openMatch(c,actions=[]){
  const spec=c.seats.map((s,i)=>`${id(i)}:T${s.team}:${s.hp}:${s.auto?'on':'off'}`).join(',');
  const r=send('new '+spec+' '+c.seats.map(s=>+s.agree).join(''));
  if(!r.state)throw Error(r.error);
  config=c;state=r.state;steps=[];log=[];
  for(const step of actions)if(!apply(step,true))throw Error('无法重放存档');
  list=c.seats.length>4;
}
function save(){
  try{
    localStorage.setItem(key,JSON.stringify({config,steps}));
    $('#save').textContent='✓ 进度已保存在本机';
  }catch{$('#save').textContent='本次进度仅在当前页面有效'}
}
const rites=['未跪拜','已跪拜','已祈祷一次','已祈祷两次'];
function changes(before,after){
  const parts=[];
  if(after.peace>before.peace)parts.push('夜不闭户，路不拾遗 · '+after.peace+' 回合');
  if(after.rain>before.rain)parts.push('淫雨霏霏，连月不开 · '+after.rain+' 回合');
  if(before.peace&&!after.peace)parts.push('夜不闭户结束');
  if(before.rain&&!after.rain)parts.push('淫雨霏霏结束');
  after.players.forEach((p,i)=>{
    const q=before.players[i],n=name(p.id);
    if(p.prayer!==q.prayer&&p.prayer)parts.push(n+rites[p.prayer]);
    if(p.at!==q.at)parts.push(n+' → '+place(p.at));
    if(p.door!==q.door)parts.push(n+'家'+doors[p.door]);
    if(p.window!==q.window)parts.push(n+'家窗户已毁');
    for(const [field,label] of [['hp','生命'],['s','眩晕'],['v','违规'],['cult','修炼']])
      if(p[field]!==q[field])parts.push(n+label+' '+q[field]+' → '+p[field]);
    if(p.dq&&!q.dq)parts.push(n+' 被取消资格');
    if(String(p.bag)!==String(q.bag))parts.push(n+' · '+inventory(p.bag));
    if(p.aim?.at!==q.aim?.at||p.aim?.id!==q.aim?.id)
      parts.push(n+(p.aim?' 瞄准 '+place(p.aim.at):' 取消瞄准'));
  });
  return parts.join('，');
}
const verdict={kept:'有意违规的允许效果保留，记 1 次违规',callback:'上一步回滚，违规者跳过行动',dq:'第三次违规，立即取消资格',
  'false-report':'误报，举报人扣半血',judged:'裁决完成',retained:'保留行动权'};
function apply(step,replay=false){
  const r=send(step.cmd);
  if(!r.state){if(!replay)error(explain(r.error));return false}
  const details=changes(state,r.state);
  const rps=state.rps;
  let result=verdict[r.kind]||'';
  if(r.kind==='false-report'){
    const filer=rps?.offer?rps.from:step.cmd.split(' ')[1];
    result='误报，最初举报的 '+name(filer)+' 扣 0.5 血';
  }
  if(r.ruling){
    const accused=name(rps.to),reporter=name(rps.from);
    const next=r.state.winner?'对局结束':r.state.actor?name(r.state.actor)+' 重新行动':'重新定当锤';
    result={
      admit:accused+' 认错，撤销违规动作，扣 1 血',
      forfeit:accused+' 弃赛，有意违规判负，撤销动作并扣 2.5 血',
      reporter:reporter+' 赢得点杀，撤销违规动作，'+accused+' 扣 2.5 血',
      'accused-kept':accused+' 赢得点杀，允许的效果保留，'+reporter+' 扣 0.5 血',
      accused:accused+' 赢得点杀，违规效果撤销，'+reporter+' 扣 0.5 血'
    }[r.ruling]+'。'+accused+' 记 1 次违规。'+next;
  }
  log.push({turn:state.turn,label:step.label,ruling:r.ruling||r.kind==='kept'||r.kind==='callback'||r.kind==='false-report'||r.kind==='dq'?result:'',detail:[result,details].filter(Boolean).join('。')});
  steps.push(step);state=r.state;
  if(!replay){
    dialog.close();save();render(true);
    message([step.label,result||details].filter(Boolean).join(' · ').slice(0,90));
  }
  return true;
}
function entries(all){
  return (all?log:log.slice(-3)).slice().reverse().map(e=>`<div class="entry"><span>第 ${e.turn} 把</span><div>${esc(e.label)}<small>${esc(e.detail)}</small></div></div>`).join('')||
    '<div class="entry"><span>开局</span>玩家已各自回家，魔杖在塔顶三层。</div>';
}
function draw(){
  const many=state.players.length>4,asList=list||many;
  $('#mode').textContent=config.practice?'练习局':'正式局';
  $('#mode').classList.toggle('formal',!config.practice);
  $('#switch').hidden=many;$('#switch').style.display=many?'none':'';
  $('#switch').innerHTML=asList?icon('map')+'小镇地图':icon('list')+'地点列表';
  const map=$('#map');map.classList.toggle('asList',asList);map.classList.toggle('rain',!!state.rain);
  const coords=[[178,200],[623,200],...(state.players.length===4?[[308,420],[488,420]]:[[400,422]])].slice(0,state.players.length);
  coords.push([400,215],[635,378],[159,374]);
  const tiles=sites().map((k,i)=>{
    const inside=nodes(k);
    const ps=state.players.filter(p=>p.alive&&inside.includes(p.at));
    const pile=inside.flatMap(l=>state.ground[l]||[]);
    const info=[ps.map(p=>name(p.id)).join('、')||'无人',pile.map(item).join('、')].filter(Boolean).join(' · ');
    const picture=art.site(k,i,['open','destroyed'].includes(get(k)?.door));
    if(asList)return btn('site',picture+`<span>${esc(title(k))}<small>${esc(info)}</small></span>`,'',k);
    const [x,y]=coords[i];
    return `<button class="site" style="left:${x/8}%;top:${y/5.5}%" data-go="site" data-val="${k}" aria-label="${esc(title(k)+'，'+info)}">
      ${picture}<span class="sign">${esc(title(k))}</span><span class="pin">${ps.map(p=>chip(p.id)).join('')}${pile.length?'<span class="mark">★</span>':''}</span></button>`;
  }).join('');
  map.innerHTML=asList?'<div class="sites">'+tiles+'</div>':art.island+tiles;
}
function site(k){
  const p=get(k),active=state.actor&&!state.winner&&!state.rps;
  let html=p?`<p>${doors[p.door]} · ${p.window==='intact'?'窗户完好':'窗户已毁'}</p>`:'';
  html+=nodes(k).map(l=>{
    const ps=state.players.filter(v=>v.at===l&&v.alive).map(v=>who(v.id)).join('、')||'无人';
    const pile=state.ground[l];
    const actions=active?`<div class="chips">${['move','jump','aim'].map(a=>btn('action',actionsById[a][1],'',a+' '+l)).join('')}${pile&&actor().at===l?btn('action','捡起全部','','pickup'):''}</div>`:'';
    return `<div class="info section"><b>${esc(place(l))}</b> · ${ps}${pile?'<br>地上有 '+esc(inventory(pile)):''}${actions}</div>`;
  }).join('');
  if(k==='church'){
    html+='<p class="section">跪拜后祈祷三次，第三次直接选择效果。</p>';
    if(active)html+=`<div class="chips">${btn('action','跪拜','','kneel')}${btn('action','祈祷','','pray')}</div>`;
  }
  if(active&&config.practice){
    const direct=[];
    for(const loc of nodes(k)){
      for(const verb of ['move','jump']){
        const result=send('try '+verb+' '+loc);
        if(result.kind!=='ok')continue;
        const landing=result.state.players.find(v=>v.id===state.actor).at;
        const summary=actionsById[verb][1]+'到'+place(landing);
        if(!direct.includes(summary))direct.push(summary);
      }
    }
    html+=`<p class="section">${direct.length?'这一步可直接'+esc(direct.join('，或'))+'。':'这里没有一步可达的新落点。'}</p>`;
  }
  if(active&&p)html+=`<div class="chips section">${['open','close','lock'].map(a=>btn('action',actionsById[a][1],'',a+' '+k)).join('')}</div>`;
  if(!active)html+='<p class="section">取得行动权后，可在这里选择落点和目标。</p>';
  modal(title(k),html);
}
function person(p,i){
  const desc=[place(p.at),status(p)].filter(Boolean).join(' · ');
  return btn('winner',art.face(i)+`<span class="grow">${who(p.id)}<span class="team">${p.id} · ${team(p.team)}</span><small>${esc(desc)}</small></span>${hp(p)}${icon('arrow')}`,'person',p.id);
}
function profile(p){
  return `<div class="profile">${art.face(idx(p.id))}<div><b>${p.id} · ${who(p.id)}</b>　${hp(p)}<br><small>${team(p.team)} · ${esc(place(p.at))} ${status(p)}</small></div></div>`;
}
function playerInfo(){
  modal('全员状态','<div class="stack">'+state.players.map(p=>`<div class="info">${profile(p)}
    <div>${esc(inventory(p.bag))} ${aim(p)}</div><small>眩晕 ${p.s} · 耐受 ${p.m} · 修炼 ${p.cult} · ${rites[p.prayer]} · 违规 ${p.v}/3<br>自家${doors[p.door]} · ${p.window==='intact'?'窗户完好':'窗户已毁'}</small></div>`).join('')+'</div>');
}

const groups=[['move','移动和跳跃'],['door','门和锁'],['bag','物品和装备'],['combat','近身和控制'],['aim','瞄准和射击'],['star','特殊行动']];
// Only syntax and explanatory text live here. The referee decides what happens.
const actionsById={
  move:[0,'移动','开放的地面可以一步走到。目的地门关着时，从远处走过去会停在门外。','at'],
  jump:[0,'跳跃','屋顶跳到门外、塔二层跳到塔外、塔顶跳屋顶。塔顶直跳塔内一层要扣 1 血。','at'],
  up:[0,'上楼','从屋内上屋顶，或在塔内上升一层。'],down:[0,'下楼','从屋顶回屋，或在塔内下降一层。'],
  in:[0,'进屋或进塔','从门外走进去。门关着时直接穿门会违规。'],out:[0,'出门或出塔','从屋内或塔内一层走到门外。'],
  open:[1,'开门','站在门内或门外。锁着的门只能从里面打开。','house'],
  close:[1,'关门','站在门内或门外，把开着的门关上。','house'],
  lock:[1,'上锁','只能锁已经关上的门。','house'],
  takeKnife:[2,'取刀','连续取刀，第一把普通，第二把强制飞刀，往后自选。自己做别的动作就断连。','reward','get knife'],
  gun:[2,'取枪','得到一把空枪，最多装两发。','','get gun'],
  bullet:[2,'取子弹','得到一发普通弹。','','get bullet'],
  convert:[2,'转换刀型','用一步把普通刀变飞刀，或把飞刀变回普通刀。','blade'],
  combine:[2,'合成穿甲弹','两发不同的未装填普通弹合成一发穿甲弹。','bullet bullet2'],
  load:[2,'上膛','一次装一发，不能卸下。只给正在瞄准的枪装弹才保留瞄准。','gun bullet'],
  pickup:[2,'捡起全部','一次捡起当前位置的全部物品。'],
  drop:[2,'丢弃物品','勾选一件或多件，放到当前地点。','drop'],
  steal:[2,'偷取物品','从同一地点的其他玩家身上取走一件物品。','target other'],
  knife:[3,'出刀','普通刀让同地点的其他玩家各扣 1 血，包括队友。','blade'],
  self:[3,'自伤','用普通刀让自己扣 1 血。','blade'],
  suplex:[3,'背摔','必须空手。同地点的其他玩家各受到 2 点眩晕。'],
  pull:[3,'拉下','将正上方一层的玩家拉下来，造成 1 点眩晕。','target'],
  wake:[3,'清醒','眩晕时，每赢一把只能消去 1 点眩晕。'],
  aim:[4,'瞄准','站在屋外瞄准一个地点，不能瞄准正上方或正下方。飞刀还要求等高。','weapon at via'],
  fire:[4,'开枪','消耗一发，仍瞄准原地。射入房子要指定穿门或穿窗。','gun ammo via'],
  throw:[4,'掷飞刀','飞刀掷出后落在目标地点。','blade'],
  kneel:[5,'跪拜','在教堂跪拜，准备接下来的三次祈祷。'],
  pray:[5,'祈祷','前两次选择继续祈祷，第三次当场选择效果。也可以在任何位置直接申报第三次祈祷。','spell'],
  cultivate:[5,'魔杖修炼','持有魔杖，首次修炼选刀型，第三次加 1 血。','cult'],
  dog:[5,'关门打狗','房主在自家屋内，其他人从门外开门，房主紧接着赢可与开门者换位并关门。队友也可以。'],
  fly:[5,'飞行','关门打狗后紧接着再赢，可飞到任意地点。','at']
};
function catalogue(group=''){
  const all=group==='';
  modal(all?'全部动作':groups[group][1],`<div class="stack">
    <input type="search" id="find" placeholder="搜索动作，如 取刀、瞄准、move" aria-label="搜索动作">
    <div id="choices" class="stack"></div>${all?btn('action','直接输入动作','','raw'):btn('catalog','查看全部动作')}</div>`,all?'#find':null);
  const filter=()=>{
    const q=$('#find').value.toLowerCase().trim();
    $('#choices').innerHTML=Object.entries(actionsById)
      .filter(([k,[g,l,s,,verb]])=>(q||all||g==group)&&[k,l,s,verb].join(' ').toLowerCase().includes(q))
      .map(([k,[,l,s]])=>btn('action',`<span>${l}<small>${s}</small></span>${icon('arrow')}`,'choice',k)).join('')||'没有匹配的动作。';
  };
  $('#find').oninput=filter;filter();
}
function fields(key,pick){
  const a=actor(),others=players().filter(([k])=>k!==a.id);
  const mode=[['normal','普通刀'],['flying','飞刀']];
  const available=(p,reg)=>p.bag.filter(x=>reg.test(x)).map(x=>[x.match(/#\d+/)[0],item(x)]);
  const items=(label,reg,p=a,n=0)=>{
    const pairs=available(p,reg),aimed='#'+a.aim?.id;
    const preferred=pairs.some(([k])=>k===aimed)&&key!=='other'?aimed:pairs[n]?.[0];
    const fallback={gun:'gun',blade:'knife',weapon:'gun',bullet:'bullet',bullet2:'bullet',other:'knife'};
    return select(key,label,pairs.length?pairs:[[fallback[key],'无对应物品，仍按类型申报']],preferred);
  };
  switch(key){
    case 'spell':return `<div class="info">${rites[a.prayer]} · ${esc(place(a.at))}</div>
      ${select('spell','本次祈祷',[['','继续祈祷'],['peace','夜不闭户，路不拾遗'],['rain','淫雨霏霏，连月不开']],a.prayer===3?'peace':'')}
      <p><b>夜不闭户，路不拾遗</b>　15 回合内所有门敞开，不能关门、上锁或捡东西。</p>
      <p><b>淫雨霏霏，连月不开</b>　10 回合内不能站在屋顶或塔顶。</p>`;
    case 'reward':return a.knives>=2?select(key,'选择奖励刀型',mode):`<div class="info">本次获得${a.knives===1?'飞刀':'普通刀'}</div>`;
    case 'cult':return a.cult?'':select(key,'首次修炼的奖励',mode);
    case 'at':return select(key,'目标地点',sites().flatMap(nodes).map(l=>[l,place(l)]),pick||'arena');
    case 'house':return select(key,'哪一家的门',players().map(([k])=>[k,title(k)+' · '+doors[get(k).door]]),pick||a.at[0]);
    case 'target':return select(key,'目标玩家',others);
    case 'via':return select(key,'射入屋内的路线',[['','不指定 / 沿用原路线'],['via door','穿门'],['via window','穿窗']]);
    case 'ammo':return select(key,'弹种',[['normal','普通弹'],['ap','穿甲弹']]);
    case 'gun':return items('选择枪',/^gun/);
    case 'blade':return items('选择刀',/^knife/);
    case 'weapon':return items('选择武器',/^(gun|knife)/);
    case 'bullet':return items('选择子弹',/^bullet/);
    case 'bullet2':return items('第二发子弹',/^bullet/,a,1);
    case 'other':return items('选择对方物品',/./,get($('#target')?.value||others[0][0]));
    case 'drop':return available(a,/./).map(([v,l])=>`<label class="check"><input type="checkbox" name="drop" value="${v}">${esc(l)}</label>`).join('')||'背包为空';
    default:return '';
  }
}
function action(value){
  const [k,pick]=value.split(' '),a=actor(),raw=k==='raw';
  const [,label,desc,pattern='',verb=k]=raw?[0,'输入动作','使用玩家字母和物品编号。例如 move B:inside、get knife、aim #2 church。']:actionsById[k];
  const keys=pattern?pattern.split(' '):[];
  const content=raw?'<input maxlength="240" id="raw" aria-label="动作指令" placeholder="输入单个 OTL 动作" autocomplete="off">':
    keys.map(f=>`<div id="field-${f}">${fields(f,pick)}</div>`).join('');
  const marked=!raw&&!['dog','fly','jump'].includes(k);
  modal(label,`${profile(a)}<p>${desc}</p>${aim(a)}
    <form id="action" class="stack">${content}
    ${marked?'<label class="check"><input id="cheat" type="checkbox">申报有意违规（cheat）</label>':''}
    <div id="preview" aria-live="polite"></div>
    <div class="options">${btn('catalog','全部动作')}<button class="gold">确认行动</button></div></form>`,raw?'#raw':null);
  function command(){
    if(raw){
      const str=$('#raw').value.trim();
      if(!str||/^(new|try|state|rep|report|rps|point|win|admin|admit|contest|forfeit|claim|pass)\b/i.test(str))return null;
      return {cmd:str,label:name(a.id)+' · '+str};
    }
    const params=[],labels=[];
    for(const key of keys){
      if(key==='drop'){
        const checked=Array.from(document.querySelectorAll('[name=drop]:checked'));
        if(!checked.length)return null;
        params.push(...checked.map(x=>x.value));labels.push(...checked.map(x=>x.parentNode.textContent));continue;
      }
      const s=$('#'+key);
      if(!s)continue;
      if(!s.value&&!['via','spell'].includes(key))return null;
      if(s.value){params.push(s.value);labels.push(s.selectedOptions[0].textContent.split(' · 门')[0])}
    }
    const cmd=[$('#cheat')?.checked?'cheat':'',verb,...params].filter(Boolean).join(' ');
    return {cmd,label:name(a.id)+' · '+label+' '+labels.join(' ')};
  }
  function preview(e){
    $('#err').textContent='';
    if(e?.target.id==='target'&&$('#field-other'))$('#field-other').innerHTML=fields('other');
    if(!config.practice)return;
    const step=command(),box=$('#preview');
    box.className='info';
    if(!step){box.textContent=raw?'请输入一条动作。':'请先选择所需物品。';return}
    if(['dog','fly'].includes(k)||raw){
      box.innerHTML=btn('probe','主动查询这一步','full');
      box.querySelector('button').onclick=()=>probe(step);return;
    }
    probe(step);
  }
  function probe(step){
    const r=send('try '+step.cmd),box=$('#preview');
    box.className='info '+(['ok','retained'].includes(r.kind)?'good':'warn');
    let violation=r.marked?'有意违规。':'无意违规。';
    if(!r.canKeep)violation+='即使赢得点杀也不能留下这次效果。';
    else if(r.marked)violation+='没人举报或点杀获胜就能保留效果。输或弃赛扣 2.5 血。';
    else violation+='没人举报会回滚。被举报可认错扣 1 血，或反抗转为有意。';
    box.textContent=r.state?[
      {violation,dq:'第三次违规，会被取消资格。',retained:'保留行动权。',ok:'可行。'}[r.kind],
      changes(state,r.state)].join(' '):explain(r.error);
  }
  $('#action').oninput=preview;
  $('#action').onsubmit=e=>{
    e.preventDefault();const step=command();
    if(step)apply(step);else error(raw?'请只输入一条玩家动作。':'请先选择所需的物品或参数。');
  };
  preview();
}
function actorPanel(a){
  const headline=`<h2>${who(a.id)}，轮到你了</h2><p>${esc(place(a.at))} · ${esc(inventory(a.bag))} ${aim(a)}</p>`;
  let quick='';
  if(state.classic>=0){
    quick=`<div class="stack info"><b>双人接龙 · 第 ${state.classic+1} / 4 句</b>谁赢谁接，接完第四句淘汰对方。${btn('classic',classic[state.classic][1],'gold')}${btn('refuse','拒绝接龙，保留这一步')}</div>`;
  }else if(config.practice){
    const nearby=a.at.split(':')[0];
    const samples=a.s?['wake']:[...(a.at==='church'?[a.prayer?'pray':'kneel']:[]),'open '+nearby,'out','in','up','down','pickup','takeKnife','gun'];
    const quickKeys=samples.filter(s=>{
      const k=s.split(' ')[0];
      if(k==='open'&&!get(nearby))return false;
      return send('try '+(k==='pray'&&a.prayer===3?'pray peace':actionsById[k][4]||s)).kind==='ok';
    }).slice(0,3);
    quick=`<div class="chips">${quickKeys.map(s=>btn('action',actionsById[s.split(' ')[0]][1],'gold',s)).join('')}</div>`;
  }
  return headline+quick+`<div class="options section">${groups.map(([ic,l],i)=>btn('catalog',icon(ic)+l,'',i)).join('')}</div><div class="stack section">${btn('catalog',icon('search')+' 搜索全部动作 <kbd>/</kbd>','full')}${btn('action','直接输入指令','text','raw')}</div>`;
}

function render(focus=false){
  draw();
  const {rps,players:ps,turn,winner}=state;
  const teams=new Set(ps.map(p=>p.team));
  let content=`<div class="row"><span class="tag">第 ${turn} 把</span><small>${ps.length} 人 · ${teams.size} 个阵营</small></div>`;
  const spells=[
    state.peace&&'夜不闭户，路不拾遗 · 剩 '+state.peace+' 回合',
    state.rain&&'淫雨霏霏，连月不开 · 剩 '+state.rain+' 回合'
  ].filter(Boolean);
  if(spells.length)content+=`<div class="info section"><b>${spells.join('<br>')}</b></div>`;
  if(log.at(-1)?.ruling)content+=`<div class="note" role="status">${esc(log.at(-1).ruling)}</div>`;
  if(winner){
    content+=`<h2>${team(winner)}获胜！</h2><p>${ps.filter(p=>p.team===winner).map(p=>who(p.id)).join('、')} 赢得了这场对局。</p>
      <div class="stack">${btn('history','回顾对局')}${btn('start','新对局','gold')}</div>`;
  }else if(rps?.offer){
    const opponents=ps.filter(p=>p.team!==get(rps.to).team);
    content+=`<h2>谁想抢举报？</h2>
      <p>${who(rps.from)} 举报了队友 ${who(rps.to)}。先抢后验。抢到的人接手点杀，误报仍由最初举报的 ${who(rps.from)} 扣半血。</p>
      <div class="stack">
      ${opponents.map(p=>btn('claim',art.face(idx(p.id))+who(p.id)+' 抢举报','person',p.id)).join('')}
      ${btn('claim','无人抢，原举报人继续','gold')}</div>`;
  }else if(rps?.decision){
    content+=`<h2>${who(rps.to)}，是否反抗？</h2>
      <p>${who(rps.from)} 举报了这一步。由被举报人选择，先决定再出拳。</p>
      <div class="stack">
      ${btn('response','<span>认错<small>撤销这一步，扣 1 血。这一步用掉。</small></span>'+icon('arrow'),'choice','admit')}
      ${btn('confirmContest','<span>反抗<small>转为有意违规。点杀输或弃赛扣 2.5 血，并失去这一步。</small></span>'+icon('arrow'),'choice gold')}
      </div>`;
  }else if(rps){
    content+=`<h2>举报裁决 · ${rps.sudden?'决胜':('第 '+rps.round+' 轮')}</h2>
      <p>${rps.sudden?'前三轮全平，接下来先赢者胜。':'举报者赢一次即胜。前三轮未赢且有负则败，全平加赛。'}请同时出拳，再记录双方结果。</p>
      <div class="stack">${select('reporter','举报者 · '+name(rps.from),hands)}
      ${select('accused','被举报者 · '+name(rps.to),hands)}
      ${btn('point','提交本轮出拳','gold')}${btn('confirmForfeit','放弃点杀，直接判负','text')}</div>`;
  }else if(state.actor)content+=actorPanel(actor());
  else{
    content+=`<h2>谁赢了定当锤？</h2><p>在桌上猜拳，点选赢家。每赢一把走一步。</p>
      <div class="stack">${ps.map(person).join('')}</div>`;
    if(config.practice)content+=`<div class="note">${!steps.length&&config===demo?'<b>第一次玩？</b> 先选小麦，再点「开门」。下次小麦赢，就能出门去竞技场了。':state.classic>=0?'双人接龙中。谁赢谁接下一句，也可以拒绝，直接进入常规玩法。':'<b>试试点地图</b>　查看谁在屋里、门外或屋顶。选好赢家，还能直接点建筑选行动。'}</div>`;
  }
  $('#panel').innerHTML=content;
  $('[data-go=undo]').disabled=!config.practice||!steps.length;
  $('[data-go=undo]').style.display=config.practice?'':'none';
  $('[data-go=report]').disabled=!!(winner||rps);
  $('#log').innerHTML=entries(false);
  if(focus){
    $('#panel').focus({preventScroll:true});
    const rect=$('#panel').getBoundingClientRect();
    if(rect.top<0||rect.top>innerHeight*.65)$('#panel').scrollIntoView({block:'start'});
  }
}
function report(){
  modal('提出举报',`<div class="stack"><div class="info">举报不需要赢定当锤。误报会扣举报人 0.5 血，不计违规。不能举报自己。</div>
    ${select('from','举报人',players())}${select('to','被举报人',players(),'B')}
    ${btn('submitReport','确认举报','gold')}</div>`);
}
function setup(){
  modal('新对局',`<div class="stack">
    ${select('practice','模式',[['1','练习局 · 预览行动后果'],['0','正式局 · 自行判断，不能撤回']],String(+config.practice))}
    ${select('size','玩家人数',Array.from({length:11},(_,i)=>[String(i+2),(i+2)+' 人'+(i===0?' · 双人接龙开局':'')]),String(config.seats.length))}
    <div class="seat"><b></b><b>名字</b><b>阵营</b><b>初始血量</b></div><div id="seats" class="stack"></div>
    <small>可自由组队，至少分为两队。双人都在场时从接龙开始。5 人以上使用地点列表。</small>
    ${btn('terms','下一步 · 确认玩家','gold')}</div>`);
  const resize=()=>{
    const count=Number($('#size').value),parent=$('#seats');
    while(parent.children.length>count)parent.lastElementChild.remove();
    for(let i=parent.children.length;i<count;i++){
      const p=config.seats[i]||{name:'玩家 '+id(i),team:i+1,hp:4,auto:true};
      parent.insertAdjacentHTML('beforeend',`<div class="roster">
        <div class="seat"><b>${id(i)}</b><input aria-label="${id(i)} 名字" maxlength="12" value="${esc(p.name)}">
        <input aria-label="${id(i)} 阵营" type="number" min="1" max="12" value="${p.team}">
        <input aria-label="${id(i)} 初始血量" type="number" min="0.5" step="0.5" value="${p.hp}"></div>
        <label class="check"><input type="checkbox" ${p.auto?'checked':''}>省略指令参数时自动补全</label></div>`);
    }
    if(count===2){
      const t=parent.querySelectorAll('.seat input:nth-child(3)');
      if(t[0].value===t[1].value)t[1].value=t[0].value==='1'?2:1;
    }
  };
  $('#size').onchange=resize;resize();
}
let draft;
function terms(){
  const seats=Array.from(document.querySelectorAll('.roster'),row=>{
    const [n,t,h,a]=row.querySelectorAll('input');
    return {name:n.value.trim(),team:Number(t.value),hp:Number(h.value),auto:a.checked};
  });
  if(seats.some(s=>!s.name)||new Set(seats.map(s=>s.name.toLowerCase())).size!==seats.length)return error('名字不能为空或重复。');
  if(seats.some(s=>!Number.isInteger(s.team)||s.team<1||s.team>12||!Number.isFinite(s.hp)||s.hp<=0||!Number.isInteger(s.hp*2)))return error('阵营编号用 1 到 12。血量为正数，以半血为单位。');
  if(new Set(seats.map(s=>s.team)).size<2)return error('请至少分成两个阵营。');
  draft={seats,practice:$('#practice').value==='1'};
  modal('确认玩家',`<div class="stack"><b>${draft.practice?'练习局':'正式局'} · ${seats.length} 人</b>
    <p>请每位玩家各自确认。诚实申报，文明游戏，接受公开规则裁决。未同意者记为缺席，不能行动。</p>
    ${seats.map((s,i)=>`<label class="check"><input type="checkbox" class="agree">${id(i)} · ${esc(s.name)} （${s.team} 队，${s.hp} 血）同意</label>`).join('')}
    <small>确认开局将替换本机当前对局。离线版不启用管理员复核。</small>
    <div class="options">${btn('edit','返回修改')}${btn('begin','确认开局','gold')}</div></div>`);
}
function help(){
  const sections=[
    ['第一次玩，先试三步','线下猜拳决定赢家。试着让小麦连续赢三次，依次开门、移动到竞技场、取刀。可以直接点地图选位置，也能从动作分类里找。练习局点错可以撤回。'],
    ['分队、接龙与胜负','同队一起赢。只剩一个阵营存活就获胜。双人开局可以一起接四句话，谁说完最后一句谁赢。拒绝接龙会保留这次行动权，立刻进入常规局。'],
    ['看地图和走路','字母标记表示玩家，星星代表地上的物品。屋内可以上屋顶，从屋顶跳到自家门外。去中心塔要先到塔外，再进一层，逐层向上。塔顶能跳到任意屋顶。'],
    ['门和窗','远处向关门的房子走会停在门外。在门外直接进屋属于违规穿门。上锁的门只能从屋内打开。门毁后人可以通行，窗毁后仍不能翻窗。'],
    ['取刀与魔杖','连续取刀，第一把普通、第二把飞刀，往后每次自选。别人行动不断连，自己改做别的动作就重置。塔顶有魔杖，持有时首次修炼自选刀，第三次修炼加 1 血。'],
    ['教堂与祈祷','到教堂后先跪拜，再祈祷三次，第三次当场选择效果。夜不闭户，路不拾遗让所有门打开，不能关门、上锁或捡东西，暂定 15 回合。淫雨霏霏，连月不开禁止站在屋顶和塔顶，暂定 10 回合。动作列表里也能直接申报第三次祈祷，按违规规则裁决。'],
    ['背摔、拉下与眩晕','空手背摔使同位置的其他人眩晕 2 点。拉下正上方一层的玩家使他眩晕 1 点。眩晕时赢一次只能清醒 1 点。眩晕达到耐受值时封顶并使耐受值减 1，减至零后免疫新增眩晕。'],
    ['瞄准与开火','远程武器不能在民房内使用。先取枪、取弹、装弹，再瞄准地点并开枪。射后仍瞄准原地，别人走开就会打空。给同一把枪上膛保留瞄准，换枪上膛或改做其他事会取消。'],
    ['伤害和穿透','普通刀打同地点的其他人。飞刀要等高瞄准，掷出后落地。枪走门线依次打门外、门、屋内，走窗线依次打窗、屋内。普通弹只打第一个有实体的层，穿甲弹贯穿所有层，每层命中的人各扣 1 血，队友也会受伤。'],
    ['关门打狗与飞行','房主在自家屋内，任何其他人从外面开门后，房主紧接着赢可发动关门打狗。两人换位，门关闭但不上锁。房主再紧接着赢可飞去任意位置。错过即失效。'],
    ['举报和点杀','在下一把赢家录入前举报。同队举报先抢后验，误报只扣最初举报人的血。若属实，抢到的人参与点杀并承担点杀失败的代价。举报人前三轮赢一轮即胜，三平加赛至分出胜负，其余情况被举报者胜。误报扣半血。违规动作导致的临时倒下不剥夺举报权。'],
    ['违规与回滚','无意违规可以认错，扣 1 血并回滚，这一步用掉。反抗会转为有意违规，不能反悔。有意违规必须点杀，输或弃赛扣 2.5 血并失去这一步。被举报者赢时举报人扣半血，只偷枪可以保留。若这一步让别人掉血、眩晕、死亡或出局，整步撤销。无人举报时，无意违规回滚，有意违规可保留允许的收益。两者都不罚血，这一步都用掉。每次确认违规记一次，第三次直接取消资格。'],
    ['操作方式','按 Tab 选控件、回车确认、Esc 关弹窗。取得行动权后按 / 搜索。练习局可以预览，正式局自行判断，提交后不能撤回。所有人共用一个屏幕，记录只保存在本机。']
  ];
  modal('玩法手册',sections.map(([l,s],i)=>`<details ${i===0?'open':''}><summary>${l}</summary><p>${s}</p></details>`).join(''));
}
const go={
  close:()=>dialog.close(),help,start:setup,terms,players:playerInfo,report,action,catalog:catalogue,site,
  list:()=>{list=!list;draw()},
  history:()=>modal('对局记录',entries(true)),
  winner:k=>apply({cmd:'win '+k,label:name(k)+' 赢得定当锤'}),
  classic:()=>{const [k,s]=classic[state.classic];apply({cmd:'compat '+k,label:name(state.actor)+' · '+s})},
  refuse:()=>apply({cmd:'refuse',label:name(state.actor)+' 拒绝接龙'}),
  claim:k=>apply({cmd:k?'claim '+k:'pass',label:k?name(k)+' 抢到举报':'无人抢举报'}),
  confirmContest:()=>modal('反抗后不能改为认错',`<p>有意违规需要点杀。输或弃赛扣 2.5 血，不能重走。即使点杀获胜，也会记 1 次违规。</p><div class="options">${btn('close','返回')}${btn('response','确认反抗','gold','contest')}</div>`),
  confirmForfeit:()=>modal('确认放弃点杀？',`<p>被举报者直接判负，扣 2.5 血，撤销这一步且不再重走。</p><div class="options">${btn('close','继续点杀')}${btn('response','确认弃赛','gold','forfeit')}</div>`),
  response:cmd=>apply({cmd,label:name(state.rps.to)+' · '+({admit:'认错',contest:'反抗，转为有意违规',forfeit:'弃赛'}[cmd])}),
  point:()=>{
    const x=$('#reporter'),y=$('#accused');
    apply({cmd:'point '+x.value+' '+y.value,label:name(state.rps.from)+' 出'+x.selectedOptions[0].textContent+'，'+name(state.rps.to)+' 出'+y.selectedOptions[0].textContent});
  },
  submitReport:()=>{
    const f=$('#from').value,t=$('#to').value;
    if(f===t)return error('不能举报自己。没有扣血，也没有消耗行动权。');
    apply({cmd:'rep '+f+' '+t,label:name(f)+' 举报 '+name(t)});
  },
  undo:()=>modal('撤回上一步',`<p>确定撤回「${esc(log.at(-1).label)}」并恢复之前的局面？</p><div class="options">${btn('close','取消')}${btn('rewind','确认撤回','gold')}</div>`),
  rewind:()=>{openMatch(config,steps.slice(0,-1));save();dialog.close();render(true);message('已撤回上一步')},
  edit:()=>{const old=config;config=draft;setup();config=old},
  begin:()=>{
    draft.seats.forEach((s,i)=>s.agree=document.querySelectorAll('.agree')[i].checked);
    if(!draft.seats.some(p=>p.agree))return error('至少需要一名玩家同意。');
    try{openMatch(draft);save();dialog.close();render(true)}catch(e){error(e.message)}
  }
};
$('#brand').innerHTML=art.logo;
document.querySelectorAll('[data-icon]').forEach(i=>i.innerHTML=art.icon(i.dataset.icon));
createTown().then(mod=>{
  const call=mod.cwrap('our_town_board','string',['string']);
  send=cmd=>JSON.parse(call(cmd));
  let stored;
  try{stored=JSON.parse(localStorage.getItem(key))}catch{}
  try{stored?openMatch(stored.config,stored.steps):openMatch(demo)}
  catch{openMatch(demo);message('旧存档无法恢复，已打开练习局。')}
  save();render();
  document.addEventListener('click',e=>{
    const b=e.target.closest('[data-go]');
    if(b&&!b.disabled)go[b.dataset.go]?.(b.dataset.val||'');
  });
  document.addEventListener('keydown',e=>{
    if(e.key==='/'&&!dialog.open&&state.actor&&!state.rps&&!state.winner){
      e.preventDefault();catalogue();
    }
  });
}).catch(e=>{$('#panel').textContent='棋盘没有启动。请用支持 WebAssembly 的浏览器打开完整的 OurTown.html。'+e.message});
})();
