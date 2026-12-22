const assert=require('node:assert/strict');
const {M,snapshot,visible,press}=require('../build/engine.cjs');
const data=require('../companion/skilltree.json');
const pages=Object.fromEntries(M.pages.map(p=>[p.id,p.widgets]));
const code=s=>Buffer.from(s).readUInt32LE();
const solo={'kk.tPick':0,'kk.tFit':0,'kk.tRoster':0,'kk.eOpen':0,'kk.eShow':0,'kk.ePick':0,'kk.canLearn':0,'kk.review':0,'kk.learnError':0,'kk.quick':0,'kk.learnedForm':0,'kk.lead':7,'kk.ally0':0,'kk.ally1':3,'fight.faceCode':code('Pcl0'),'fight.ally0':0,'fight.ally1':0,
 'pc.s7.level':1,'pc.s0.level':48,'pc.s7.learned':3,'pc.field':1,'pc.top':0,
 'ue.world':1,'ue.pawn':2,'fight.hero':2,'fight.hp':5317,'fight.enemyVisibility':1,
 'fight.top':0,'fight.target':0,'fight.world':1,'fight.party':0,
 ...Object.fromEntries([0,1,2,3,4,5].map(i=>['menu.orb'+i,[33,100,6,2,0,0][i]]))};
for(const key of 'XYAB')solo['kk.form'+key]=0;
const view=(inputs,flags={})=>snapshot({...M.flags,...flags},inputs);
const active=(id,v)=>pages[id].filter(w=>visible(w,v));
function buttons(id,v){
 const taps=active(id,v).filter(w=>w.on_tap),rects=[];
 for (const w of taps){
  const [x,y,a,b]=w.rect;
  assert.ok(x>=0&&y>=0&&x+a<=1240&&y+b<=1080);
  for(const [l,t,r,d] of rects)assert.ok(x>=r||y>=d||x+a<=l||y+b<=t,id+' '+w.on_tap);
  rects.push([x,y,x+a,y+b]);
 }
 return taps.map(w=>w.on_tap);
}
const generated=require('node:fs').readFileSync('native/kk/kk_progress_gen.inc','utf8').split('static const Node nodes[]={')[1].split('};')[0].trim().split(/\r?\n/).map(r=>JSON.parse(r.slice(0,-1).replaceAll('{','[').replaceAll('}',']')));
const layout=require('node:fs').readFileSync('native/kk/kk_tree_layout.inc','utf8').split('Point points[]={')[1].split('};')[0].trim().split(/\r?\n/).map(r=>JSON.parse(r.slice(0,-1).replace('{','[').replace('}',']')));
let tested=0;
for(const [actor,[nodes]] of data.trees.entries()){
 const sections=new Map();
 for(const row of [...nodes].sort((a,b)=>a[0]-b[0])){
  const [,x,y]=row, key=(x>>0)/5|0, page=key+100*Math.floor(y/5);
  if(!sections.has(page))sections.set(page,new Map());
  sections.get(page).set(x%5+5*(y%5),row);
 }
 const rows=generated.filter(n=>n[0]===actor);
 assert.equal(rows.length,nodes.length);
 for(const [p,cells] of [...sections.values()].entries()){
  const inputs={...solo,'kk.lead':actor,'kk.treeActor':actor,'kk.pages':sections.size,['pc.s'+actor+'.level']:50};
  for(const cell of cells.keys())inputs['kk.node'+cell]=1;
  const state={flags:{...M.flags,treePick:p*100}};
  const v=view(inputs,state.flags);
  const map=active('tree',v).find(w=>w.id==='skillpan');
  assert(map&&map.pan_zoom&&map.on_map_tap==='tree.touch1');
  assert(!buttons('tree',v).some(a=>a.includes('tree.turn')));
  for(const [cell,row] of cells){
   const n=rows.find(n=>n[1]===p&&n[2]===cell);
   assert.equal(n[9],row[3]);assert.equal(n[5],row[4]);assert.deepEqual(n[7],row[5]);
   const pick=p*100+cell+1;
   assert(layout.some(([a,k,x,y,id])=>a===actor&&k===pick&&x===row[1]&&y===row[2]&&id===row[0]));
   const input={...inputs,'kk.tPick':pick,'kk.parents':1,'kk.state':1};
   for(let i=0;i<6;++i)input['kk.orbs'+i]=n[7][i];
   const u=view(input);
   assert(buttons('tree',u).includes('tree.touch8'));
   for(const key of ['kk.nodeName','kk.description'])assert(active('tree',u).some(w=>w.src_bind===key));
   assert(!active('tree',u).some(w=>w.on_hold));
   for(let i=0;i<6;++i)assert.equal(active('tree',u).some(w=>w.src_bind==='kk.tCost'+i),!!n[7][i]);
   tested++;
  }
 }
}
assert.equal(tested,generated.length);
const full={...solo,'fight.ally0':22,'fight.ally0Type':1,'fight.ally1':3,'fight.ally1Type':21,'kk.formA':2};
for(const inputs of [solo,full,{...full,'fight.ally0':0}]){
 const v=view(inputs);
 for(const id of ['team','lineup','character','roster','know'])buttons(id,v);
 const slots=buttons('team',v).filter(a=>a.startsWith('pc.slotPick'));
 assert.equal(slots.length,inputs===full?12:inputs===solo?4:10);
 for(const a of slots){
  const flags={slotPick:M.actions[a].value};
  for(const [top,vis] of [[0,0],[1,3],[1,1]]){
   const u=view({...inputs,'pc.top':top,'pc.topVis':vis,'kk.edit.party':Number(vis===1),'kk.edit.open':0},flags);
   assert.equal(buttons('team',u).filter(k=>k.startsWith('pc.input')).length,0);
  }
 }
}
assert.equal(view(full,{fighter:1})['pc.level'],48);
assert.equal(view(solo,{fighter:1})['pc.level'],1);
const combat=view({...solo,'pc.top':1,'pc.topVis':1,'fight.hero':2,'fight.enemyVisibility':3,'fight.enemyMax':1700,'fight.target':3},{slotPick:1});
assert.equal(combat['fight.active'],1);
assert.equal(combat['pc.pad'],0);
for(const id of ['team'])assert.ok(!buttons(id,combat).some(k=>k.startsWith('pc.input')));
console.log('Verified '+tested+' tree nodes, labels, costs, loadouts, roster fallback and menu input gates.');

const quick={...full,'kk.quick':1,'kk.quickMore':1,'kk.quickRemove':1,
 'kk.quickOn0':1,'kk.quickOn1':1,'kk.quickOn2':1,'kk.quickOn3':1};
for(let slotPick=1;slotPick<=12;slotPick++){
 for(const confirm of [0,1]){
  const inputs={...quick,'kk.quickConfirm':confirm};
  const actions=buttons('team',view(inputs,{slotPick})).filter(k=>k.startsWith('quick'));
  assert.deepEqual(actions,confirm?['quick8','quick9']:['quick1','quick2','quick3','quick4','quick5','quick6','quick7']);
  for(const gate of [{'pc.top':1},{'fight.enemyVisibility':3,'fight.enemyMax':1700,'fight.target':3}]){
   assert.ok(!buttons('team',view({...inputs,...gate},{slotPick})).some(k=>k.startsWith('quick')));
  }
 }
}
assert.equal(buttons('team',view({...solo,'kk.learnedForm':1})).filter(k=>k.startsWith('pc.slotPick')).length,8);
const skills=require('node:fs').readFileSync('native/kk/kk_skills.inc','utf8');
assert.ok(skills.includes('MOVE("C001A_S_SKL006_P")') && skills.includes('FORM("C001A_S_SKL018")'));
assert.ok(!skills.includes('FORM("C001A_S_SKL006_P")'));
console.log('Verified field editing controls, cancel / confirm, empty transformations, and combat gates.');

// Verify that navigation never sends a purchase/use input outside its surface.
const data21={...solo,'pc.top':23,'pc.topVis':1,'kk.nativeItems':0,'kk.nativeTree':0,'kk.edit.party':0,
 'kk.passEdit':1,'kk.quick':0,'kk.quickConfirm':0,'kk.quickMore':0,'kk.quickRemove':1};
for(const level of [1,29,30,60,70,300]){
 const inp={...data21,'pc.top':0,'pc.s7.level':level};
 assert.equal(buttons('know',view(inp)).filter(x=>x.startsWith('pc.knowPick')).length,Math.max(3,Math.min(8,Math.floor(level/10)+1)));
 const on=buttons('know',view({...inp,...quick,'kk.quickConfirm':1},{knowPick:1}));
 assert.ok(on.includes('quick9')&&on.includes('quick8')&&!on.includes('quick7'));
}
console.log('Verified Know-How level gates, skill controls and inventory input routing.');

// Story navigation must never offer to pin a completed or empty quest.
for(const questView of [0,1,2])for(const quests of [0,1,3])for(const source of [0,5,6]){
 const v=view({...solo,'kk.quests':quests,'kk.goalCount':quests?2:0,
  'kk.hasSource':source,'kk.onSource':0,'kk.nearby':1,'kk.onQuest':0,'kk.pinned':0},{questView});
 const a=buttons('story',v);
 assert.equal(a.includes('questPin'),questView!==2&&quests>0);
 assert.equal(a.includes('q.track'),questView!==2&&quests===1&&source!==0);
 assert.equal(a.includes('nearQuest'),quests===0);
}
for(const ready of [0,1,2]){
 const v=view({...solo,'kk.treeActor':7,'kk.pages':8,'kk.tPick':10013,'kk.pathSize':2,'kk.pathReady':ready,
  'kk.costRows':3,'kk.stepsShown':2,'kk.cell':12},{treePick:10013});
 const a=buttons('tree',v);
 assert(!a.some(k=>k.startsWith('learn')||k.includes('$tree.select')));
 assert.equal(a.includes('tree.touch15'),!ready);
 assert.deepEqual(active('tree',v).filter(w=>w.on_hold).map(w=>[w.on_hold,w.hold_ms]),ready?[['learn4',650]]:[]);
}
console.log('Story pins, item tracking, empty entries, budgets and purchase holds verified.');

for(const count of [2,4]){
 const ctx={...solo,'kk.tPick':8,'kk.treeActor':7,'kk.pages':8,'kk.eCount':count,'kk.eShow':1,'kk.ePick':1,'kk.eSlot':0,'kk.cell':7,'kk.state':2,'kk.canLearn':1};
 const show=o=>view({...ctx,...o},{treePick:8});
 assert(buttons('tree',show({})).includes('equip1'));
 assert(!buttons('tree',show({'kk.ePick':0})).includes('equip1'));
 for(const slot of [0,1]){
  const v=show({'kk.eOpen':1,'kk.eSlot':slot});
  const a=buttons('tree',v);
  assert.equal(a.filter(k=>/^equip[2-5]$/.test(k)).length,count);
  assert.equal(a.includes('equip6'),!!slot);
  assert(a.includes('equip7')&&!a.includes('equip1'));
  assert(!active('tree',v).some(w=>w.on_hold));
 }
}
console.log('Equip dialog, lead/support counts, learned and equipped states verified.');

// 1.23 mutually exclusive controls, including a checked hold after choosing a slot.
for(const combo of [0,1]){
 const inputs={...solo,'kk.tPick':8,'kk.treeActor':7,'kk.pages':8,'kk.cell':7,'kk.canLearn':1,'kk.eCombo':combo,'kk.eShow':1,'kk.ePick':1};
 const ctx=view(inputs,{treePick:8});
 // One main button: a single hold learns, straight from the skill panel.
 const main=v=>active('tree',v).filter(w=>(w.on_tap||w.on_hold)&&w.rect[1]===803).map(w=>w.on_hold||w.on_tap);
 assert.deepEqual(main(ctx),['learn5']);
 assert.deepEqual(active('tree',ctx).filter(w=>w.on_hold).map(w=>[w.on_hold,w.hold_ms]),[['learn5',650]]);
 for(const old of ['learn1','learn3','equip8'])assert(!buttons('tree',ctx).includes(old));
 const done={...inputs,'kk.canLearn':0,'kk.state':3,'kk.branch':9};
 assert.deepEqual(main(view(done,{treePick:8})),['equip1']);
 assert.equal(main(view({...done,'kk.ePick':0},{treePick:8})).length,1);
 assert.equal(main(view({...done,'kk.state':2,'kk.parents':1},{treePick:8})).length,1);
 assert.equal(main(view({...done,'kk.state':2,'kk.parents':0},{treePick:8})).length,0);
 for(const slot of [0,1]){
  const v=view({...inputs,'kk.eOpen':1,'kk.eBuy':combo,'kk.eSlot':slot,'kk.eCount':4},{treePick:8});
  assert.equal(buttons('tree',v).includes('equip6'),!!slot&&!combo);
  assert.equal(active('tree',v).filter(w=>w.on_hold==='equip9').length,slot*combo);
 }
}
for(const saved of [0,1,2,3])for(const review of [0,1])for(const ok of [0,1]){
 const v=view({...solo,'kk.kitView':review,'kk.kitA':saved,'kk.kitB':0,'kk.kitReady':1,'kk.applyKit':ok,'kk.kitMore':1});
 const a=buttons('kits',v);
 assert.equal(a.includes('reviewKit3'),!!review&&!!ok);
 assert.equal(a.includes('kitA'),!review&&saved===1);
 assert.equal(active('kits',v).filter(w=>w.on_hold).length,review?0:2);
}
console.log('Combined purchase, confirmation and loadout review gates verified.');
