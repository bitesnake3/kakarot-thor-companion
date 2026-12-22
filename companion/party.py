"""Party and character pages. Direct field edits and checked menu destinations."""
import json, math
from pathlib import Path
from PIL import Image,ImageDraw
import battle,chrome
from field import text,msg,tex
from menu import tabs,skill_badge,gate,image,GOLD,DARK,CREAM

DATA=json.loads(Path(__file__).with_name('skilltree.json').read_text())
PASS=list(DATA['passive'])
FLAGS=dict(bagTab=0,knowPick=0,fighter=0,treePick=0,slotPick=0,**{"cmd.open":0,"cmd.kit":0})
PAGES={'kits':'Loadouts','tree':'Skill Tree','know':'Know-How','roster':'Fighters','lineup':'Change party'}
def reader(at,world,names):
    def word(s,p):return int.from_bytes(s[p:p+4].encode(),'little')
    out=[]
    save=[world,'0x170','0x1ed8','0x100']
    hud=[world,'0x170','0x38','0x0','0x30','0x2c0','0x4a0']
    at('pc.top',hud+['0x688'])
    at('pc.topVis',hud+['0x688','0xc3'],'u8')
    at('pc.field',hud)
    # ATSaveGameIndividualCharacter, with Status and Boost inline.
    for i in range(16):
        base=0x100+0x300*i
        for key,off in [('level',0x2c0),('exp',0x2c8),
                        ('hpUp',0x2e0),('kiUp',0x2e4),('atk',0x2e8),('def',0x2ec),
                        ('range',0x2f0),('guard',0x2f4),('learned',0x108)]:
            at(f'pc.s{i}.{key}',save+[hex(base+off)],'u64' if key=='exp' else 'u32')
        if i not in (0,7):continue
        for j in range(8):
            k=f'pc.s{i}.pass{j}'
            path=save+[hex(base+0x110+8*j)]
            at(k,path,'u32')
            at(k+'N',save+[hex(base+0x114+8*j)],'u32')
            at(k+'Block',path,'u32',shift=16,mask=8191)
            at(k+'Index',path,'u32',mask=65535)
            for off in (2,6,18):
                at(k+'W'+str(off),[names,dict(offset=0,stride=8,index_bind=k+'Block'),
                   dict(offset=off,stride=2,index_bind=k+'Index')],'u32')
            # The ordinary IDs differ in the first eight bytes. Automatic
            # transformations also need the suffix and the FName number.
            groups={}
            for idx,s in enumerate(PASS,2):
                groups.setdefault(word(s,0),[]).append((s,idx))
            e=''
            for a,pairs in groups.items():
                e+=f'{k}W2 == {a} ? ('
                for s,idx in pairs:
                    e+=f'{k}W6 == {word(s,4)}'
                    if s.startswith('P_Z20'):
                        e+=f' && {k}W18 == {word(s,16)} && {k}N == {int(s[-1])+1 if len(s)>20 else 0}'
                    e+=f' ? {idx} : '
                e+='1) : '
            out.append(dict(name=k+'Name',expr=f'{k} == 0 ? 0 : '+e+'1'))
    return out

def menu_rules(action,calc):
    # The module checks the active page, world, menu and cursor before each step.
    rules=[]
    for i,key in enumerate(('Plus','DDown','A','X','B','DUp'),1):
        extra=' || kk.worldPulse == 2' if key=='X' else ''
        gate=calc('route.'+key,f'pc.pad && (kk.pulse == {i} || kk.atPulse == {i}{extra})')
        rules.append(dict(flag='cmd.open',action=action('route.'+key,kind='button',button=key,frames=3,enabled_bind=gate),every_ms=16))
    calc('route.normal','kk.returning || (pc.pad && kk.picking) ? @flag:cmd.open : pc.pad && (kk.opening || @flag:cmd.open % 1000 > 990) && @flag:cmd.open % 1000 > 1 ? @flag:cmd.open - 1 : 0')
    calc('route.keep','kk.atDrive ? 1 : route.normal')
    rules.append(dict(flag='cmd.open',action=action('route.done',kind='flag',flag='cmd.open',value='$route.keep'),every_ms=16))
    drag=calc('route.drag','pc.pad && pc.top == 0 && @flag:cmd.open == 0 && (kk.lineRequest > 0 || kk.atDrive)')
    rules.append(dict(flag='cmd.wake',action=action('route.swap',kind='flag',flag='cmd.open',value='$'+calc('route.arm','kk.atDrive ? 1 : kk.lineRequest'),enabled_bind=drag),every_ms=16))
    for idx,bank in enumerate('AB',1):
        save=calc('saveKit'+bank,f'@flag:cmd.kit == {idx} && kk.kitReady && pc.pad && pc.top == 0')
        for kind in ['Moves','Forms','P0','P1','P2','P3']:
            key='kit'+bank+kind
            rules.append(dict(flag='cmd.kit',action=action('store'+key,kind='flag',flag=key,value='$kk.kit'+kind,enabled_bind=save),every_ms=16))
    rules.append(dict(flag='cmd.kit',action=action('store.end',kind='flag',flag='cmd.kit',value=0),every_ms=16))
    return rules

def common(calc):
    calc('pc.choice','@flag:fighter == 1 && fight.support0 ? 1 : (@flag:fighter == 2 && fight.support1 ? 2 : 0)')
    calc('pc.who','pc.choice == 1 ? fight.ally0Who : pc.choice == 2 ? fight.ally1Who : fight.who')
    calc('pc.slot','pc.choice == 1 ? fight.ally0Slot : pc.choice == 2 ? fight.ally1Slot : kk.lead')
    for name in ['level','exp','hpUp','kiUp','atk','def','range','guard','learned']:
        calc('pc.'+name,''.join(f'pc.slot == {i} ? pc.s{i}.{name} : ' for i in range(16))+'0')
    calc('pc.valid','pc.slot >= 0 && pc.level > 0 && pc.level <= 999')
    calc('pc.pad','fight.active == 0 && ue.world > 0 && ue.pawn > 0 && pc.field > 0')
    calc('pc.party','@flag:slotPick == 0')
    calc('pc.edit','@flag:slotPick > 0')

class Screen:
    def __init__(self,id,ws,asset,hit,go,action,calc):
        self.ws,self.asset,self.hit,self.go,self.action,self.calc=ws,asset,hit,go,action,calc
        self.id=id
        self.counter=0
    def cond(self,expr):
        self.counter+=1
        return self.calc('v'+self.id+str(self.counter),expr)
    def img(self,r,src,g=None,**opts):
        image(self.ws,r,src,**(gate(g) if g else {}),**opts)
    def own(self,x,y,im,g=None):
        self.img([x,y,*im.size],self.asset(im),g)
    def txt(self,x,y,w,h,label,size=32,c=CREAM,a='l',g=None):
        self.img([x,y,w,h],text(w,h,size,label,c,a,'-' if c==DARK else 's221004'),g)
    def choices(self,r,bind,srcs,g=None):
        self.img(r,srcs[0],g,bind=bind,src_names=srcs)
    def val(self,x,y,k,g=None,scale=4,**opt):
        self.ws.append(dict(type='value',rect=[x,y,1,42],align='right',bind=k,text_scale=scale,color='#FFFFF2CD',**(gate(g) if g else {}),**opt))
    def drift(self,first,**kw):
        for w in self.ws[first:]:w.update(kw)
    def pick(self,k,v):
        return self.action('pc.'+k+str(v),kind='flag',flag=k,value=v)
    def btn(self,x,y,w,h,label,dest,on=False,g=None):
        self.own(x,y,chrome.pill(w,h,on),g)
        self.txt(x+12,y,w-24,h,label,32,DARK if on else CREAM,'c',g)
        self.hit([x,y,w,h],dest,label,g)
    def title(self,y,s,g=None,col=GOLD):
        band=Image.new('RGBA',(1172,50));pen=ImageDraw.Draw(band)
        for x in (0,776):pen.rectangle((x,24,x+396,26),'#'+col)
        for x in (394,407,750,763):pen.polygon([(x,35),(x+8,15),(x+15,15),(x+7,35)],'#'+col)
        self.own(32,y-25,band,g)
        self.txt(458,y-25,320,50,s,33,col,'c',g)
    def actor(self,key,x,y,size,tx,ty,w,g=None):
        self.img([x,y,size,size],'',g,src_bind=battle.FACES[key])
        self.choices([tx,ty,w,65],key,[text(w,65,43 if size>150 else 33,n,CREAM) for n in ['Fighter']+[n for _,n in battle.PORTRAITS]],g)
    def base(self):
        bg=Image.new('RGBA',(1240,936),'#24100d');pen=ImageDraw.Draw(bg)
        for i in range(24):
            a=i*math.pi/12
            pen.polygon([(140,90)]+[(140+1600*math.cos(b),90+1600*math.sin(b)) for b in (a,a+.126)],'#301610')
        pen.rectangle((0,0,1240,197),'#ed6113');pen.rectangle((0,0,1240,189),'#87260c')
        self.own(0,0,bg)
    def header(self,team=False):
        g='pc.party' if team else None
        self.actor('fight.who' if team else 'pc.who',33,6,178,228,25,220,g)
        self.img([228,96,200,60],'',self.cond('pc.party && fight.levelKnown') if team else 'pc.valid',src_bind='kk.n.leadLv' if team else 'kk.n.lv')
        if team:
            for i,(k,c) in enumerate([('hp','98D23D'),('ki','69E6FB')]):
                y=14+i*86
                self.txt(464,y,70,54,k.upper() if not i else 'Ki',31,GOLD,'l',g)
                self.img([535,y,340,54],'',g,src_bind='kk.n.'+k)
                self.ws.append(dict(type='bar',rect=[465,y+56,410,18],bind='m'+k,max_bind='fight.'+k+'Max',color='#FF'+c,bg='#FF190D09',frame=0,**gate(g)))
            self.btn(904,12,301,78,'Change party',self.go('lineup'),False,g)
            self.btn(904,100,301,78,'Loadouts',self.go('kits'),False,g)
        else:
            for j,(name,k) in enumerate([('EXP','exp'),('Skills learned','learned')]):
                self.txt(472,22+76*j,255,60,name,29,GOLD,'l','pc.valid')
                self.img([675 if not j else 705,22+76*j,190 if not j else 160,60],'','pc.valid',src_bind='kk.n.'+k)
            if self.id=='tree':
                self.btn(895,10,310,80,'Switch fighter',self.go('roster'))
                self.btn(895,99,310,80,'Upgrades',self.pick('treePick',20000),True)
            else:self.btn(895,49,310,91,'Switch fighter',self.go('roster'))
            for i,(p,n) in enumerate([('character','Stats'),('tree','Skill Tree'),('know','Know-How')]):
                self.btn(34+396*i,219,377,83,n,self.go(p),p==self.id)
            if self.id!='tree':skill_badge(self.ws,self.asset,755,208,self.cond('kk.skills && @flag:fighter == 0'))
    def move(self,x,y,w,h,k,slot,g):
        form=k.startswith('T');assist=k.startswith('R')
        badge=0 if assist else 91
        im=chrome.slab(w,h,'#ffda62' if form else '#51291c' if assist else '#643019','#cd8541',badge)
        if form:ImageDraw.Draw(im).polygon([(22,5),(91,5),(74,h-6),(5,h-6)],'#8c4012')
        self.own(x,y,im,g)
        if badge:
            def icon(i):return tex('Icon_Skill00:@%d,%d,100,100'%(i%3*100,i//3*100),58,58)
            if form:self.img([x+22,y+(h-58)//2,58,58],icon(2),g)
            else:self.choices([x+22,y+(h-58)//2,58,58],'fight.'+k+'Icon',[icon(i) for i in (0,1,5)],g)
        width=w-badge-50
        if form:
            src=[text(width,h,32,'Empty',DARK)]+[(text(width,h,33,'Potara',DARK) if s=='C001A_S_SKL018' else msg(width,h,33,'MSG_'+s,DARK)) for s in battle.FORMS]+[text(width,h,32,'Form '+str(slot-4),DARK)]
            bind=self.calc('pc.form'+k[1],f'fight.form{k[1]} ? (fight.formName{k[1]} > 0 ? fight.formName{k[1]} : {len(battle.FORMS)+1}) : 0')
            self.choices([x+badge+24,y,width,h],bind,src,g)
        else:
            self.img([x+badge+24,y,width,h],'',g,src_bind='kk.move'+k+str(h))
        label=self.ws.pop()
        tap=self.pick('slotPick',slot)
        drop=self.action('swap'+str(slot),kind='module',action='kk.swap.'+str(slot),argument='$payload')
        self.hit([x,y,w,h],tap,'Inspect '+k,g)
        self.ws[-1].update(drop_action=drop,highlight_color='#FFBEFF47',frame=4)
        label.update(draggable=True,payload=slot,drag_scale=1.06)
        self.ws.append(label)
    def kits(self):
        self.actor('fight.who',33,6,178,230,24,470)
        self.txt(232,95,570,75,'Loadouts',33,GOLD)
        self.btn(895,49,310,91,'Back',self.go('team'))
        home=self.calc('kit.home','kk.kitView == 0')
        review=self.calc('kit.review','kk.kitView > 0')
        for j,bank in enumerate('AB'):
            x=30+j*597
            self.own(x,212,chrome.panel(580,680),home)
            self.txt(x+22,228,536,61,'Set '+bank,36,GOLD,'c',home)
            k='kk.kit'+bank
            for i in range(8):
                self.img([x+30,294+54*i,518,50],'',self.cond('kit.home && '+k+' > 0'),src_bind=k+str(i))
            self.txt(x+30,399,520,107,'No saved moves',35,CREAM,'c',self.cond('kit.home && '+k+' == 0'))
            self.txt(x+30,522,520,81,'Hold the button to save this setup',26,GOLD,'c',self.cond('kit.home && '+k+' == 0'))
            self.img([x+25,725,530,45],'',self.cond('kit.home && '+k+' > 0'),src_bind=k+'Info')
            self.btn(x+20,773,274,91,'Hold to save',self.pick('cmd.kit',j+1),False,self.cond('kit.home && kk.kitReady'))
            a=self.ws[-1];a.update(on_hold=a.pop('on_tap'),hold_ms=650)
            self.btn(x+305,773,253,91,'Load',self.action('kit'+bank,kind='module',action='kk.kit',argument=j+1),True,self.cond('kit.home && '+k+' == 1 && kk.kitReady'))
            for state,word in [(2,'Can’t use now'),(3,'Equipped')]:
                self.txt(x+292,776,268,80,word,29,GOLD,'c',self.cond('kit.home && '+k+' == '+str(state)))
        self.img([78,891,1084,43],'',src_bind='kk.kitNotice')
        self.own(32,212,chrome.panel(1176,674),review)
        self.img([105,237,1030,70],'',review,src_bind='kk.kitTitle')
        for i in range(4):
            key='kk.diff'+str(i)
            show=self.cond('kit.review && '+key)
            y=322+i*110
            self.own(60,y,chrome.slab(1120,96),show)
            for x,w,part in [(74,253,'Slot'),(332,390,'From'),(764,390,'To')]:
                self.img([x,y+10,w,75],'',show,src_bind=key+part)
            self.txt(720,y,44,96,'>',32,GOLD,'c',show)
        for n,x,w,word,g in [(4,66,248,'Cancel',review),(5,328,204,'Prev',self.cond('kit.review && kk.kitMore')),(6,547,204,'Next',self.cond('kit.review && kk.kitMore')),(3,767,402,'Apply set',self.cond('kit.review && kk.applyKit'))]:
            self.btn(x,777,w,85,word,self.action('reviewKit'+str(n),kind='module',action='kk.kit',argument=n),n==3,g)
    def party(self):
        self.header(True)
        self.calc('pc.forms','fight.hasForms || kk.learnedForm')
        for i in range(2):
            y=204+119*i
            g=self.cond(f'pc.party && fight.support{i}')
            self.actor(f'fight.ally{i}Who',45,y,110,182,y-3,243,g)
            self.img([182,y+56,250,50],'',self.cond(f'pc.party && fight.ally{i}Valid'),src_bind='kk.n.al'+str(i))
            for j,k in enumerate(('XY','AB')[i]):
                self.move(440+j*388,y+4,374,99,'R'+k,9+2*i+j,g)
            self.txt(35,y+4,1169,99,'Support '+str(i+1)+'   /   Not assigned',31,'DAAF80','c',self.cond(f'pc.party && fight.support{i} == 0 && fight.solo == 0'))
        for solo in [0,1]:
            g=self.cond(f'pc.party && fight.solo == {solo} && pc.forms')
            y=464 if not solo else 240
            self.title(y,'Transformations',g)
            for j,k in enumerate('XYAB'):
                self.move(32+j%2*595,y+30+j//2*(100+55*solo),577,89+55*solo,'T'+k,j+5,g)
        for solo,forms,y,step in [(0,1,699,100),(0,0,464,216),(1,0,247,323),(1,1,608,145)]:
            g=self.cond(f'pc.party && fight.solo == {solo} && pc.forms == {forms}')
            self.title(y,'Super Attacks',g,'FFAA55')
            for j,k in enumerate('XYAB'):
                self.move(32+j%2*595,y+30+j//2*step,577,step-11,k,j+1,g)
        self.editor()
    def editor(self):
        g='pc.edit'
        pick='@flag:slotPick'
        self.calc('pc.owner',pick+' <= 8 ? fight.who : '+pick+' <= 10 ? fight.ally0Who : fight.ally1Who')
        self.actor('pc.owner',33,6,178,230,24,470,g)
        titles=['']+[f'Super Attack {i+1}' for i in range(4)]+[f'Transformation {i+1}' for i in range(4)]+[f'Support Attack {i%2+1}' for i in range(4)]
        self.choices([232,95,570,75],self.calc('pc.pick',pick),[text(570,75,33,s,GOLD) for s in titles],g)
        self.btn(895,49,310,91,'Done',self.pick('slotPick',0),True,g)
        self.title(241,'Equipped',g)
        self.own(33,283,chrome.panel(1174,122),g)
        for c in range(3):
            guard=self.cond(f'pc.edit && {pick} > {4*c} && {pick} <= {4*c+4}')
            sources=battle.move_sources(1090,110,42,'Unidentified skill','Empty',battle.MOVES if c==0 else battle.ASSISTS) if c!=1 else [text(1090,110,40,'Empty')]+[(text(1090,110,40,'Potara') if s=='C001A_S_SKL018' else msg(1090,110,40,'MSG_'+s)) for s in battle.FORMS]+[text(1090,110,40,'Transformation')]
            binds=[('pc.form'+k if c==1 else 'fight.'+('R' if c==2 else '')+k+'Move') for k in 'XYAB']
            bind=self.calc(f'pc.equipped{c}',''.join(f'{pick} == {4*c+i+1} ? {b} : ' for i,b in enumerate(binds))+'0')
            self.choices([78,289,1090,110],bind,sources,guard)
        self.txt(45,487,1150,92,'Field editing unavailable for this slot.',34,GOLD,'c',self.cond('pc.edit && kk.quick == 0'))
        active=self.cond('pc.edit && pc.pad && pc.top == 0 && kk.quick')
        self.quick_controls(active)
    def quick_controls(self,active):
        browsing=self.cond(active+' && kk.quickConfirm == 0')
        confirm=self.cond(active+' && kk.quickConfirm')
        def quick(i):
            return self.action('quick'+str(i),kind='module',action='kk.quick',argument=i)
        self.img([280,412,680,64],'',browsing,src_bind='kk.quickPage')
        for i in range(4):
            x,y=33+i%2*595,482+i//2*131
            gate=self.cond(f'{browsing} && kk.quickOn{i}')
            self.own(x,y,chrome.slab(578,119,'#422214','#DD8F46',32),gate)
            self.img([x+48,y+11,502,40],'',gate,src_bind='kk.quickHint'+str(i))
            self.img([x+48,y+48,502,60],'',gate,src_bind='kk.quickName'+str(i))
            self.hit([x,y,578,119],quick(i+1),'Select skill',gate)
        nav=self.cond(browsing+' && kk.quickMore')
        self.btn(34,765,374,112,'Previous',quick(5),False,nav)
        self.btn(433,765,374,112,'Next',quick(6),False,nav)
        self.btn(832,765,374,112,'Unequip',quick(7),False,self.cond(browsing+' && kk.quickRemove'))

        self.own(34,434,chrome.panel(1172,280),confirm)
        self.img([58,454,502,60],'',confirm,src_bind='kk.quickTarget')
        self.img([58,528,510,66],'',confirm,src_bind='kk.quickPrompt')
        self.img([58,610,510,57],'',confirm,src_bind='kk.quickCost')
        self.img([628,501,510,148],'',confirm,src_bind='kk.quickDesc')
        self.btn(126,744,484,125,'Cancel',quick(8),False,confirm)
        self.btn(630,744,484,125,'Confirm',quick(9),True,confirm)
    def shortcut(self,x,y,w,h,label,goal,condition='1'):
        on=self.cond(condition+' && pc.pad && pc.top == 0 && @flag:cmd.open == 0')
        self.btn(x,y,w,h,label,self.pick('cmd.open',1000*goal+999),True,on)
    def lineup(self):
        idle=self.cond('kk.partyBusy == 0')
        open_=self.cond('kk.picking && pc.pad && kk.edit.party')
        choose=self.cond(open_+' && kk.candidate == 0')
        review=self.cond(open_+' && kk.candidate > 0')
        wait=self.cond('kk.partyBusy && kk.picking == 0')
        self.txt(43,32,825,130,'Change party',46,CREAM,'l',idle)
        self.btn(905,46,295,96,'Back',self.go('team'),False,idle)
        self.txt(43,32,1154,130,'Change party',44,GOLD,'c',wait)
        self.txt(43,390,1154,130,'Waiting for the party menu...',37,CREAM,'c',wait)
        for i,key in enumerate(['fight.who','fight.ally0Who','fight.ally1Who']):
            x=33+397*i
            role=['Leader','Support 1','Support 2'][i]
            self.own(x,270,chrome.slab(377,215),idle)
            self.actor(key,x+13,308,140,x+159,362,196,self.cond(f'{idle} && {key} > 0'))
            self.txt(x+164,305,185,60,role,27,GOLD,'l',idle)
            self.txt(x+164,362,185,65,'Empty',31,'CEAD95','l',self.cond(f'{idle} && {key} == 0'))
            ready=self.cond(idle+' && pc.pad && pc.top == 0 && @flag:cmd.open == 0')
            if i:
                self.btn(x,515,377,98,'Change',self.pick('cmd.open',4999+1000*i),True,self.cond(f'{ready} && {key} != 0'))
                self.btn(x,515,377,98,'Add support',self.pick('cmd.open',4999+1000*i),True,self.cond(f'{ready} && {key} == 0'))
            else:
                self.btn(x,515,377,98,'Change',self.pick('cmd.open',4999),True,ready)
            self.txt(42,30,1156,133,role,49,GOLD,'c',self.cond(f'{review} && kk.partySlot == {i}'))
            # A drag is a request to the same validated party picker as a tap.
            swap=self.cond(f'{ready} && {key} > 0')
            self.img([x+13,308,140,140],'',swap,src_bind=battle.FACES[key])
            self.ws[-1].update(draggable=True,payload=i+1,drag_scale=1.15)
            drop=self.action('lineDrop'+str(i),kind='module',action='kk.line.'+str(i),argument='$payload')
            self.ws.append(dict(type='rect',rect=[x,270,377,215],color='#00000000',frame=4,highlight_color='#FFBEFF47',drop_action=drop,
                                on_tap=self.pick('cmd.open',4999+1000*i),**gate(ready)))
            target=self.cond(f'{choose} && kk.partySlot == {i}')
            self.own(x,26,chrome.slab(377,153),choose)
            self.own(x,26,chrome.slab(377,153,'#844514','#FFDE52'),target)
            self.txt(x+143,47,212,55,role,29,GOLD,'l',choose)
            self.actor(key,x+11,40,122,x+143,89,213,self.cond(f'{choose} && {key} > 0'))
            self.txt(x+143,93,196,50,'Empty',28,CREAM,'l',self.cond(f'{choose} && {key} == 0'))
            drop=self.action('pickDrop'+str(i),kind='module',action='kk.join.'+str(i),argument='$payload')
            self.ws.append(dict(type='rect',rect=[x,26,377,153],color='#00000000',frame=5,drop_action=drop,highlight_color='#FFBEFF47',**gate(choose)))
        self.txt(40,644,1160,73,'Drag portraits to swap. Tap a slot to browse the roster.',31,CREAM,'c',idle)
        self.shortcut(302,759,636,110,'Open Party in game',2,idle)
        def pick(i):
            return self.action('lineup'+str(i),kind='module',action='kk.party',argument=i)
        actors=battle.PORTRAITS+[('Trk01','Kid Trunks')]
        def card(key,x,y,w,h,g,face):
            self.own(x,y,chrome.slab(w,h,'#482419','#c58343'),g)
            size=h-16
            self.img([x+12,y+8,size,size],'',g,src_bind=face)
            width=w-size-39
            self.choices([x+size+17,y,width,h],key,[text(width,h,33 if h<160 else 47,n,CREAM,'c') for n in ['Fighter']+[n for _,n in actors]],g)
        for i in range(12):
            x,y=34+397*(i%3),220+141*(i//3)
            k='kk.pick'+str(i)
            g=self.cond(f'{choose} && {k} > 0 && {k} < 15')
            card(k,x,y,377,130,g,'kk.pf'+str(i))
            self.hit([x+4,y,369,130],pick(i+1),'Choose fighter',g)
            self.img([x+12,y+8,114,114],'',g,src_bind='kk.pf'+str(i))
            self.ws[-1].update(draggable=True,payload=i+1,drag_scale=1.14)
        self.btn(52,798,451,99,'Cancel',pick(15),False,choose)
        self.btn(682,798,506,99,'Remove support',pick(17),False,self.cond(choose+' && kk.removeSupport'))
        self.txt(40,255,1160,98,'Use this fighter in this slot?',42,CREAM,'c',self.cond(review+' && kk.candidate != 15'))
        card('kk.candidate',252,383,736,247,self.cond(review+' && kk.candidate != 15'),'kk.pfC')
        self.txt(40,375,1160,120,'Remove this support from the party?',42,CREAM,'c',self.cond(review+' && kk.candidate == 15'))
        self.btn(135,733,446,123,'Back',pick(14),False,review)
        self.btn(659,733,446,123,'Confirm',pick(16),True,review)
    def roster(self,party):
        self.txt(43,32,825,130,'Change party' if party else 'Switch fighter',46)
        self.btn(905,46,295,96,'Back',self.go('team' if party else 'character'))
        self.title(249,'Current team')
        for i,k in enumerate(['fight.who','fight.ally0Who','fight.ally1Who']):
            x=33+397*i
            g=self.cond(k+' > 0')
            self.own(x,296,chrome.slab(377,180))
            self.actor(k,x+16,318,135,x+164,378,186,g)
            self.txt(x+167,320,182,60,['Leader','Support 1','Support 2'][i],25,GOLD)
            self.txt(x+167,378,182,65,'Empty',28,'CEAD95','l',self.cond(k+' == 0'))
            if not party:
                self.btn(x,512,377,97,'Select',self.pick('fighter',i),False,self.cond(f'{k} > 0 && pc.choice != {i}'))
                self.btn(x,512,377,97,'View stats',self.go('character'),True,self.cond(f'{k} > 0 && pc.choice == {i}'))
        if party:
            self.txt(44,535,1152,78,'Some missions lock the lineup.',35,CREAM,'c')

            self.shortcut(302,745,636,110,'Open Party in game',2)
        else:self.btn(302,745,636,110,'Change party',self.go('lineup'))
    def stats(self):
        self.header()
        self.own(35,335,chrome.panel(1170,452))
        for j,(name,rows) in enumerate([('Attack boosts',[('Melee ATK','atk'),('Ki ATK','range'),('Max Ki','kiUp')]),
                                      ('Defense boosts',[('Melee DEF','def'),('Ki DEF','guard'),('Max HP','hpUp')])]):
            x=70+j*586
            self.own(x,361,chrome.slab(517,79,'#92330e'))
            self.txt(x,361,517,79,name,35,CREAM,'c')
            for i,(field,k) in enumerate(rows):
                y=461+i*108
                self.txt(x+24,y,278,80,field,32,CREAM,'l','pc.valid')
                self.img([x+282,y,210,80],'','pc.valid',src_bind='kk.n.'+k)
        self.txt(64,508,1112,100,'Stats unavailable for this fighter',36,GOLD,'c',self.cond('pc.valid == 0'))
        self.btn(313,815,614,92,'View party moves',self.go('team'))
    def know(self):
        view=self.cond('kk.quick == 0')
        g=self.cond('kk.quick && pc.pad && pc.top == 0')
        self.actor('pc.who',33,6,178,230,24,470,g)
        bind=self.calc('pc.knowPick','@flag:knowPick')
        self.choices([232,95,570,75],bind,[text(570,75,33,f'Know-How {i}',GOLD) for i in range(9)],g)
        self.btn(895,49,310,91,'Done',self.pick('knowPick',0),True,g)
        self.title(241,'Equipped',g)
        self.own(33,283,chrome.panel(1174,122),g)
        self.img([78,289,1090,110],'',g,src_bind='kk.passCurrent')
        self.quick_controls(g)
        start=len(self.ws)
        self.header()
        self.title(365,'Equipped')
        for i in range(8):
            x=35+(i//4)*592;y=407+i%4*101
            unlocked=f'pc.valid && pc.level >= {i*10 if i>=3 else 1}'
            show=self.cond(unlocked)
            self.own(x,y,chrome.slab(576,91),show)
            self.txt(x+34,y,65,91,str(i+1),29,GOLD,'l',show)
            self.img([x+85,y,453,91],'',show,src_bind='kk.pass'+str(i))
            self.hit([x,y,576,91],self.pick('knowPick',i+1),'Edit Know-How',self.cond(unlocked+' && kk.passEdit && pc.pad'))
            if i>=3:
                self.txt(x+35,y,502,91,'Next slot at Lv. '+str(i*10),29,GOLD,'l',self.cond(f'pc.valid && pc.level < {10*i} && pc.level >= {10*(i-1) if i>3 else 1}'))
        self.txt(45,470,1150,108,'Select a fighter to view Know-How',37,GOLD,'c',self.cond('pc.valid == 0'))
        self.txt(45,834,1150,86,'Tap a slot to change it',32,CREAM,'c',self.cond('pc.valid && kk.passEdit && pc.pad'))

        for w in self.ws[start:]:
            w['need_bind']=view
    def tree(self):
        calc=self.calc
        def touch(i):
            return self.action('tree.touch'+str(i),kind='module',action='kk.tree',argument=i)
        def learn(i):
            return self.action('learn'+str(i),kind='module',action='kk.learn',argument=i)
        def equip(i):
            return self.action('equip'+str(i),kind='module',action='kk.equip',argument=i)
        calc('tree.valid','pc.valid && kk.treeActor == pc.slot && kk.pages > 0')
        calc('tree.view','tree.valid && kk.tPick < 10000 && kk.eOpen == 0 && kk.review == 0 && kk.tRoster == 0')
        calc('tree.ready','tree.view && kk.tPick > 0')
        blank=calc('tree.blank','tree.view && kk.tPick == 0')
        self.ws.append(dict(type='map',id='skillpan',rect=[0,138,1240,798],area='3000',area_bind='kk.tArea',area_label=False,
            need_bind='tree.view',bg='#FFD7A66F',pan_zoom=True,min_zoom=.28,max_zoom=4.5,view_rect_pad=0,
            view_rect_x0_bind='kk.tx0',view_rect_y0_bind='kk.ty0',view_rect_x1_bind='kk.tx1',view_rect_y1_bind='kk.ty1',
            on_map_tap=touch(1),groups={'skills':{}}))
        bar=Image.new('RGBA',(1240,138),'#982c09')
        d=ImageDraw.Draw(bar);d.polygon([(0,0),(465,0),(419,138),(0,138)],'#792309')
        d.rectangle((0,132,1240,137),'#ffbf31');d.polygon([(376,56),(408,56),(392,75)],'#fff0c9')
        self.own(0,0,bar)
        self.actor('pc.who',16,5,119,148,7,217,'pc.valid')
        self.img([148,70,200,56],'','pc.valid',src_bind='kk.n.lvS')
        self.hit([0,0,450,131],touch(5),'Switch fighter',self.cond('kk.eOpen == 0 && kk.review == 0 && kk.tPick < 10000 && kk.tRoster == 0'))
        self.btn(479,24,192,82,'To start',touch(2),False,'tree.view')
        self.btn(684,24,206,82,'Zoom out',touch(3),False,self.cond('tree.view && kk.tFit == 0'))
        self.btn(684,24,206,82,'Zoom in',touch(3),True,self.cond('tree.view && kk.tFit'))
        self.own(903,24,chrome.pill(312,82,False),'tree.view')
        self.img([912,26,294,78],'','tree.view',src_bind='kk.tUp')
        self.hit([903,24,312,82],touch(4),'Upgrades','tree.view')
        self.txt(100,400,1040,86,'Skill tree unavailable for this fighter',36,GOLD,'c',self.cond('tree.valid == 0 && kk.tRoster == 0'))
        self.own(0,829,Image.new('RGBA',(1240,107),'#301910'),blank)
        for x,state,title,w in [(44,3,'Learned',158),(298,5,'Equipped',175),(568,4,'Ready',135),(788,2,'Need orbs',186),(1066,1,'Locked',122)]:
            self.img([x-40,841,80,80],f'module:kk:tn:{state}:0:0',blank)
            self.txt(x+43,845,w,75,title,26,CREAM,'l',blank)
        mark=len(self.ws)
        self.own(628,162,chrome.panel(586,747),'tree.ready')
        self.img([652,177,464,74],'','tree.ready',src_bind='kk.nodeName')
        self.btn(1116,176,78,75,'X',touch(6),False,'tree.ready')
        self.img([660,251,130,67],'','tree.ready',src_bind='kk.tRank')
        self.img([796,251,382,67],'','tree.ready',src_bind='kk.tStatus')
        self.img([660,325,512,130],'','tree.ready',src_bind='kk.description')
        self.img([656,463,530,66],'','tree.ready',src_bind='kk.tHint')
        for i in range(6):
            x,y=653+i%2*268,531+i//2*55
            g=self.cond(f'tree.ready && kk.state != 3 && kk.orbs{i} > 0')
            self.img([x,y,51,51],tex('AT/Content/Art/UI/Icon_Item/Tex/Icon_Item:@%d,952,136,136'%(i*136),59,59),g)
            self.img([x+53,y,206,54],'',g,src_bind='kk.tCost'+str(i))
        ok='tree.ready && kk.learnError == 0'
        # One main button at the bottom. It says what a hold or tap will do.
        main=[655,803,534,79]
        self.btn(*main,'Hold to learn',learn(5),True,self.cond(ok+' && kk.canLearn'))
        w=self.ws[-1];w.update(on_hold=w.pop('on_tap'),hold_ms=650)
        done=self.cond(ok+' && kk.state == 3 && kk.eShow && kk.ePick')
        self.btn(*main,'Equip',equip(1),True,done)
        self.btn(*main,'Show required skill',touch(8),False,self.cond(ok+' && kk.state != 3 && kk.canLearn == 0 && kk.parents > 0'))
        self.btn(*main,'Next skill',touch(8),False,self.cond(ok+' && kk.state == 3 && kk.branch > 0 && (kk.eShow == 0 || kk.ePick == 0)'))
        # The line above it: equip state on the left, one extra step on the right.
        offer=self.cond(ok+' && kk.eShow && kk.ePick && kk.state != 3')
        self.own(655,714,chrome.pill(264,76),offer)
        self.img([664,723,246,57],'',self.cond(ok+' && kk.eShow && (kk.ePick == 0 || kk.state != 3)'),src_bind='kk.eLabel')
        self.hit([655,714,264,76],equip(1),'Equip learned attack',offer)
        self.btn(932,714,257,76,'All steps',touch(7),False,self.cond(ok+' && kk.state != 3 && kk.parents > 0'))
        self.btn(932,714,257,76,'My Z Orbs',self.go('palette'),False,self.cond(ok+' && kk.state != 3 && kk.canLearn == 0 && kk.parents == 0'))
        self.drift(mark,x_bind='mt')
        roster=calc('tree.roster','kk.tRoster > 0')
        self.own(50,193,chrome.panel(1140,676),roster)
        self.txt(96,234,1010,80,'Switch fighter',42,GOLD,'l',roster)
        for i,k in enumerate(['fight.who','fight.ally0Who','fight.ally1Who']):
            x=77+i*365
            g=self.cond(f'tree.roster && {k} > 0')
            self.own(x,378,chrome.slab(350,202),g)
            self.actor(k,x+11,409,130,x+147,458,182,g)
            self.btn(x,608,350,85,'Select',self.pick('fighter',i),False,g)
        self.btn(344,749,554,81,'Back to tree',touch(5),False,roster)
        mark=len(self.ws)
        up=calc('up.open','tree.valid && kk.tPick == 20000')
        plan=calc('up.plan','tree.valid && kk.tPick >= 10000 && kk.tPick < 20000')
        self.own(34,334,chrome.panel(1172,584),self.cond('tree.valid && kk.tPick >= 10000'))
        self.txt(77,354,714,75,'Upgrades',38,GOLD,'l',up)
        self.btn(875,350,290,78,'Back to tree',touch(6),False,up)
        self.txt(82,529,1070,120,'No upgrades available',35,CREAM,'c',self.cond(up+' && kk.upCount == 0'))
        self.img([78,194,750,90],'',up,src_bind='kk.tList')
        self.btn(865,187,320,92,'More skills',touch(14),False,self.cond('up.open && kk.tMore'))
        for j in range(4):
            k=str(j)
            y=446+109*j
            show=self.cond(up+' && kk.upCount > '+k)
            self.own(73,y,chrome.slab(1094,96),show)
            self.img([97,y+18,60,60],tex('Icon_Skill00:@100,0,100,100',60,60),show)
            self.img([180,y+6,605,83],'',show,src_bind='kk.upName'+k)
            self.img([788,y+6,349,83],'',show,src_bind='kk.upState'+k)
            self.hit([73,y,1094,96],touch(10+j),'View path',self.cond(up+' && kk.upPick'+k+' > 0'))
        self.img([81,345,730,76],'',plan,src_bind='kk.pathTitle')
        self.img([812,345,350,76],'',plan,src_bind='kk.pathStatus')
        for x,w,title in [(315,206,'Owned'),(535,317,'Cost'),(894,237,'After')]:
            self.txt(x,424,w,50,title,27,GOLD,'r',plan)
        for j in range(6):
            y=477+j*53
            show=self.cond(plan+' && kk.costRows > '+str(j))
            for x,w,key in [(86,48,'coin'),(146,210,'color'),(315,206,'have'),(535,317,'pay'),(894,237,'left')]:
                self.img([x,y,w,48 if w==48 else 54],'',show,src_bind='kk.'+key+str(j))
        self.txt(87,521,1050,99,'No Z Orbs required',31,CREAM,'c',self.cond(plan+' && kk.costRows == 0'))
        self.img([84,804,596,78],'',plan,src_bind='kk.pathNote')
        for j in range(2):
            x=76+551*j
            show=self.cond(plan+' && kk.stepsShown > '+str(j))
            self.own(x,704,chrome.slab(537,77),show)
            self.img([x+25,711,352,62],'',show,src_bind='kk.stepName'+str(j))
            self.img([x+375,711,140,62],'',show,src_bind='kk.stepLv'+str(j))
        calc('up.back','kk.tPick % 10000')
        self.btn(679,804,183,79,'Back',touch(9),False,plan)
        self.btn(873,804,291,79,'First step',touch(15),True,self.cond(plan+' && kk.pathReady == 0 && kk.pathSize > 1'))
        for j in [1,2]:
            self.btn(873,804,291,79,'Hold to learn' if j==1 else 'Hold for both',learn(4),True,self.cond(plan+' && kk.pathReady == '+str(j)))
            w=self.ws[-1]
            w.update(on_hold=w.pop('on_tap'),hold_ms=650)
        opened=calc('te.open','tree.valid && kk.eOpen && kk.tPick < 10000')
        self.own(34,334,chrome.panel(1172,584),opened)
        for i in range(6):
            x,y=55+i%3*390,158+i//3*79
            g=self.cond(f'te.open && kk.eBuy && kk.orbs{i} > 0')
            self.img([x,y,65,65],tex('AT/Content/Art/UI/Icon_Item/Tex/Icon_Item:@%d,952,136,136'%(i*136),65,65),g)
            self.img([x+70,y,312,68],'',g,src_bind='kk.tDebit'+str(i))
        self.img([79,354,726,72],'',opened,src_bind='kk.eTitle')
        self.img([820,354,340,72],'',opened,src_bind='kk.eRank')
        for j in range(4):
            x,y=65+560*(j%2),459+117*(j//2)
            g=self.cond(f'te.open && kk.eCount > {j}')
            self.own(x,y,chrome.slab(546,102),g)
            self.own(x,y,chrome.slab(546,102,'#914016','#ffdf46',73),self.cond(f'te.open && kk.eSlot == {j+1}'))
            self.txt(x+15,y,49,102,str(j+1),34,GOLD,'c',g)
            self.img([x+67,y+6,467,89],'',g,src_bind='kk.eName'+str(j))
            self.hit([x,y,546,102],equip(j+2),'Choose attack slot',g)
        self.img([105,692,1030,74],'',opened,src_bind='kk.eNote')
        self.btn(70,786,482,90,'Cancel',equip(7),False,opened)
        self.btn(577,786,585,90,'Confirm',equip(6),True,self.cond('te.open && kk.eSlot > 0 && kk.eBuy != 1'))
        self.btn(577,786,585,90,'Hold to learn & equip',equip(9),True,self.cond('te.open && kk.eSlot > 0 && kk.eBuy'))
        w=self.ws[-1];w.update(on_hold=w.pop('on_tap'),hold_ms=650)
        self.drift(mark,y_bind='mw')
    def supplies(self):
        self.calc("bag.tab","@flag:bagTab > 0 ? @flag:bagTab : 0")
        idle=self.cond('kk.healPick == 0 && kk.healError == 0')
        ready=self.cond('kk.recover && pc.pad && pc.top == 0 && @flag:cmd.open == 0')
        browse=self.cond(idle+' && bag.tab < 5')
        selected=self.cond(browse+' && bag.count > 0')
        quick=self.cond(idle+' && bag.tab == 5')
        def heal(i):
            return self.action('recover'+str(i),kind='module',action='kk.recover',argument=i)
        self.own(0,0,Image.new('RGBA',(1240,199),'#28130E'))
        self.own(0,0,Image.new('RGBA',(1240,154),'#8B2A0B'))
        self.own(0,148,Image.new('RGBA',(1240,7),'#EF721A'))
        for i,(x,w,k,ic) in enumerate(zip([0,246,454,747,1010],[246,208,293,263,230],['Recovery','Meals','Ingredients','Materials','Gifts'],[33,6,1,24,37])):
            on=self.cond(f'bag.tab == {i}')
            self.txt(x,79,w,63,k,31,CREAM,'c')
            self.own(x,0,chrome.slab(w,148,'#FFDA42','#FFDA42'),on)
            self.txt(x,79,w,63,k,31,DARK,'c',on)
            self.img([x+w//2-40,5,80,80],battle.item_art(ic,80))
            self.hit([x,0,w,150],self.pick('bagTab',i),k,idle)
        scroll=dict(id='bag',rect=[22,181,596,620],count_bind='bag.count',row_h=124,bar='#FFFFD960',bar_w=6,reset_bind='bag.tab',show_bind=browse)
        choose=self.action('bag.select',kind='module',action='kk.bag',argument='$payload')
        def row(**extra):
            self.ws[-1].update(repeat=100,repeat_bind='bag.count',repeat_dy=124,scroll='bag',**extra)
        self.own(27,186,chrome.slab(579,113,'#492316','#CB8541'),browse)
        row();self.ws[-1]['scroll']=scroll
        self.own(27,186,chrome.slab(579,113,'#9F3E09','#FFDD55'),'bag.on{i}')
        row()
        self.img([48,197,90,90],'',browse,src_bind='bag.art{i}')
        row()
        self.img([155,197,337,91],'',browse,src_bind='bag.row{i}')
        row()
        self.img([484,197,92,91],'',browse,src_bind='bag.num{i}')
        row()
        self.hit([32,188,568,110],choose,'Inspect item',browse)
        row(payload='$bag.id{i}')
        self.own(629,184,chrome.panel(580,715),self.cond(browse+' && bag.count > 0'))
        self.img([838,212,162,162],'',selected,src_bind='bag.large')
        self.img([657,392,523,76],'',selected,src_bind='bag.name')
        self.own(672,486,Image.new('RGBA',(490,2),'#CB8541'),selected)
        self.img([663,508,510,148],'',selected,src_bind='bag.desc')
        self.txt(25,390,576,100,'No items in this category',33,CREAM,'c',self.cond(browse+' && bag.count == 0'))
        self.btn(36,806,558,87,'Battle shortcuts',self.pick('bagTab',5),False,browse)
        for i in range(1,7):
            self.btn(681,758,477,98,'Use 1',heal(i),True,self.cond(f'{selected} && {ready} && bag.heal == {i} && kk.healNotice == 0'))
        preview=self.cond(selected+' && bag.heal && kk.healNotice == 0 && kk.recover')
        self.actor('fight.who',681,640,106,803,632,350,preview)
        self.img([812,693,380,49],'',preview,src_bind='kk.healPreview')
        self.txt(667,661,506,60,'HP is full',30,'B5F46B','c',self.cond(selected+' && bag.heal && kk.fullHp && kk.healNotice == 0'))
        self.img([652,683,533,59],'',self.cond(browse+' && kk.healNotice > 0'),src_bind='kk.healed')
        self.shortcut(681,758,477,98,'Open Items in game',1,selected+' && (bag.heal == 0 || (kk.fullHp == 0 && '+ready+' == 0)) && kk.healNotice == 0')
        self.txt(48,450,1090,107,'Reload without saving',32,'FFAA81','c','kk.healError')
        def assign(i):
            return self.action('assign'+str(i),kind='module',action='kk.assign',argument=i)
        editing=self.cond(quick+' && bag.allowed && bag.error == 0')
        review=self.cond(editing+' && bag.replace > 0')
        normal=self.cond(quick+' && bag.replace == 0 && bag.error == 0')
        self.txt(45,186,1150,76,'Battle shortcuts',43,GOLD,'c',self.cond(normal+' && bag.allowed == 0'))
        self.txt(61,186,555,76,'Choose a slot for',35,CREAM,'r',self.cond(editing+' && bag.replace == 0'))
        self.txt(61,186,555,76,'Replace selection with',35,CREAM,'r',review)
        self.img([628,189,498,70],'',editing,src_bind='bag.candidate')
        self.txt(46,190,1148,76,'Reload without saving',33,'FFAA81','c',self.cond(quick+' && bag.error'))
        for i in range(4):
            order=[2,0,1,3][i]
            x,y=45+order%2*586,297+order//2*191
            slot='kk.item'+str(i)
            self.own(x,y,chrome.slab(564,168,'#492316','#CB8541'),quick)
            self.txt(x,y,564,168,'Empty',33,'D6B397','c',self.cond(quick+' && '+slot+' == 0'))
            self.own(x,y,chrome.slab(564,168,'#903B0E','#FFDC53'),self.cond(f'{review} && bag.replace == {i+1}'))
            self.hit([x+9,y+2,546,164],assign(i+1),'Select shortcut',self.cond(f'{editing} && bag.change{i}'))
            self.choices([x+32,y+23,122,122],slot,['']+[battle.item_art(cell,122) for _,cell in battle.RECOVERY],quick)
            self.choices([x+165,y+23,359,69],slot,['']+[msg(359,69,35,'Item_'+str(id_)+'_Name') for id_,_ in battle.RECOVERY],quick)
            self.img([x+344,y+91,180,60],'',self.cond(quick+' && '+slot+' > 0'),src_bind='kk.n.q'+str(i))
        self.btn(52,756,529,111,'Back to items',self.pick('bagTab',0),False,normal)
        self.shortcut(650,756,533,111,'Open Items in game',1,normal)
        self.btn(52,756,529,111,'Cancel',assign(5),False,review)
        self.btn(650,756,533,111,'Replace shortcut',assign(6),True,review)
    def render(self):
        self.base()
        if self.id=='items':self.supplies()
        elif self.id=='team':self.party()
        elif self.id=='kits':self.kits()
        elif self.id=='character':self.stats()
        elif self.id=='tree':self.tree()
        elif self.id=='know':self.know()
        elif self.id=='lineup':self.lineup()
        elif self.id=='roster':self.roster(False)
        tabs(self.ws,self.asset,self.hit,self.go,1 if self.id=='items' else 2 if self.id in ('team','lineup','kits') else 3)


def tree_layout():
    from pathlib import Path
    points=[];links=[]
    for actor,(items,lines) in enumerate(DATA['trees']):
        groups=list(dict.fromkeys((x//5,y//5) for i,x,y,*_ in sorted(items)))
        for i,x,y,*_ in sorted(items):
            pick=groups.index((x//5,y//5))*100+(y%5)*5+x%5+1
            points.append((actor,pick,x,y,i))
        links.extend((actor,x,y) for x,y in lines)
    def rows(name,data):
        return 'constexpr '+name+'[]={\n'+''.join('{'+','.join(map(str,row))+'},\n' for row in data)+'};\n'
    (Path(__file__).resolve().parents[1]/'native/kk/kk_tree_layout.inc').write_text(
        '// Generated from skilltree.json by party.tree_layout.\n'+rows('Point points',points)+rows('Link links',links),encoding='ascii')
    return max(len(t[0]) for t in DATA['trees'])

def tree_areas(atlas):
    count=tree_layout()
    for actor,(items,_) in enumerate(DATA['trees']):
        key=str(3000+actor)
        atlas['zone_area'][key]=key
        atlas['areas'][key]=dict(min=[0,0],max=[2400,2400],image='module:kk:tbg:'+str(actor),clamp_view=True,
            dynamic_markers=[dict(group='skills',count=len(items),x='tn{i}x',y='tn{i}y',icon_src_bind='tn{i}s',size=112,size_world=93)])
