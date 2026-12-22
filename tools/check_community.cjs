const assert=require("node:assert/strict");
const {M,snapshot,visible}=require("../build/engine.cjs");
const pages=M.pages.find(p=>p.id==="community").widgets;
const coords=require('../companion/sockets.json');
function taps(values){
 const s=snapshot(M.flags,{'ue.world':1,'ue.pawn':2,'pc.field':1,'kk.ready':1,'cm.detail':0,'cm.chooser':0,'cm.busy':0,'cm.native':0,'cm.field':0,'cm.talk':0,'cm.remove':0,'cm.leader':0,'cm.apply':0,'cm.empty':0,...values});
 return pages.filter(w=>w.on_tap&&visible(w,s)).map(w=>w.on_tap);
}
for(const [i,points] of coords.entries()){
 const keys=taps({'kk.board':i});
 const ids=keys.filter(x=>/^soul[0-6]?[0-9]{1,2}$/.test(x));
 assert.equal(ids.length,points.length);
 for(const [j,[x,y]] of points.entries()){
  const k='soul'+(100*i+j);
  assert.ok(keys.includes(k));
  const [l,t,w,h]=pages.find(q=>q.on_tap===k).rect;
  assert.equal(l+w/2,x);assert.equal(t+h/2,y);
  assert.equal(points.filter(([u,v])=>u>=l&&v>=t&&u<l+w&&v<t+h).length,1);
 }
}
for(const [i,points] of coords.entries()){
 const snap=snapshot(M.flags,{'ue.world':1,'ue.pawn':2,'pc.field':1,'kk.ready':1,'kk.board':i,'cm.chooser':1,'cm.detail':0,'cm.stats':0,'cm.undo':0});
 const targets=pages.filter(w=>w.drop_action&&visible(w,snap));
 assert.equal(targets.length,points.length);
 assert.equal(targets.filter(w=>w.draggable).length,points.length-1);
 assert.ok(!pages.find(w=>w.on_tap==='soul'+(100*i)).draggable);
 for(let j=1;j<points.length;j++){
  const slot=targets.find(w=>w.on_tap==='soul'+(100*i+j));
  assert.equal(slot.payload,'$cm.carry'+j);
  assert.equal(M.actions[slot.drop_action].action,'kk.drop.'+(100*i+j));
 }
 assert.ok(targets.some(w=>M.actions[w.drop_action].action==='kk.drop.'+(100*i+99)));
}
assert.ok(taps({'kk.board':0,'cm.undo':1}).includes('undoSoul'));
assert.ok(!taps({'kk.board':0,'cm.undo':0}).includes('undoSoul'));
assert.ok(pages.some(w=>w.scroll&&w.draggable&&w.payload==='$cm.id{i}'));
assert.ok(!Object.values(M.actions).some(a=>a.flag==='cmd.board'||a.flag==='cmd.request'));
console.log("All boards: socket geometry, fixed leaders, swaps, roster returns and Undo verified.");
for(const [id,x,y] of [[2,101,712],[202,326,712],[341,1239,1079]]){
 const v=snapshot(M.flags,{'kk.board':0,'@drag':1,'@drag_payload':id,'@drag_x':x,'@drag_y':y});
 assert.equal(v['cm.hand'],id*262144+Math.floor(x/4)*512+Math.floor(y/4));
 assert.equal(v['cm.moved'],1);
 const cleared=snapshot({...M.flags,'cm.cursor':v['cm.hand']},{'kk.board':0,'@drag':0});
 assert.equal(cleared['cm.hand'],0);assert.equal(cleared['cm.moved'],1);
}
console.log('Portrait drag packing and release clearing passed.');

for(let i=0;i<7;i++){
 const base={'kk.board':i,'cm.layouts':2,'cm.restorable':0};
 const blocked=taps(base);
 assert(!blocked.includes('layout6'));
 assert(!blocked.some(k=>/^soul[0-6]?[0-9]{1,2}$/.test(k)));
 assert(taps({...base,'cm.restorable':1}).includes('layout6'));
 const saved=taps({...base,'cm.layouts':1,'cm.stored0':1,'cm.stored1':0});
 assert(saved.includes('layout4')&&!saved.includes('layout5'));
}
for(const key of ['layout2','layout3'])assert(pages.some(w=>w.on_hold===key&&w.hold_ms>=650&&!w.on_tap));
console.log('Layout hold and restore gates verified.');
