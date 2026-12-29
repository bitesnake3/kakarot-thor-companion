"""Field pages. The KK module renders the font, messages and textures from the installed game."""
from PIL import Image,ImageDraw
import battle, chrome
from field import tex,text,msg

from battle import nick
import math

IDS=['live','items','character','story','community']
TABS=['Map','Items','Characters','Story','Community']
TITLES=['Areamap','Item','Party','Char','Quest','Commuboard']
# ItemNumSlot (not the adjacent New flag) in the v1.70 base-story inventory.
ITEMS=[(22006,0x1ca0c,6,'Cooking'),(35001,0x1d6a8,1,'Cooking'),
       (36004,0x1d750,5,'Cooking'),(36023,0x1d834,5,'Cooking'),
       (36026,0x1d858,5,'Cooking'),(52004,0x1ee90,24,'Materials')]
GOLD='FFDA57'
DARK='321708'
CREAM='FFF4D6'


def reader(at,world,names):
    root=[world,'0x170','0x1ed8','0x100']
    def r(key,off,t='u32',**kw):
        at('menu.'+key,root+[hex(off)],t,**kw)
    r('zeni',0x38)
    for i in range(10):r('heal'+str(i),0x1bce0+12*(i+1))
    for i in range(6):
        r('orb'+str(i),0x54+i*4)
    for i,(_,off,_,_) in enumerate(ITEMS):
        r('item'+str(i),off)
    return []

def gate(k,v=1):
    return dict(hide_bind=k,keep_min=v,keep_max=v)
def image(ws,r,src,**options):
    ws.append(dict(type='image',rect=list(r),src=src,color='#FFFFFFFF',**options))

def dot(size,fill,edge='#FFF4D6'):
    im=Image.new('RGBA',(size*4,size*4));pen=ImageDraw.Draw(im)
    pen.ellipse((0,0,size*4-1,size*4-1),edge);pen.ellipse((12,12,size*4-13,size*4-13),fill)
    return im.resize((size,size),Image.LANCZOS)
def skill_badge(ws,asset,x,y,key='kk.skills',show=None):
    image(ws,[x,y,48,48],asset(dot(48,'#D92B1C')),need_bind=show or key,y_bind='ms')
    image(ws,[x-1,y,50,48],'',src_bind=key+'N',need_bind=show or key,y_bind='ms')
def quest_dot(ws,asset,x,y,**gate):
    image(ws,[x,y,30,30],asset(dot(30,'#2EA8FF')),need_bind='kk.subDot',y_bind='mq',**gate)
EDGES=[0,186,398,690,908,1240]
def tabs(ws,asset,hit,go,active):
    image(ws,[0,930,1240,150],asset(chrome.ui('nav')))
    for i,name in enumerate(TABS):
        x=EDGES[i];width=EDGES[i+1]-x;on=i==active
        if on:image(ws,[x+8,950,width-16,114],asset(chrome.subtab(width-16,114,True)))
        image(ws,[x,952,width,110],text(width,110,43,name,'5A3A02' if on else 'FFF9EA','n','-' if on else 'o1d0b04'))
        hit([x,936,width,144],go(IDS[i]),name)
    skill_badge(ws,asset,648,944)
    quest_dot(ws,asset,866,954)


def build(idx,ws,asset,hit,go,action,calc):
    def pic(x,y,w,h,src,**opt):
        image(ws,(x,y,w,h),src,**opt)
    def own(x,y,im,**opt):
        pic(x,y,*im.size,asset(im),**opt)
    def rect(x,y,w,h,c,**opt):
        ws.append(dict(type='rect',rect=[x,y,w,h],color='#00000000',bg='#FF'+c,frame=0,**opt))
    def txt(x,y,w,h,s,size=32,c=CREAM,a='l',**opt):
        pic(x,y,w,h,text(w,h,size,s,c,a,'-' if c==DARK else 's221004'),**opt)
    def message(x,y,w,h,s,size=32,c=CREAM,**opt):
        pic(x,y,w,h,msg(w,h,size,s,c,'l','-' if c==DARK else 's221004'),**opt)
    def num(x,y,key,scale=5,**opt):
        ws.append(dict(type='value',rect=[x,y,1,44],bind=key,text_scale=scale,align='right',color='#FFFFF6D6',**opt))
    def panel(x,y,w,h):
        own(x,y,chrome.panel(w,h))
    def button(x,y,w,label,dest):
        own(x,y,chrome.pill(w,100,True))
        txt(x,y,w,100,label,33,DARK,'c')
        hit([x,y,w,100],go(dest),label)
    def choose(r,k,i,label):
        hit(r,action('pick.'+k+str(i),kind='flag',flag=k,value=i),label)
    def head(x,y,w=232):
        pic(x,y,w,w,'',src_bind='kk.face0')
        pic(x-35,y+w+9,w+70,74,'',src_bind=nick('fight.who',w+70,74,42,GOLD,'c'))
    if idx!=1:
        own(0,0,chrome.ui('page'))
        (story if idx==3 else community)(idx,ws,asset,hit,go,action,calc,pic,own,txt,rect,choose)
        return tabs(ws,asset,hit,go,idx)
    pic(0,0,1240,936,tex('Skilltree_Bg',1240,936))
    # Wide enough for the curve to leave through the bottom edge (x 590), not a straight cut.
    band=Image.new('RGBA',(600,936))
    draw=ImageDraw.Draw(band)
    draw.rectangle((0,0,599,935),'#ffbe30')
    draw.ellipse((32,-1070,2180,1170),'#dc5b22')
    draw.ellipse((291,-1220,2590,1380),'#301910')
    draw.ellipse((308,-1220,2590,1380),(0,0,0,0))
    own(0,0,band)
    pic(-185,711,487,225,tex('Xcmn_Cloud04',487,225))
    if idx==1:
        panel(34,58,1172,818)
        for i,(id_,_,cell,kind) in enumerate(ITEMS):
            y=97+124*i
            sel=gate('@flag:detail',i)
            own(64,y,chrome.slab(565,109))
            own(64,y,chrome.slab(565,109,'#ffdf46'),**sel)
            row='Item_'+str(id_)+'_Name'
            message(98,y,380,109,row,34,**gate(calc('menu.off'+str(i),f'@flag:detail != {i}')))
            message(98,y,380,109,row,34,DARK,**sel)
            rect(493,y+22,101,64,'562817')
            pic(490,y+24,96,60,'',src_bind='kk.n.mi'+str(i))
            choose([64,y,565,109],'detail',i,'Inspect item')
            pic(768,177,300,300,tex('AT/Content/Art/UI/Icon_Item/Tex/Icon_Item:@%d,%d,136,136'%(cell%6*136,cell//6*136),300,300),**sel)
            txt(662,505,503,80,kind,40,GOLD,'c',**sel)
            if id_==22006:
                txt(661,611,502,70,'Ki DEF +15%   /   3 min',33,CREAM,'c',**sel)
                txt(661,692,502,65,'HP +50    Ki DEF +1',30,CREAM,'c',**sel)
            else:
                txt(661,618,502,70,'Ingredient' if kind=='Cooking' else 'Machine part',32,CREAM,'c',**sel)
    tabs(ws,asset,hit,go,idx)

def tip(pic,own,txt,s,**g):
    own(16,884,chrome.tip(1224),**g)
    pic(68,884,34,44,text(34,44,27,'?','FFF2CF','c'),**g)
    pic(116,884,1090,46,text(1090,46,26,s,'4A2A12'),**g)
def titled(own,x,y,w,h,**g):
    """A panel of the menu with an orange title bar."""
    own(x,y,chrome.panel(w,h),**g);own(x+6,y+6,chrome.fade(w-12,56,chrome.ORANGE),**g)
def strip(own,txt,x,y,w,s,**g):
    own(x,y,chrome.section(w),**g);txt(x+20,y,270,40,s,26,'471A07','l',**g)

def story(idx,ws,asset,hit,go,action,calc,pic,own,txt,rect,choose):
    def cond(k,e):return calc('journal.'+k,e)
    def pill(x,y,w,name,act,g,on=False):
        own(x,y,chrome.pill(w,88,on),**gate(g))
        txt(x+14,y,w-28,84,name,31,DARK if on else CREAM,'c',**gate(g))
        hit([x,y,w,88],act,name,g)
    for i,name in enumerate(['Main story','Substories','Completed']):
        x=30+394*i
        own(x,26,chrome.subtab(388,92));own(x,26,chrome.subtab(388,92,True),**gate('@flag:questView',i))
        txt(x,26,388,90,name,35,'FFF3D0','c',**gate(calc('qOff'+str(i),f'@flag:questView != {i}')))
        txt(x,26,388,90,name,35,'5A3A02','c',**gate('@flag:questView',i))
        choose([x,20,388,104],'questView',i,name)
    quest_dot(ws,asset,776,30)
    some=cond('some','kk.quests > 0');empty=cond('idle','kk.quests == 0')
    finished=cond('finished','@flag:questView == 2');running=cond('running','@flag:questView != 2')
    # Left: every quest of the chosen kind.
    own(30,150,chrome.head(440,48))
    for i,name in enumerate(['Current','In progress','Finished']):txt(48,150,250,44,name,28,'FFF3B8','l',**gate('@flag:questView',i))
    pic(256,150,200,44,'',src_bind='kk.qCount')
    show=action('quest',kind='module',action='kk.quest',argument='$payload')
    for name,h,g in [('quests',336,running),('done',672,finished)]:
        rows=calc('journal.n.'+name,g+' ? kk.quests : 0')
        view=dict(id=name,rect=[26,202,452,h],count_bind=rows,row_h=96,bar='#FFFFE2A0',bar_w=8,reset_bind='@flag:questView',show_bind=g)
        def row(**kw):ws[-1].update(repeat=160,repeat_bind=rows,repeat_dy=96,scroll=name,**kw)
        own(30,204,chrome.row(440,90),need_bind=g);row();ws[-1]['scroll']=view
        own(30,204,chrome.row(440,90,True),**gate('kk.qo{i}'));row()
        for x,(first,last) in enumerate([(0,1),(1,2)]):
            pic(42,220,56,56,tex(['Micon23','Micon25'][x],56,56),**gate('@flag:questView',x));row()
            if g==finished:ws.pop()
        x0=106 if g==running else 50
        pic(x0,208,336,48,'',src_bind='kk.qn{i}',need_bind=g);row()
        pic(x0,254,336,32,'',src_bind='kk.ql{i}',need_bind=g);row()
        hit([32,205,434,88],show,'Show this quest',g);row(payload='$kk.qx{i}')
    own(30,204,chrome.row(440,90,off=True),need_bind=empty)
    txt(40,204,420,86,'Nothing here yet',28,'D8CFC6','c',need_bind=empty)
    # Left below: where other side quests can be started.
    titled(own,30,552,440,222,need_bind=running)
    txt(50,558,400,56,'Side quests elsewhere',28,'471A07','l',need_bind=running)
    for i in range(3):
        g=cond('else'+str(i),f'{running} && kk.away && kk.wRows > {i}')
        pic(54,620+38*i,330,44,'',src_bind='kk.wn'+str(i),need_bind=g)
        pic(388,620+38*i,60,44,'',src_bind='kk.wc'+str(i),need_bind=g)
    pic(54,734,400,36,'',src_bind='kk.wMore',need_bind=cond('elseMore',running+' && kk.away'))
    txt(44,660,412,60,'None right now',27,'FFE9C0','c',need_bind=cond('elseNone',running+' && kk.away == 0'))
    pill(30,786,440,'Open World Map',action('kk_world',kind='flag',flag='cmd.world',value=240),cond('openWorld',running+' && kk.away && kk.worldOpen == 1'))
    # Right: the chosen one.
    titled(own,496,150,714,624)
    pic(520,156,676,56,'',src_bind='kk.chapter')
    pic(524,218,660,44,'',src_bind='kk.episode')
    for word,g in [('What to do',running),('What happened',finished)]:strip(own,txt,502,270,702,word,need_bind=g)
    pic(524,318,660,56,'',src_bind='kk.objective')
    pic(524,376,660,185,'',src_bind='kk.instructions',need_bind=some)
    for i in range(3):
        g=cond('item'+str(i),'kk.goalCount > '+str(i))
        own(508,527+48*i,chrome.fade(690,46,['#2a1510AA','#2a1510AA']),need_bind=g)
        pic(524,526+48*i,390,48,'',src_bind='kk.itemGoal'+str(i),need_bind=g)
        pic(914,526+48*i,270,48,'',src_bind='kk.itemCount'+str(i),need_bind=g)
    reward=cond('reward','kk.rewardOn && kk.quests > 0')
    strip(own,txt,502,674,702,'Rewards',need_bind=reward)
    pic(524,720,390,48,'',src_bind='kk.rewardItem',need_bind=reward)
    pic(914,720,270,48,'',src_bind='kk.rewardCount',need_bind=reward)
    near=cond('near',empty+' && '+running+' && kk.nearby')
    pic(526,470,66,66,tex('Micon25',66,66),need_bind=near)
    pic(606,473,560,60,'',src_bind='kk.nearText',need_bind=near)
    away='kk.away'
    txt(524,470,660,60,'No side quests in this area',30,CREAM,'l',need_bind=cond('none',empty+' && '+running+' && kk.nearby == 0 && kk.subHere == 0 && kk.away == 0'))
    txt(524,470,660,60,'Side quests are waiting in other areas',30,'8FDCFF','l',need_bind=cond('noneHere',empty+' && '+running+' && kk.nearby == 0 && kk.subHere == 0 && kk.away'))
    txt(524,470,660,60,'A side quest is waiting in this area',30,'8FDCFF','l',need_bind=cond('waitHere',empty+' && '+running+' && kk.nearby == 0 && kk.subHere'))
    pill(858,786,352,'Track nearby',action('nearQuest',kind='module',action='kk.nearQuest',argument=1),cond('nearTrack',near+' && kk.onQuest == 0'),True)
    pill(858,786,352,'View on map',go('live'),cond('nearOpen',near+' && kk.onQuest'),True)
    active=cond('active',running+' && kk.quests > 0')
    pill(496,786,352,'Show on map',go('live'),cond('jump',active+' && (kk.hasSource == 0 || kk.onSource)'))
    for i,n in [(5,'Track fishing spot'),(6,'Track gathering')]:
        pill(496,786,352,n,action('q.track',kind='module',action='kk.nearQuest',argument=2),cond('src'+str(i),active+' && kk.hasSource == '+str(i)+' && kk.onSource == 0'))
    for i,title in enumerate(['Pin to map','Unpin']):
        pill(858,786,352,title,action('questPin',kind='module',action='kk.pinQuest'),cond('pin'+str(i),active+' && kk.pinned == '+str(i)),i==0)
    tip(pic,own,txt,'Pinned quests show on the Map tab.',need_bind=active)
    tip(pic,own,txt,'Blue markers on the map start side quests.',need_bind=cond('tipIdle',running+' && kk.quests == 0'))
    tip(pic,own,txt,'Tap an episode to read about it again.',need_bind=finished)

def community(idx,ws,asset,hit,go,action,calc,pic,own,txt,rect,choose):
    for i,(name,cell) in enumerate(zip(['Z Warrior','Cooking','Training','Development','Gods','Adult','Adventure'],[0,2,1,3,5,6,4])):
        x=20+172*i
        unlocked='kk.open'+str(i)
        own(x,18,chrome.subtab(168,124));own(x,18,chrome.subtab(168,124,True),**gate('kk.board',i))
        pic(x+48,22,72,72,'module:kk:logo:'+str(cell),**gate(unlocked))
        txt(x+6,30,156,60,'Locked',25,'CAAA96','c',**gate(unlocked,0))
        for chosen,color in [(False,'FFF3D0'),(True,'5A3A02')]:
            show=gate('kk.board',i) if chosen else gate(calc('bOff'+str(i),f'kk.board != {i}'))
            txt(x+8,96,152,40,name,24 if len(name)<11 else 22,color,'c',**show)
        hit([x,12,168,136],action('b.'+str(i),kind='flag',flag='communityView',value=i),name,unlocked)
    titled(own,20,156,764,722)
    pic(44,162,400,56,'',src_bind='cm.head',**gate(calc('cm.any','kk.board >= 0')))
    pic(464,162,300,56,'',src_bind='cm.lead',**gate('cm.any'))
    own(34,233,Image.new('RGBA',(742,559),'#FFF0C0'),**gate('cm.any'))
    pic(39,238,732,549,'',src_bind='kk.layout')
    right=len(ws)
    titled(own,790,156,430,722)
    for name,g in [('Members','cm.chooser'),('Soul Emblem','cm.detail'),('Rank bonuses','cm.stats'),('Layouts',calc('cm.anyLayout','cm.layouts > 0'))]:
        txt(814,162,380,56,name,34,'471A07','l',**gate(g))
    side=len(ws)
    enabled='cm.stats'
    txt(74,412,1090,160,'No Community Boards unlocked yet',42,GOLD,'c',**gate('kk.board',-1))
    for key,x,y,w in [('points',804,240,404),('tier',804,350,410),('bonus',804,430,411),('target',804,510,408)]:
        pic(x,y,w,72,'',src_bind='kk.'+key,**gate(enabled))
    rect(804,326,376,3,'975431',**gate(enabled))
    for x,word,step in [(793,'Prev','8'),(995,'Next','0')]:
        own(x,747,chrome.pill(189,99),**gate(enabled))
        txt(x,747,189,99,word,32,CREAM,'c',**gate(enabled))
        value=calc('bonus'+word,'(kk.bonusRank + '+step+') % 10 + 1')
        hit([x,747,189,99],action('bonus.'+word,kind='flag',flag='bonusPick',value='$'+value),word,enabled)
    # The tap centres are generated from the same socket grid as the native renderer.
    import json
    from pathlib import Path
    def soul(n):
        return action('soul'+str(n),kind='module',action='kk.soul',argument=n)
    def tile(x,y,w,h,label,act,show,hot=False):
        own(x,y,chrome.pill(w,h,hot),**gate(show))
        txt(x+5,y,w-10,h,label,29,DARK if hot else CREAM,'c',**gate(show))
        hit([x,y,w,h],act,label,show)
    for i,spots in enumerate(json.loads(Path(__file__).with_name('sockets.json').read_text())):
        show=calc('cm.tap'+str(i),f'kk.board == {i} && cm.layouts != 1 && cm.layouts != 2')
        for j,(x,y) in enumerate(spots):
            if not j:
                hit([x-36,y-36,72,72],soul(i*100),'Leader',show)
                continue
            dest=action(f'drop{i}_{j}',kind='module',action='kk.drop.'+str(i*100+j),argument='$payload')
            pic(x-36,y-36,72,72,'',src_bind='cm.socket'+str(j),on_tap=soul(i*100+j),payload='$cm.carry'+str(j),draggable=True,drag_scale=1.25,drop_action=dest,highlight_color='#FFBEFF47',**gate(show))
        ret=action(f'return{i}',kind='module',action='kk.drop.'+str(i*100+99),argument='$payload')
        ws.append(dict(type='rect',rect=[778,534,423,351],color='#00000000',frame=4,drop_action=ret,highlight_color='#FFFFD960',**gate(show)))
    detail='cm.detail'
    for name,x,y,w,h in [('face',930,243,110,110),('title',799,351,378,56),('link',800,428,376,52),('bonus',800,481,375,48),('partners',799,535,378,148),('number',928,696,120,62)]:
        pic(x,y,w,h,'',src_bind='cm.'+name,**gate(detail))
    rect(811,415,352,3,'BB6931',**gate(detail))
    cycle=calc('cm.cycle','cm.detail && cm.many')
    tile(798,691,121,71,'Prev',soul(700),cycle)
    tile(1053,691,121,71,'Next',soul(701),cycle)
    tile(807,784,356,80,'Back to roster',soul(-1),detail)
    pic(48,806,531,64,'',src_bind='cm.notice',**gate(calc('cm.live','kk.board >= 0')))
    hit([48,798,531,83],soul(705),'Rank bonuses',calc('cm.rankTap','kk.board >= 0 && cm.layouts != 1 && cm.layouts != 2'))
    tile(585,794,167,80,'Undo',action('undoSoul',kind='module',action='kk.undoSoul',argument=3),'cm.undo',True)
    tile(585,794,167,80,'Ranks',soul(705),calc('cm.ranks','kk.board >= 0 && cm.undo == 0 && cm.stats == 0 && cm.layouts != 1 && cm.layouts != 2'))
    tile(585,794,167,80,'Back',soul(-1),calc('cm.exit','cm.stats && cm.undo == 0'))
    # The portrait owns a drag. Swipe on the name to scroll the roster.
    normal=calc('cm.normal','cm.chooser && cm.rankUp == 0 && cm.previewing != 1')
    def layout(n):return action('layout'+str(n),kind='module',action='kk.layout',argument=n)
    tile(1023,244,163,81,'Layouts',layout(1),normal)
    for name,y,h in [('project',237,48),('impact',285,51)]:
        pic(794,y,390,h,'',src_bind='cm.'+name,**gate('cm.previewing'))
    pic(792,240,228,49,'',src_bind='cm.bestTitle',**gate(calc('cm.bestAll','cm.normal && cm.emptyPick != 1')))
    txt(792,240,228,49,'Best here',29,GOLD,'c',**gate(calc('cm.bestHere','cm.normal && cm.emptyPick == 1')))
    pic(794,237,390,48,'',src_bind='cm.upTitle',**gate('cm.rankUp'))
    pic(794,285,390,51,'',src_bind='cm.upBonus',**gate('cm.rankUp'))
    for mode in (1,2):
        g=calc('cm.mode'+str(mode),f'cm.layouts == {mode}')
        if mode==1:
            txt(794,262,390,48,'Kept until you close the game',26,'FFE9C0','c',**gate(g))
            for k in range(2):
                y=355+198*k
                pic(800,y,378,62,'',src_bind='cm.bank'+str(k),**gate(g))
                tile(790,y+74,226,86,'Hold to save',layout(2+k),g)
                w=ws[-1];w.update(on_hold=w.pop('on_tap'),hold_ms=650)
                tile(1024,y+74,166,86,'Load',layout(4+k),calc('cm.review'+str(k),f'cm.mode1 && cm.stored{k}'),True)
            tile(800,775,378,80,'Back',layout(7),g)
        else:
            for k,name in enumerate(['review','changes','links','result','level']):
                pic(800,254+k*78,378,62 if not k else 60,'',src_bind='cm.'+name,**gate(g))
            tile(800,660,378,88,'Restore',layout(6),calc('cm.restore','cm.mode2 && cm.restorable'),True)
            tile(800,768,378,83,'Cancel',layout(1),g)
    scroll=dict(id='souls',rect=[789,347,402,525],count_bind=calc('cm.poolShown','cm.layouts > 0 ? 0 : cm.poolSize'),row_h=105,bar='#FFFFE2A0',bar_w=8,reset_bind='kk.board',show_bind='cm.chooser')
    preview=action('dragTap',kind='module',action='kk.previewSoul',argument='$payload')
    own(786,349,chrome.row(400,99),**gate('cm.chooser'))
    ws[-1].update(scroll=scroll,repeat=160,repeat_bind='cm.poolSize',repeat_dy=105)
    for k,(x,y,w,h) in enumerate([(794,352,94,94),(898,353,268,48),(944,400,171,55)]):
        pic(x,y,w,h,'',src_bind='cm.'+['pic','name','value'][k]+'{i}',**gate('cm.chooser'))
        ws[-1].update(scroll='souls',repeat=160,repeat_bind='cm.poolSize',repeat_dy=105,on_tap=preview,payload='$cm.id{i}')
        if not k:ws[-1].update(draggable=True,drag_scale=1.24)
    returning=calc('cm.returning','kk.board >= 0 && @drag && @drag_payload > 200')
    txt(790,438,398,72,'No free emblems',30,GOLD,'c',**gate('cm.none'))
    own(786,338,chrome.fade(418,534,chrome.BODY),**gate(returning))
    pic(916,365,146,146,'',src_bind='cm.moving',**gate(returning))
    own(795,536,chrome.slab(389,324,'#613017','#FFCE55'),**gate(returning))
    txt(810,591,360,96,'Return to roster',34,GOLD,'c',**gate(returning))
    txt(810,688,360,80,'Drop here to remove',28,CREAM,'c',**gate(returning))
    # The right column was laid out for a panel that began ten pixels further left.
    for w in ws[side:]:
        if w['rect'][0]>=778 and w['rect'][1]>=229:
            w['rect'][0]+=10
            if isinstance(w.get('scroll'),dict):w['scroll']['rect'][0]+=10
    for show,word in [('cm.chooser','Drag a member onto the board to place them.'),('cm.detail','Tap another emblem on the board to compare.'),('cm.stats','Higher ranks add a bonus for the whole party.'),('cm.anyLayout','Hold to save a layout, then load it later.')]:
        tip(pic,own,txt,word,**gate(show))

def palette(ws,asset,hit,go):
    image(ws,[0,0,1240,936],tex('Skilltree_Bg',1240,936))
    image(ws,[34,81,1172,780],asset(chrome.panel(1172,780)))
    image(ws,[112,139,1000,85],text(1000,85,44,'Z Orbs',GOLD))
    for i in range(6):
        x,y=112+i%3*349,277+i//3*183
        image(ws,[x,y,128,128],tex('AT/Content/Art/UI/Icon_Item/Tex/Icon_Item:@%d,952,136,136'%(i*136),128,128))
        image(ws,[x+140,y+24,210,80],'',src_bind='kk.n.orb'+str(i))
    image(ws,[323,684,594,101],asset(chrome.pill(594,101,True)))
    image(ws,[323,684,594,101],text(594,101,34,'Back to skill tree',DARK,'c'))
    hit([323,684,594,101],go('tree'),'Back to skill tree')
    tabs(ws,asset,hit,go,2)
