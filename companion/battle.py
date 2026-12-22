"""Kakarot v1.70. All observation paths start at the local controller.
Only virtual controller buttons are used to perform moves.
"""
from PIL import Image, ImageDraw
import chrome
import math
from field import text,tex,msg

# Character portrait stems. Read the texture assigned by the HUD's material.
PORTRAITS=[('Pcl00','Piccolo'),('Gok00','Goku'),('Ghn00','Gohan'),('Ghn01','Gohan'),
           ('Vgt00','Vegeta'),('Krr00','Krillin'),('Ymc00','Yamcha'),('Trk00','Trunks'),
           ('Tsh00','Tien'),('Gtn00','Goten'),('A1800','Android 18'),('Coz00','Chiaotzu'),('Ghn12','Gohan'),('Trk01','Kid Trunks'),('Gtk00','Gotenks')]
# The module follows the game's HUD, so outfits and forms match.
FACES={'fight.who':'kk.face0','fight.ally0Who':'kk.face1','fight.ally1Who':'kk.face2','pc.who':'kk.faceP','pc.owner':'kk.faceO'}
from pathlib import Path
def skill_ids(kind):
    path=Path(__file__).resolve().parents[1]/'native/kk/kk_skills.inc'
    return [line.split('"')[1] for line in path.read_text().splitlines() if line.startswith(kind+'(')]
MOVES=skill_ids('MOVE')
# Some skills share the name of another one (tools/skillnames.py).
NAMES=dict(line.split('"')[1::2] for line in (Path(__file__).resolve().parents[1]/'native/kk/kk_names_gen.inc').read_text().splitlines() if line.startswith('NAME('))
def message(skill):
    return NAMES.get(skill,'MSG_'+skill)
FORMS=skill_ids('FORM')
ASSISTS=MOVES
# Only texture identifiers and short HUD signatures. All artwork and display strings
# are resolved by the player's local module, including the specific portrait variant.
FOES='A1600 A1700 A1800 A1801 A1802 A1900 A1901 Brs00 Brt00 Brt01 Cel00 Cel01 Cel02 Cel03 Cui00 Cui01 Ddr01 E0000 E0100 E0200 E0300 E0301 E0400 E0401 E0500 E0501 E0600 E0601 E0700 E0701 E0800 E0801 E1200 E1300 E1400 E1500 E1600 E1700 E1800 E1900 E2000 E2100 E2200 E2300 E2400 E2500 E2600 E2700 E2800 E2900 E3000 Frz00 Frz01 Frz02 Frz03 Frz04 Frz05 Ghn00 Ghn01 Ghn02 Ghn03 Ghn04 Ghn05 Ghn06 Ghn07 Ghn08 Ghn09 Ghn10 Ghn12 Ghn13 Ghn14 Ghn15 Ghn16 Ghn17 Ghn18 Gld00 Gny00 Gny01 Gok00 Gok01 Gok02 Gok03 Gok04 Jes00 Jes01 Krr00 Krr01 Krr02 Krr03 Mbo00 Mbo01 Mbo02 Mbo03 Mbo04 Npa00 Npa01 Pcl00 Pcl01 Rcm00 Rcm01 Rdt00 Sbm00 Vgt00 Vgt01 Vgt02 Vgt03 Vgt04 Vgt06 Vgt08 Vgt09 Zbn01 Zbn02'.split()
TARGETS=[["Cpl001A",4,71,117,107],
         ["Cpl002A",5,71,110,104],
         ["Cpl003A",6,86,97,103],
         ["Cpl005A",6,70,97,105],
         ["Cpl006A",7,75,110,105],
         ["Cpl011A",7,80,111,99],
         ["Cpl012A",6,82,122,100],
         ["Cpl013A",5,78,97,112],
         ["Cpl014A",8,83,110,105],
         ["Cpl017A",3,67,105,105],
         ["Cpl018A",7,68,97,100],
         ["Cpl019A",6,90,110,114],
         ["Cpl021A",7,82,101,99],
         ["Cpl022A",6,66,114,114],
         ["Cpl023A",5,74,101,105],
         ["Cpl024A",5,71,111,108],
         ["Cpl025A",13,67,117,112],
         ["Cpl028A",6,84,115,117],
         ["Cpl031A",10,65,55,100],
         ["Cpl032A",10,65,56,100],
         ["Cpl034A",4,67,108,108],
         ["Cpl041A",9,77,117,106],
         ["Cpl057B",12,65,101,116],
         ["Cpl057C",12,65,101,115],
         ["Cpl058A",15,82,114,32],
         ["Cpl058B",17,82,114,32],
         ["Cpl058C",15,82,108,32],
         ["Cpl059A",17,83,49,117],
         ["Cpl059B",17,83,50,117],
         ["Cpl059C",17,83,51,117],
         ["Cpl069A",6,66,115,101]]
CHORDS=[a+k for a in 'LRTI' for k in 'XYAB']
# AT_CharacterBase.CharacterType, separate from the save's character index.
ACTORS={1:2,2:2,3:3,4:4,5:13,6:13,7:13,8:5,9:5,10:5,21:6,22:7,23:9,24:12,25:1,42:8,43:14,47:11,52:10,106:15}
def ally_status(ws,i,x,y,tx,ty,width,visible=None,portrait_size=147):
    prefix='fight.ally'+str(i)
    show=dict(hide_bind=visible or 'fight.support'+str(i),keep_min=1,keep_max=1,x_bind='mL'+str(i))
    def art(rect,opts):
        ws.append(dict(type='image',rect=rect,src=opts[0],bind=prefix+'Who',src_names=opts,color='#FFFFFFFF',**show))
    ws.append(dict(type='image',rect=[x,y,portrait_size,portrait_size],src='',src_bind=FACES[prefix+'Who'],color='#FFFFFFFF',
                   scale_bind='mp'+str(i),**show))
    art([tx,ty,width,70],[text(width,70,33,s,'FFF2D5') for s in ['Support '+str(i+1)]+[n for _,n in PORTRAITS]])
    ws.append(dict(type='image',rect=[tx,ty+68,250,50],src='',src_bind='kk.n.al'+str(i),color='#FFFFFFFF',need_bind=prefix+'Valid',**show))

def move_sources(width,height,size,fallback,empty='',rows=MOVES):
    base=text(width,height,size,fallback,'FFF9ED','l','s190900')
    # The base English message table predates these update-only rows.
    extra={'C001A_S_SKL019':'Transcendent Kamehameha','C002A_S_SKL002_LB':'Ultimate Rapid-Fire Ki Wave','C028A_S_SKL006_LB':'Limit Breaker Masenko'}
    return [base,text(width,height,size,empty,'CFAF97') if empty else base]+[
        text(width,height,size,extra[row],'FFF9ED','l','s190900') if row in extra else msg(width,height,size,message(row),'FFF9ED','l','s190900') for row in rows]


def reader(at,controller,names):
    ui=controller+['0x2c0','0x498']
    p,e=ui+['0x3c8'],ui+['0x3d0']
    m=e+['0x698']
    d={}
    def point(k,path,typ='u64',**args):
        at('fight.'+k,path,typ,**args)
    point('world',m+['0xc0'])
    point('party',m+['0x330'])
    point('list',m+['0x338'])
    point('count',m+['0x340'],'u32')
    point('capacity',m+['0x344'],'u32')
    point('target',e+['0x538'])
    point('hero',p+['0x558'])
    # Scripted fights (Piccolo vs Raditz) leave EnemyMembers empty.
    # The HUD retains its target and bars after combat, so require Visible.
    point('enemyVisibility',e+['0xc3'],'u8')
    for name,base,off in [('hp',p,'0x4d0'),('ki',p,'0x4d8'),('enemy',e,'0x4d0'),('stun',e,'0x4c8')]:
        point(name,base+[off,'0x414'],'f32')
        point(name+'Max',base+[off,'0x418'],'f32')
    d['members']='fight.party > 0 && fight.list > 0 && fight.count > 0 && fight.count <= fight.capacity && fight.capacity <= 256'
    # Open-world encounters retain EnemyMembers on Game Over.
    d['active']=('fight.hp > 0 && ue.world > 0 && fight.world == ue.world && (fight.members || '
                 '(fight.enemyVisibility == 3 && fight.target > 0 && fight.hero > 0 && '
                 'fight.hero == ue.pawn && fight.enemyMax > 0))')
    d['locked']='fight.active && fight.enemyVisibility == 3 && fight.target > 0 && fight.enemyMax > 0'
    d['targetHpVisible']='fight.locked && fight.enemy >= 0 && fight.enemy <= fight.enemyMax'
    for i,off in enumerate(['0x438','0x440']):
        point('ally'+str(i),p+[off,'0x4d8'])
        # AT_UIBattleHudPlayerSpo stores remaining seconds, frozen outside combat.
        point('recast'+str(i),p+[off,'0x520'],'f32')
        d['support'+str(i)]=f'fight.ally{i} > 0 && fight.ally{i} != fight.hero'
    d['solo']='fight.support0 == 0 && fight.support1 == 0'
    # FNamePool entry starts with a two byte header and F_ or D_.
    for group,base,off in [('face',p,'0x7d0'),('foe',e,'0x828')]:
        obj=base+[off,'0x150','0xc8','0x10','0x18']
        point(group+'Block',obj,'u32',shift=16,mask=8191)
        point(group+'Index',obj,'u32',mask=65535)
        point(group+'Code',[names,dict(offset=0,stride=8,index_bind='fight.'+group+'Block'),
                            dict(offset=4,stride=2,index_bind='fight.'+group+'Index')],'u32')
    def code(s):
        return int.from_bytes(s[:4].encode(),'little')
    point('foeVariant',[names,dict(offset=0,stride=8,index_bind='fight.foeBlock'),
          dict(offset=8,stride=2,index_bind='fight.foeIndex')],'u8')
    groups=[]
    for start in range(0,len(FOES),12):
        tag='portrait'+str(start)
        d[tag]=''.join(f'fight.foeCode == {code(s)} && fight.foeVariant == {ord(s[4])} ? {j+1} : ' for j,s in enumerate(FOES[start:start+12],start))+'0'
        groups.append('fight.'+tag)
    d['portrait']='max('+',max('.join(groups)+',0'+')'*len(groups)
    d['unknownFoe']=f'fight.foeCode != {code("E000")} && fight.foeCode != {code("Rdt0")}'
    d['showCount']='fight.members && fight.unknownFoe'
    d['showDroneCount']=f'fight.members && fight.foeCode == {code("E000")}'
    point('heroType',p+['0x558','0x658'],'u32')
    d['who']='fight.heroType == 5 ? 13 : '+''.join(f'fight.faceCode == {code(s)} ? {i+1} : ' for i,(s,_) in enumerate(PORTRAITS))+'0'
    # ATSaveGame.Character.Character[slot].SkillInfo.PaletteSkills
    # v1.70 stores the four buttons in A,X,Y,B order. Resolve FNames again
    # on each sample. Menu edits take effect without a companion restart.
    save=[controller[0],'0x170','0x1ed8','0x100']
    for i,off in enumerate(('0x438','0x440')):
        a=f'ally{i}'
        point(a+'Type',p+[off,'0x4d8','0x658'],'u32')
        d[a+'Who']=f'fight.support{i} ? ('+''.join(f'fight.{a}Type == {typ} ? {who} : ' for typ,who in ACTORS.items())+'0) : 0'
    # The module resolves full FNames, including the variant and FName number.
    for n in range(16):
        point(f's{n}Hp',save+[hex(0x100+n*0x300+0x2d0)],'u32')
    d['level']=''.join(f'kk.lead == {n} ? pc.s{n}.level : ' for n in range(16))+'0'
    d['levelKnown']='fight.level > 0 && fight.level <= 999'
    for key in 'AXYB':
        d[key+'Move']='kk.skill'+key
        d[key+'Set']='fight.'+key+'Move != 1'
        # Map the equipped move to the same atlas cell in both loadouts.
        move='fight.'+key+'Move'
        default=[0,1,2,1]['XYAB'.index(key)]
        icons={'C011A_S_SKL004':0,'C011A_S_SKL003':2,'C011A_S_SKL009':1,'C001A_S_SKL001':1,
               'C001A_C_SKL001':0,'C001A_C_SKL003':0,'C001A_S_SKL006_G':2}
        d[key+'Icon']=''.join(f'{move} == {MOVES.index(skill)+2} ? {cell} : ' for skill,cell in icons.items())+str(default)
        d['form'+key]=f'kk.form{key} >= 2'
        d['formName'+key]=f'max(0, kk.form{key} - 1)'
    d['hasForms']=' || '.join('fight.form'+k for k in 'XYAB')
    for i in range(2):
        a=f'ally{i}'
        d[a+'Slot']=f'kk.ally{i}'
        d[a+'Hp']=''.join(f'fight.{a}Slot == {n} ? fight.s{n}Hp : ' for n in range(16))+'0'
        d[a+'Valid']=f'fight.support{i} && fight.{a}Slot >= 0 && fight.{a}Hp < 100000000'
        for k in ('XY','AB')[i]:
            d['R'+k+'Move']='kk.skillR'+k
            d['R'+k+'Set']='fight.R'+k+'Move != 1'
    # The English HUD's FText contains the actual target name, including variant.
    name=e+['0x440','0x520','0x128']
    point('length',name+['0x30'],'u32')
    for i in range(25):
        point('char'+str(i),name+['0x28',hex(2*i)],'u16')
        d['letter'+str(i)]=f'fight.locked && fight.length > {i+1} && fight.length < 128 && fight.char{i} >= 32 && fight.char{i} < 127 ? fight.char{i} - 32 : 0'
    # Prefer native type for familiar labels. Keep the character-by-character
    # HUD fallback for variants that have no match.
    d['targetLabel']='fight.locked ? ('+''.join(
        f'fight.length == {n+1} && fight.char0 == {first} && fight.char2 == {third} && fight.char{n-1} == {last} ? {i+1} : '
        for i,(_,n,first,last,third) in enumerate(TARGETS))+'0) : 0'
    # Page bindings ignore the first sample after a gap. Preserve both 0
    # and 1 across loading, but never use a held value for input actions.
    points=[dict(name='fight.'+k,expr=v) for k,v in d.items()]
    points.append(dict(name='fight.route',hold_last_nonzero='fight.active',hold_gate='ue.world'))
    return points

def transient():
    return {'cmd.battle':0}

RECOVERY=list(zip([11001,11002,11003,12001,12002,12003,13001,13002,13003,12004]+list(range(12005,12016)),[33]*3+[34]*3+[35]*3+[32,34]+[33]*9+[34]))
def item_art(cell,size):
    return tex('AT/Content/Art/UI/Icon_Item/Tex/Icon_Item:@%d,%d,136,136'%(cell%6*136,cell//6*136),size,size)
def burst(i):
    # White speed lines from the middle; the page tints them. Quarter size is enough for light.
    from PIL import ImageFilter
    W2,H2=620,540
    im=Image.new('RGBA',(W2,H2),(255,255,255,[88,72,50,30,15,6][i]))
    d=ImageDraw.Draw(im);a=[215,190,150,105,60,28][i]
    for n in range(46):
        z=n*2.39996;wide=.012+.02*((n*37)%10)/10
        near=(30+70*i)*(1+.5*((n*53)%10)/10);far=760
        d.polygon([(W2/2+near*math.cos(z),H2/2+near*math.sin(z)),(W2/2+far*math.cos(z-wide),H2/2+far*math.sin(z-wide)),(W2/2+far*math.cos(z+wide),H2/2+far*math.sin(z+wide))],(255,255,255,a))
    return im.filter(ImageFilter.GaussianBlur(1)).resize((310,270),Image.LANCZOS)


def install(w,asset,action,hit,calc):
    # The game opens its palette on L/R before accepting the face button.
    # A tap starts a short, bounded sequence. No input runs while idle.
    first=len(w)
    rules=[]
    def rule(trigger,key,**args):
        rules.append(dict(flag='cmd.battle',action=action('battle.'+key,**args),every_ms=16))
    def available(k):
        if k[0]=='R':return ' && kk.cool'+('0' if k[1] in 'XY' else '1')+' != 1'
        if k[0]=='I':return ' && kk.qty'+str('AXYB'.index(k[1]))+' > 0'
        if k[0]=='T':return ' && kk.blockForm'+k[1]+' != 1'
        if k[0]=='L':return ' && kk.noKi'+k[1]+' != 1'
        return ''
    steps=[]
    leads={}
    fires=[]
    for bank,k in enumerate(CHORDS,1):
        ready=f'fight.active && floor(@flag:cmd.battle / 100) == {bank}'+available(k)
        f='cmd.'+k
        if k[0]=='T':
            # Forms count in thousands (2164 = first slot, 164 ticks left) to fit three tries.
            # Each try holds ZL + ZR for 38 ticks, presses the face button, then lets go. The next one
            # starts only if the form has not changed: a second press in the new form would revert it.
            # PC fights: a form that is taken shows in kk.revert within 0.13 s, tries are 1 s apart.
            # After a hit the game wants ZL + ZR released first. Pressing again while holding: 1 of 12.
            # Reverting (start 340) is always taken and gets a single press.
            c='@flag:cmd.battle % 1000'
            ready=f'fight.active && floor(@flag:cmd.battle / 1000) == {bank-7}'+available(k)
            same='kk.revert'+k[1]+' != 1'
            leads.setdefault('T',[]).append(calc(f+'.lead',f'{ready} && ({c} >= 116 || ({c} >= 54 && {c} <= 102) || ({c} >= 2 && {c} <= 40))'))
            fires.append((k,k[1],6,calc(f+'.fire',f'{ready} && ({c} == 302 || ({same} && ({c} == 126 || {c} == 64 || {c} == 2)))')))
            steps.append(calc(f+'.next',f'({ready} && {c} > 1 && {c} != 292 && ({c} > 126 || {same})) ? @flag:cmd.battle - 1 : 0'))
            continue
        for phase,btn,hold in [('lead',k[0],17),('fire',k[1],6)]:
            # The emulator can run many input polls between data updates.
            # Renew the modifier through the face-button press on every host.
            op='>=' if phase=='lead' else '=='
            bind=calc(f+'.'+phase,f'{ready} && @flag:cmd.battle % 100 {op} 2')
            # Peanuts Native lists no package with more than 64 enforce rules, so each press is
            # gated on its own (enabled_bind) instead of arming a shared cmd.lead / cmd.fire flag.
            if phase=='lead':
                leads.setdefault(k[0],[]).append(bind)
                continue
            fires.append((k,btn,hold,bind))
        steps.append(calc(f+'.next',f'({ready} && @flag:cmd.battle % 100 > 1) ? @flag:cmd.battle - 1 : 0'))
    # One rule per shoulder (or D-pad) press for its whole bank: four commands share it.
    for bank,binds in leads.items():
        bind=calc('cmd.lead'+bank,' || '.join(binds))
        for btn in {'T':('ZL','ZR'),'I':('DUp',)}.get(bank,(bank,)):
            rule(bank,'lead'+btn,kind='button',button=btn,frames=8 if bank=='T' else 17,enabled_bind=bind)
    for k,btn,hold,bind in fires:
        rule(k,k+'pressfire',kind='button',button=btn,frames=hold,enabled_bind=bind)
    rule('battle','step',kind='flag',flag='cmd.battle',value='$'+calc('cmd.next',' + '.join(steps)))
    # While a form is being retried any other button works and takes over.
    calc('canTap','fight.active && (@flag:cmd.battle == 0 || (@flag:cmd.battle >= 2000 && @flag:cmd.battle % 1000 < 116))')
    def tap(k):
        # The game takes a new form only after ZL + ZR have been held a while. PC fights, single presses that
        # worked while surrounded: 8 ticks 0/7, 24 0/17, 30 0/22, 34 27/44, 38 40/62, 58 5/14.
        if k[0]=='T':
            base=1000*(CHORDS.index(k)-6)
            return action('tap.'+k,kind='flag',flag='cmd.battle',value='$'+calc('cmd.'+k+'.start',f'kk.revert{k[1]} == 1 ? {base+340} : {base+164}'))
        return action('tap.'+k,kind='flag',flag='cmd.battle',value=100*(CHORDS.index(k)+1)+10)
    def gate(key,val=1):
        return dict(hide_bind=key,keep_min=val,keep_max=val) if key else {}
    def image(r,src,**opt):
        w.append(dict(type='image',rect=r,src=src,color='#FFFFFFFF',**opt))
    def label(x,y,width,h,s,size=32,col='FFF5DC',align='l',**opt):
        image([x,y,width,h],text(width,h,size,s,col,align,'s190900'),**opt)
    def value(x,y,width,h,k,scale=4,**opt):
        w.append(dict(type='value',rect=[x,y,width,h],bind='fight.'+k,text_scale=scale,color='#FFFFF5D9',**opt))
    bg=Image.new('RGBA',(1240,1080),'#24100d')
    pen=ImageDraw.Draw(bg)
    for i in range(24):
        a=i*math.pi/12
        pen.polygon([(142,100)]+[(142+1700*math.cos(z),100+1700*math.sin(z)) for z in (a,a+.126)],'#301610')
    pen.rectangle((0,0,1240,163),'#ed6113')
    pen.rectangle((0,0,1240,155),'#87260c')
    image([0,0,1240,1080],asset(bg))

    label(240,3,460,59,'Locked on',31,'FFCB49',**gate('fight.locked'))
    label(64,56,660,85,'No target locked',41,**gate('fight.locked',0))
    image([38,7,174,174],'',src_bind='kk.foeFace',x_bind='hx',y_bind='hy',scale_bind='hs',**gate('fight.locked'))
    image([236,55,550,81],'',src_bind='kk.foeName',x_bind='hn',**gate('fight.locked'))
    hp=gate('fight.targetHpVisible')
    for i in range(22):
        image([1164-20*i,12,30,54],'',src_bind='kk.eh'+str(i),**hp)
    w.append(dict(type='bar',rect=[242,141,948,26],bind='kk.damage',max_bind='fight.enemyMax',
                  color='#FFFFC454',bg='#FF210F09',frame=0,**hp))
    for shade,condition in [('98D23D','fight.targetHpVisible'),('FF6140',calc('criticalTarget','fight.targetHpVisible && fight.enemy * 4 <= fight.enemyMax')),('FFF4B2',calc('lockPulse','fight.targetHpVisible && kk.targetPulse == 1'))]:
        w.append(dict(type='bar',rect=[242,141,948,26],bind='kk.enemy',max_bind='fight.enemyMax',
                      color='#FF'+shade,bg='#00000000',frame=0,**gate(condition)))
    def key(r,k,on,title,icon=None,big=False,row=0):
        mark=len(w)
        x,y,width,height=r
        opt=gate(on)
        badge=(258 if big else 133) if icon is not None else 0
        if k[0]=='T':
            badge=99
            tile=chrome.slab(width,height,'#ffda62','#ffb330')
            ImageDraw.Draw(tile).polygon([(22,5),(badge,5),(badge-17,height-6),(5,height-6)],'#8c4012')
        else:
            tile=chrome.slab(width,height,'#693119' if badge else '#51291c','#cf8d43',badge)
        image(r,asset(tile),**opt)
        if badge:
            size=63 if k[0]=='T' else 145 if big else 85
            def symbol(cell):
                return tex('Icon_Skill00:@%d,%d,100,100'%(cell%3*100,cell//3*100),size,size)
            dynamic=dict(bind='fight.'+k[1]+'Icon',src_names=[symbol(c) for c in (0,1,5)]) if k[0]=='L' else {}
            image([x+(badge-size)//2,y+(height-size)//2,size,size],symbol(icon),**dynamic,**opt)
        left=badge+28
        tw=width-left-34
        if k[0]=='T':
            dim=calc(on+'Dim',on+' && kk.blockForm'+k[1]+' == 1')
            image(r,asset(chrome.slab(width,height,'#39373A','#777577')),**gate(dim))
            label(x+12,y,80,height,'-',42,'B5B0AC','c',**gate(dim))
            image([x+left,y,tw,height],'',src_bind='kk.formLabel'+k[1]+str(height),**opt)
        else:
            name=k[1] if k[0]=='L' else k
            image([x+left,y,tw,height],'',src_bind='kk.move'+name+str(height),**opt)
        if k[0]=='L':
            dim=calc(on+'Dim',on+' && kk.noKi'+k[1]+' == 1')
            disabled=chrome.slab(width,height,'#333235','#777577')
            ImageDraw.Draw(disabled).polygon([(22,5),(badge,5),(badge-17,height-6),(5,height-6)],'#515153')
            image(r,asset(disabled),**gate(dim))
            image([x+left,y,tw,height],'',src_bind='kk.move'+name+str(height),**gate(dim))
            image([x+badge//2-46,y+height//2-24,84,48],'',src_bind='kk.n.c'+k[1],**gate(dim))
        if k[0] in 'LT':
            glow=calc(on+'Glow',on+' && '+('kk.ready' if k[0]=='L' else 'kk.formReady')+k[1]+' == 1')
            edge=Image.new('RGBA',(width,height))
            ImageDraw.Draw(edge).line([(19,4),(width-5,4),(width-20,height-5),(5,height-5),(19,4)],'#fff278' if k[0]=='L' else '#fff9d9',7)
            image(r,asset(edge),**gate(glow))
        for q in w[mark:]:q['x_bind']=('mL' if x<300 else 'mR')+str(row)
        hit(r,tap(k),title,calc(on+'Tap','canTap && '+on+available(k)))
    # Keep the four personal slots at the near edge. Forms never replace
    # attacks or assists. Compress the lower two banks only for a full team.
    for i in range(2):
        y=206+141*i
        visible=f'fight.support{i}'
        ally_status(w,i,46,y,208,y,220,visible,132)
        frames=[]
        for phase in range(17):
            rim=Image.new('RGBA',(139,139))
            pen=ImageDraw.Draw(rim)
            pen.ellipse((3,3,135,135),outline='#51261c',width=9)
            pen.arc((3,3,135,135),-90,-89+phase*22.4,'#71eeff',8)
            frames.append(asset(rim))
        image([42,y-4,139,139],frames[0],bind='kk.clock'+str(i),src_names=frames,**gate(calc('ring'+str(i),visible+' && kk.cool'+str(i)+' == 1')))
        for j,k in enumerate(('XY','AB')[i]):
            on=calc('assist'+k,visible+' && fight.R'+k+'Set')
            x=458+j*375
            key([x,y+3,360,126],'R'+k,on,'Assist '+str(j+1),row=i)
            waiting=gate(calc('wait'+k,on+' && kk.cool'+str(i)+' == 1'))
            image([x,y+3,360,126],asset(chrome.slab(360,126,'#363036','#92827B')),**waiting)
            image([x+29,y+5,298,80],'',src_bind='kk.moveR'+k+'80',**waiting)
            image([x+30,y+77,300,41],'',src_bind='kk.countdown'+str(i),**waiting)
    calc('attackCount',' + '.join('fight.'+k+'Set' for k in 'XYAB'))
    calc('formCount',' + '.join('fight.form'+k for k in 'XYAB'))
    calc('compactTeam','fight.hasForms && fight.solo == 0')
    calc('largeSolo','fight.solo && fight.hasForms == 0 && attackCount < 4')
    # Leave a dedicated title band above each visible group, outside the hit boxes.
    def section(y,title,accent,condition):
        opt=gate(calc('show'+title.replace(' ','')+str(y),condition))
        band=Image.new('RGBA',(1172,52))
        draw=ImageDraw.Draw(band)
        for left,right in [(0,398),(774,1172)]:
            draw.rectangle((left,25,right,27),accent)
        for x in (396,409,747,760):
            draw.polygon([(x,36),(x+8,16),(x+15,16),(x+7,36)],accent)
        image([32,y,1172,52],asset(band),**opt)
        label(450,y,336,52,title,34,accent[1:],'c',**opt)

    form_layouts=[(0,540,107),(1,264,143)]
    for solo,top,step in form_layouts:
        section(top-56,'Transformations','#FFDA62',f'fight.hasForms && fight.solo == {solo}')
    attack_layouts=[
        ('normal',612,219,197,'compactTeam == 0 && (fight.hasForms || fight.solo == 0)'),
        ('compact',802,136,124,'compactTeam'),
        ('fourSolo',264,405,388,'fight.solo && fight.hasForms == 0 && attackCount == 4')]
    for mode,y,step,h,condition in attack_layouts:
        group='fight.solo && fight.hasForms == 0' if mode=='fourSolo' else condition
        section(y-56,'Super Attacks','#FFAA55',f'({group}) && attackCount > 0')
    for i,k in enumerate('XYAB'):
        title='Super attack '+str(i+1)
        icon=[0,1,5,1][i]
        rank=' + '.join('fight.'+v+'Set' for v in 'XYAB'[:i]) or '0'
        for j in range(min(i+1,3)):
            on=calc(f'solo{k}{j}',f'largeSolo && fight.{k}Set && ({rank}) == {j}')
            key([39,264+j*268,1164,241],'L'+k,on,title,icon,True,row=1+j)
        for mode,y,step,h,condition in attack_layouts:
            on=calc(mode+k,f'({condition}) && fight.{k}Set')
            key([32+i%2*595,y+i//2*step,577,h],'L'+k,on,title,icon,row=3+i//2)
        # A partially equipped transformation palette packs left to right.
        # The action always uses the actual slot, even with holes in the list.
        rank=' + '.join('fight.form'+v for v in 'XYAB'[:i]) or '0'
        for j in range(i+1):
            for solo,top,step in form_layouts:
                for single in ([True,False] if j<2 else [False]):
                    count='formCount <= 2' if single else 'formCount > 2'
                    on=calc(f'form{k}_{j}_{solo}_{int(single)}',
                            f'fight.solo == {solo} && fight.form{k} && {count} && ({rank}) == {j}')
                    y=top+(0 if single else j//2*step)
                    h=(2 if single else 1)*step-10
                    key([32+j%2*595,y,577,h],'T'+k,on,'Form '+str(i+1),2,row=1+(0 if single else j//2))
    label(80,440,1080,110,'No super attacks equipped',40,'FFF0C9','c',**gate(calc('emptyMoves','attackCount == 0 && fight.solo && fight.hasForms == 0')))
    # Keep every bank in reach, with a fixed bottom item row.
    for widget in w[first:]:
        x,y,b,h=widget['rect']
        if b==1240 and h==1080:continue
        if b==h and b>=50:
            x+=round(b*.08)
            b=round(b*.84)
        top=round(.83*y)
        height=round(.83*(y+h))-top
        if widget.get('on_tap') and height<88:
            top-=(88-height)//2
            height=88
        widget['rect']=[x,top,b,height]
    section(895,'Items','#FFDA62','fight.active')
    mark=len(w)
    for i,k in enumerate('AXYB'):
        x=30+'XYAB'.index(k)*298
        r=[x,952,286,116]
        slot='kk.item'+str(i)
        qty='kk.qty'+str(i)
        live=calc('itemLive'+k,qty+' > 0')
        image(r,asset(chrome.slab(286,116,'#383335','#796E67')))
        image(r,asset(chrome.slab(286,116,'#50271A','#F7AE55')),**gate(live))
        used=calc('itemPulse'+k,'kk.used'+str(i)+' > 0')
        image(r,asset(chrome.slab(286,116,'#70401C','#FFDF58')),**gate(used))
        # Low HP: the item to use turns green, with a slow pulse.
        heal=calc('healNow'+k,f'kk.heal == {i+1} && '+used+' == 0')
        image(r,asset(chrome.slab(286,116,'#2F6B28','#A5F564')),**gate(heal))
        image(r,asset(chrome.slab(286,116,'#4C9A3C','#F4FFC9')),**gate(calc('healPulse'+k,heal+' && kk.healPulse')))
        label(x,952,286,116,'Empty',29,'BBAEA0','c',**gate(slot,0))
        image([x+13,972,76,76],'',bind=slot,src_names=['']+[item_art(cell,76) for _,cell in RECOVERY])
        image([x+87,961,184,51],'',bind=slot,src_names=['']+[msg(184,51,27,'Item_'+str(id_)+'_Name') for id_,_ in RECOVERY])
        image([x+92,1008,100,46],'',src_bind='kk.n.b'+str(i),**gate(calc('itemHas'+k,slot+' > 0')))
        label(x+184,1009,76,46,'-1',29,'FFEB95','c',**gate(used))
        label(x+166,1009,104,46,'Heal',29,'F4FFC9','c',**gate(heal))
        hit(r,tap('I'+k),'Use battle item '+str(i+1),calc('useItem'+k,'canTap && '+live+' && '+used+' == 0 && kk.itemWait'+str(i)+' != 1'))
    for q in w[mark:]:q['y_bind']='mI'
    # One target down, and the light of a new form over everything.
    image([784,6,440,140],text(440,140,100,'K.O.!','FFE14A','c','s7A1204'),rotate=-7,scale_bind='mm',need_bind='mn')
    rays=[asset(burst(i)) for i in range(6)]
    image([0,0,1240,1080],rays[0],src_names=[rays[0]]+rays,bind='mg',need_bind='mg',tint_bind='mh',tint_colors=['#FFFFDC50','#FFFF5A46','#FF5AD2FF','#FFFFFFFF'])
    return dict(enforce=rules,page_binds=[dict(point='fight.route',equals=1,
        when_equal=dict(page='fight'),when_not_equal=dict(page='live'))])
