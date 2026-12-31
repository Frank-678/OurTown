// Exercise the real WebAssembly adapter (including C++ exception paths).
const assert = require('node:assert/strict');
const createTown = require('../build/town.js');

createTown().then(module => {
  const call = module.cwrap('our_town_board','string',['string']);
  let checks=0;
  function send(cmd, expected='ok') {
    const r=JSON.parse(call(cmd));
    assert.equal(r.kind,expected,cmd+' → '+(r.error||r.kind));
    if(r.kind==='violation'){
      assert.equal(typeof r.canKeep,'boolean');
      assert.equal(typeof r.marked,'boolean');
    }else{
      assert.equal(r.canKeep,undefined);
      assert.equal(r.marked,undefined);
    }
    ++checks;
    return r.state;
  }
  const start=()=>send('new A:T1:2,B:T1:2,C:T2:5 111','state');
  function play(id,cmd){
    send('win '+id,'win');
    return send(cmd);
  }
  start();
  play('A','cheat move church');
  assert.equal(send('win C','kept').players[0].at,'church');
  start();
  play('A','move church');
  assert.equal(send('rep B A','point').rps.offer,true);
  send('claim B','error');
  send('admit','error');
  send('win B','error');
  assert.equal(send('claim C','point').rps.from,'C');
  send('claim C','error');
  send('admit','judged');
  start();
  play('A','move church');
  send('rep B A','point');
  assert.equal(send('pass','point').rps.from,'B');
  send('admit','judged');
  start();
  const a=send('win A','win');
  assert.equal(send('try open A').players[0].door,'open');
  assert.equal(send('try out','violation').players[0].at,'A:outside');
  send('try rep A B','error');
  send('cheat open A','error');
  send('get knife flying','error');
  send('jump church','error');
  assert.deepEqual(send('state','state'),a);
  send('open A');
  assert.equal(play('A','move B:inside').players[0].at,'B:outside');
  const provisional=play('A','in');
  assert.equal(provisional.players[0].at,'B:inside');
  assert.ok(!/pending|violation|report|dog|fly|intent/i.test(JSON.stringify(provisional)));
  send('rep A A','error');
  send('rep C B','false-report');
  send('rep C A','point');
  send('win B','error');
  send('point rock scissors','error');
  assert.equal(send('state','state').rps.decision,true);
  const restored=send('admit','judged');
  assert.equal(restored.actor,'');
  assert.equal(restored.turn,4);
  assert.equal(restored.players[0].at,'B:outside');
  assert.equal(restored.players[0].hp,1);
  assert.equal(restored.players[2].hp,4.5);
  play('A','open B');
  play('B','dog');
  const f=play('B','fly tower:3');
  assert.equal(f.players[1].at,'tower:3');
  assert.equal(f.players[0].at,'B:inside');
  assert.equal(f.players[1].door,'closed');

  start();
  play('A','get knife');
  play('C','get gun');
  play('A','get knife');
  play('A','get knife flying');
  const row=play('A','get knife normal').players[0];
  assert.deepEqual(row.bag,['knife#2:normal','knife#4:flying','knife#5:flying','knife#6:normal']);
  assert.equal(play('A','open A').players[0].knives,0);

  start();
  play('A','move church');
  send('rep C A','point');
  assert.equal(send('contest','point').rps.decision,false);
  send('admit','error');
  for(let i=0;i<3;i++)assert.equal(send('point paper paper','point').rps.sudden,i===2);
  const kept=send('point rock paper','judged');
  assert.equal(kept.players[0].at,'church');
  assert.equal(kept.players[0].v,1);
  assert.equal(kept.players[2].hp,4.5);

  start();
  play('A','open B');
  send('win A','callback');
  send('open B');
  send('win A','callback');
  const dq=send('open B','dq');
  assert.equal(dq.players[0].v,3);
  assert.equal(dq.players[0].dq,true);
  assert.equal(dq.players[1].door,'closed');

  send('new A:a:1,B:b:1 11','state');
  send('win A','win');
  assert.equal(send('refuse','retained').actor,'A');
  send('open A');
  play('A','move B:outside');
  play('A','open B');
  play('A','in');
  play('A','get knife');
  play('B','suplex');
  const temp=play('A','knife #2');
  assert.equal(temp.players[1].alive,false);
  assert.equal(temp.winner,'');
  send('rep B A','point');
  send('contest','point');
  assert.equal(send('point rock scissors','judged').winner,'b');

  start();
  play('C','cheat open A');
  assert.equal(send('rep A C','point').rps.decision,false);
  send('admit','error');
  const loss=send('forfeit','judged');
  assert.equal(loss.players[2].hp,2.5);
  assert.equal(loss.players[0].door,'closed');

  send('new A:a,B:b 11','state');
  play('A','compat small-knife');
  play('B','compat rush-home');
  play('A','compat pants');
  assert.equal(play('B','compat finish').winner,'b');
  send('win A','error');
  start();
  play('A','open A');
  play('A','move church');
  play('A','kneel');
  play('A','pray');
  play('B','get bullet');
  assert.equal(play('A','pray').players[0].prayer,3);
  send('win A','win');
  send('pray','error');
  assert.equal(send('try pray peace').peace,15);
  assert.equal(send('state','state').peace,0);
  assert.equal(send('pray peace').peace,15);
  assert.equal(send('state','state').players[2].door,'open');
  send('win C','win');
  send('try close C','violation');
  send('try lock C','violation');
  assert.equal(send('get gun').peace,14);
  for(let i=0;i<14;++i)play('C','get bullet');
  assert.equal(play('C','close C').players[2].door,'closed');

  start();
  play('C','up');
  assert.equal(play('A','pray rain').rain,10);
  send('rep C A','point');
  const revoked=send('admit','judged');
  assert.equal(revoked.rain,0);
  assert.equal(revoked.players[2].at,'C:roof');
  play('C','cheat pray peace');
  assert.equal(send('win B','kept').peace,15);
  assert.equal(send('state','state').players[0].door,'open');
  start();
  const offer=send('rep B A','point');
  assert.equal(offer.rps.offer,true);
  assert.equal(offer.players[1].hp,2);
  const falseClaim=send('claim C','false-report');
  assert.equal(falseClaim.players[1].hp,1.5);
  assert.equal(falseClaim.players[2].hp,5);
  assert.equal(falseClaim.rps,undefined);
  play('A','cheat pull C');
  const noStun=send('win B','callback');
  assert.equal(noStun.players[2].s,0);
  assert.equal(noStun.players[2].at,'C:inside');
  console.log('Offline referee passed '+checks+' transactions.');
}).catch(e=>{console.error(e);process.exitCode=1});
