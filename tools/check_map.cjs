const assert = require('node:assert/strict');
const {M, snapshot, visible} = require('../build/engine.cjs');
const widgets = M.pages.find(p=>p.id==='live').widgets;
const field = {'kk.at':0,'ue.world':8,'ue.pawn':9,'pc.field':6,'fight.world':8,'fight.hero':9,
    'kk.storyId':0,'kk.worldOpen':1,'fight.hp':80,'fight.enemyVisibility':1,'kk.keyOpen':0,'kk.card':0,'kk.focusing':0,'kk.ready':1};
function taps(values){
    const view=snapshot(M.flags,{...field,...values});
    return widgets.filter(w=>w.on_tap&&visible(w,view)).map(w=>w.on_tap);
}
for(const ready of [0,1]){
    for(const travel of [0,1]){
        const actions=taps({'kk.ready':ready,'kk.worldReady':travel});
        assert(actions.includes('kk_at_1'));assert(!actions.includes('kk_world'));
        for(const key of ['kk_zoom_in','kk_zoom_out','kk_center'])
            assert.equal(actions.includes(key),!!ready);
    }
}
assert(!taps({'kk.worldOpen':0,'kk.worldReady':1}).includes('kk_at_1'));
// The stories sold separately open the game's own World Map or Fast Travel map.
for(const story of [3,8]){
  const at={'kk.storyId':story,'kk.worldOpen':story<7?1:0};
  assert(taps({...at,'kk.fastTravel':1}).includes('kk_world'));
  assert(!taps({...at,'kk.fastTravel':1}).includes('kk_at_1'));
  assert(!taps({...at,'kk.fastTravel':0}).includes('kk_world'));
}
assert(taps({'kk.worldOpen':0}).includes('kk_areaInfo'));
for(const key of ['kk.focusing','kk.card']){
    assert(!taps({'kk.worldReady':1,[key]:1}).includes('kk_world'));
}
for(const pulse of [0,1,2]){
    const view=snapshot(M.flags,{...field,'kk.worldPulse':pulse});
    assert.equal(view.mapPressMinus,Number(pulse===1));
    assert.equal(view.mapPressX,Number(pulse===2));
}
assert.equal(M.actions.kk_world.flag,'cmd.world');
assert.equal(M.actions.kk_zoom_in.value,1);
assert.equal(M.actions.kk_zoom_out.value,2);
console.log('Map control gates, unmapped travel, zoom and exclusive travel pulses passed.');

for(const sheet of [1,2]){
 const keys=taps({'kk.keyOpen':1,'kk.sheet':sheet,'kk.worldReady':1});
 for(let i=1;i<=8;i++)assert(keys.includes('kk_filter_'+i));
 for(const id of ['kk_place','kk_world','kk_zoom_in','kk_zoom_out','kk_center','kk_track'])assert(!keys.includes(id));
 assert(keys.includes('kk_filter_'+(sheet+8)));
}
assert(taps({'kk.chipOn':1,'kk.hasObjective':0}).includes('kk_untrack'));
assert(taps({}).includes('kk_areaInfo'));
assert(!taps({'kk.keyOpen':0}).some(k=>k.startsWith('kk_filter')));
console.log('Area visits, tracking and eight filters verified.');

for(const hunt of [0,1])for(const card of [0,1]){
 const acts=taps({'kk.hunt':hunt,'kk.card':card,'kk.worldReady':1}).map(a=>M.actions[a]?.action);
 assert(acts.includes('kk.hunt'));
 assert.equal(acts.includes('kk.nearest'),!!hunt&&!card);
 assert.equal(acts.includes('kk.key'),!hunt&&!card);
 assert.equal(acts.includes('kk.place'),!hunt&&!card);
}
console.log('Hunt, exit, nearest and ordinary map controls verified.');

for(const mode of [1,2,3,4,5,6,7,8]){
 const keys=taps({'kk.at':mode,'kk.atTravel':1,'kk.worldReady':1});
 for(const k of ['kk_place','kk_key','kk_zoom_in','kk_sel','kk_areaInfo'])assert(!keys.includes(k));
 assert.equal(keys.includes('kk_world'),mode===5);
 assert.equal(keys.includes('kk_at_34'),mode===3);
 assert.equal(keys.includes('kk_at_32'),mode===5||[1,2,4,7,8].includes(mode));
 if(mode===6)assert(!keys.some(k=>k.startsWith('kk_at_')));
}
console.log('Atlas touch isolation, travel and single-tap dialog verified.');
