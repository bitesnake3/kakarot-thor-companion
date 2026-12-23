// Regression checks for one-tap destination requests. Direct controller
// buttons must never appear on a non-battle page.
const assert=require('node:assert/strict');
const {M,snapshot,visible}=require('../build/engine.cjs');
const pages=Object.fromEntries(M.pages.map(p=>[p.id,p.widgets]));
for(const [page,widgets] of Object.entries(pages)){
 if(page==='fight')continue;
 for(const w of widgets)if(w.on_tap)assert.notEqual(M.actions[w.on_tap.replace('{i}','0')].kind,'button',page+' '+w.on_tap);
}
assert.ok(!pages.controls&&!pages.upgrade&&!pages.recovery);
// Only for a fighter whose tree is not drawn here (stories sold separately).
assert.equal(pages.tree.filter(w=>M.actions[w.on_tap]?.flag==='cmd.open').length,1);
const field={'bag.count':2,'bag.heal':0,'kk.returning':0,'kk.partyBusy':0,'kk.picking':0,'kk.healNotice':0,'kk.healPick':0,'kk.healError':0,'kk.canLearn':0,'kk.review':0,'kk.learnError':0,'ue.world':1,'ue.pawn':2,'pc.field':1,'pc.top':0,'kk.ready':1,'fight.enemyVisibility':1,'fight.count':0,
 'fight.hero':2,'fight.world':1,'fight.hp':30,'kk.lead':0,'kk.lvPick':300,'kk.lvLead':300,'kk.treeActor':0,'kk.pages':1};
for(const [i,page] of ['items','lineup'].entries()){
 const a=pages[page].find(w=>w.on_tap&&M.actions[w.on_tap].flag==='cmd.open'&&M.actions[w.on_tap].value<4000);
 const cmd=M.actions[a.on_tap].value;
 assert.equal(cmd,(i+1)*1000+999);
 const view=(inputs,request=0)=>snapshot({...M.flags,'cmd.open':request},{...field,...inputs});
 assert.ok(visible(a,view({})),page);
 assert.ok(!visible(a,view({'pc.top':1})));
 assert.ok(!visible(a,view({},cmd)));
 assert.equal(view({'kk.atDrive':1},1)['route.keep'],1);
 assert.equal(view({'kk.opening':0},cmd)['route.keep'],cmd-1);
 assert.equal(view({'kk.opening':0},cmd-30)['route.keep'],0);
 for(const n of [0,1,2,3,4]){
  const v=view({'kk.opening':1,'kk.pulse':n},cmd);
  const keys=M.enforce.filter(r=>r.flag==='cmd.open').map(r=>M.actions[r.action]).filter(x=>x.kind==='button'&&v[x.enabled_bind]).map(x=>x.button);
  assert.deepEqual(keys,n?[['Plus','DDown','A','X'][n-1]]:[]);
 }
}
console.log('Verified no mirrored controller keys, menu destinations and request deadlines.');
// Only instant heals work in the field. Use 1 requires a visible preview and no pending feedback.
const healing={'kk.recover':1,'kk.fullHp':0,'kk.healthLive':1,...Object.fromEntries(Array.from({length:10},(_,i)=>['menu.heal'+i,1]))};
function recovery(changes){
 const v=snapshot(M.flags,{...field,...healing,...changes});
 const taps=pages.items.filter(w=>w.on_tap&&visible(w,v)).map(w=>M.actions[w.on_tap]);
 return taps.filter(a=>a.action==='kk.recover').map(a=>a.argument);
}
assert.deepEqual(recovery({}),[]);
for(let i=1;i<=6;i++){
 assert.deepEqual(recovery({'bag.heal':i}),[i]);
 assert.deepEqual(recovery({'bag.heal':i,'bag.count':0}),[]);
 assert.deepEqual(recovery({'bag.heal':i,'kk.healNotice':1}),[]);
}
for(const change of [{'kk.recover':0},{'pc.top':1},{'fight.enemyVisibility':3,'fight.enemyMax':1700,'fight.target':3},{'pc.field':0}]){
 assert.deepEqual(recovery({'bag.heal':2,...change}),[]);
}
console.log('Verified recovery selection, inventory, preview and field gates.');

// Party slot selection runs the native picker without exposing direction keys.
function lineup(changes={},request=0){
 const v=snapshot({...M.flags,'cmd.open':request},{...field,'kk.candidate':0,'kk.removeSupport':0,...changes});
 return pages.lineup.filter(w=>w.on_tap&&visible(w,v)).map(w=>M.actions[w.on_tap]);
}
// Each slot opens the roster from its button and from the card above it.
assert.deepEqual(lineup().filter(a=>a.flag==='cmd.open').map(a=>a.value),[4999,4999,5999,5999,6999,6999,2999]);
const picking={'kk.picking':1,'kk.partyBusy':1,'pc.top':77,'kk.edit.party':1,'kk.pick0':5,'kk.pick1':2,'kk.removeSupport':1};
const commands=extra=>lineup({...picking,...extra},5532).filter(a=>a.action==='kk.party').map(a=>a.argument);
assert.deepEqual(commands({}),[1,2,15,17]);
assert.deepEqual(commands({'kk.removeSupport':0}),[1,2,15]);
assert.deepEqual(commands({'kk.candidate':2}),[14,16]);
assert.deepEqual(commands({'kk.candidate':15}),[14,16]);
assert.deepEqual(commands({'kk.edit.party':0}),[]);
assert.deepEqual(commands({'fight.enemyVisibility':3,'fight.enemyMax':1700,'fight.target':3}),[]);
assert.equal(snapshot({...M.flags,'cmd.open':5532},{...field,...picking})['route.keep'],5532);
console.log('Verified leader and support picker, cancel, removal, review and battle gates.');

function assignment(changes){
 const v=snapshot({...M.flags,bagTab:5},{...field,'bag.error':0,'bag.allowed':1,'bag.replace':0,'bag.change0':1,'bag.change1':0,'bag.change2':1,'bag.change3':1,...changes});
 return pages.items.filter(w=>w.on_tap&&visible(w,v)).map(w=>M.actions[w.on_tap]).filter(a=>a.action==='kk.assign').map(a=>a.argument);
}
assert.deepEqual(assignment({}),[1,3,4]);
assert.deepEqual(assignment({'bag.allowed':0}),[]);
assert.deepEqual(assignment({'bag.replace':2,'bag.error':1}),[]);
assert.deepEqual(assignment({'bag.replace':1}),[1,3,4,5,6]);
console.log('Slot replacement, guarded empty slots, review and cancel passed.');

for(const bank of ['A','B'])for(const part of ['Moves','Forms']){
 const key='kit'+bank+part;
 assert(M.persist_flags.includes(key));
 assert.equal(M.actions['store'+key].value,'$kk.kit'+part);
 assert.equal(M.actions['store'+key].flag,key);
}
for(let i=0;i<3;i++)for(const kind of ['line','join']){
 const id='kk.'+kind+'.'+i;
 const targets=pages.lineup.filter(w=>M.actions[w.drop_action]?.action===id);
 assert.equal(targets.length,1);
 assert.equal(M.actions[targets[0].drop_action].argument,'$payload');
}
assert(!M.persist_flags.includes('cmd.kit'));
console.log('Loadout banks and six lineup drop targets verified.');
