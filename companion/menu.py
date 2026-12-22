"""Field pages. The KK module renders the font, messages and textures from the installed game."""
from PIL import Image,ImageDraw
import battle, chrome
from field import tex,text,msg

from battle import PORTRAITS
import math

IDS=['live','items','team','character','story','community']
TABS=['Map','Items','Party','Character','Story','Community']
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
def skill_badge(ws,asset,x,y,show='kk.skills'):
    image(ws,[x,y,48,48],asset(dot(48,'#D92B1C')),need_bind=show,y_bind='ms')
    image(ws,[x-1,y,50,48],'',src_bind='kk.skillN',need_bind=show,y_bind='ms')
def quest_dot(ws,asset,x,y,**gate):
    image(ws,[x,y,30,30],asset(dot(30,'#2EA8FF')),need_bind='kk.subDot',y_bind='mq',**gate)
def tabs(ws,asset,hit,go,active):
    edges=[0,178,355,535,771,955,1240]
    im=Image.new('RGBA',(1240,144),'#301910')
    pen=ImageDraw.Draw(im)
    pen.rectangle((0,0,1239,5),'#ffbf31')
    for i,x in enumerate(edges[:-1]):
        end=edges[i+1]
        pen.polygon([(x+9,15),(end+7,15),(end-9,135),(x-7,135)],'#ffdf46' if i==active else '#4a2519')
    image(ws,[0,936,1240,144],asset(im))
    for i,name in enumerate(TABS):
        x=edges[i]
        width=edges[i+1]-x
        image(ws,[x+8,953,width-16,116],text(width-16,116,33,name,DARK if i==active else CREAM,'c'))
        hit([x,936,width,144],go(IDS[i]),name)
    skill_badge(ws,asset,716,940)
    quest_dot(ws,asset,914,948)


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
        for j,(stem,name) in enumerate(PORTRAITS,1):
            sel=gate('fight.who',j)
            txt(x-35,y+w+9,w+70,74,name,42,GOLD,'c',**sel)
        pic(x,y,w,w,'',src_bind='kk.face0')
        txt(x-35,y+w+9,w+70,74,'Player',39,CREAM,'c',**gate('fight.who',0))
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
    elif idx==4:
        for i,name in enumerate(['Main story','Substories','Completed']):
            x=39+392*i
            own(x,35,chrome.slab(378,106))
            own(x,35,chrome.slab(378,106,'#ffdf46'),**gate('@flag:questView',i))
            txt(x,35,378,106,name,36,CREAM,'c',**gate(calc('qOff'+str(i),f'@flag:questView != {i}')))
            txt(x,35,378,106,name,36,DARK,'c',**gate('@flag:questView',i))
            choose([x,35,378,106],'questView',i,name)
        quest_dot(ws,asset,768,43)
        panel(39,163,1162,215)
        panel(39,390,1162,382)
        for i,icon in enumerate(['Micon23','Micon25','Micon23']):
            pic(81,202,118,128,tex(icon,118,128),**gate('@flag:questView',i))
        pic(219,186,805,72,'',src_bind='kk.episode')
        pic(219,260,870,72,'',src_bind='kk.chapter')
        def cond(k,e):return calc('journal.'+k,e)
        def pill(x,y,w,name,act,g,on=False):
            own(x,y,chrome.pill(w,92,on),**gate(g))
            txt(x,y,w,92,name,31,DARK if on else CREAM,'c',**gate(g))
            hit([x,y,w,92],act,name,g)
        some=cond('entry','kk.quests > 0 && kk.goalCount == 0')
        pic(100,405,1024,72,'',src_bind='kk.objective',**gate(some))
        pic(100,473,1024,210,'',src_bind='kk.instructions',**gate(some))
        for i in range(3):
            y=410+85*i
            g=cond('item'+str(i),'kk.goalCount > '+str(i))
            own(79,y,chrome.slab(1082,80),**gate(g))
            pic(112,y+4,540,72,'',src_bind='kk.itemGoal'+str(i),**gate(g))
            pic(785,y+4,334,72,'',src_bind='kk.itemCount'+str(i),**gate(g))
        reward=cond('reward','kk.rewardOn && kk.quests > 0')
        txt(100,678,167,72,'Rewards',29,GOLD,'l',**gate(reward))
        pic(279,678,483,72,'',src_bind='kk.rewardItem',**gate(reward))
        pic(773,678,371,72,'',src_bind='kk.rewardCount',**gate(reward))
        empty=cond('idle','kk.quests == 0')
        pic(100,426,1024,72,'',src_bind='kk.objective',**gate(empty))
        near=cond('near','kk.quests == 0 && kk.nearby')
        pic(87,535,83,83,tex('Micon25',83,83),**gate(near))
        pic(182,542,726,72,'',src_bind='kk.nearText',**gate(near))
        pill(824,534,317,'Track nearby',action('nearQuest',kind='module',action='kk.nearQuest',argument=1),cond('nearTrack',near+' && kk.onQuest == 0'),True)
        pill(824,534,317,'View on map',go('live'),cond('nearOpen',near+' && kk.onQuest'),True)
        away='@flag:questView == 1 && kk.away'
        txt(105,546,1040,84,'No substory markers in this area',34,CREAM,'c',**gate(cond('none',empty+' && kk.nearby == 0 && kk.subHere == 0 && ('+away+') == 0')))
        txt(105,546,1040,84,'Side quests are waiting in other areas',34,'8FD0FF','c',**gate(cond('noneHere',empty+' && kk.nearby == 0 && kk.subHere == 0 && '+away)))
        txt(105,546,1040,84,'A side quest is waiting in this area',34,'8FD0FF','c',**gate(cond('waitHere',empty+' && kk.nearby == 0 && kk.subHere')))
        pill(65,793,509,'View completed',action('q.history',kind='flag',flag='questView',value=2),cond('history',empty+' && @flag:questView != 2'))
        show=empty+' && '+away+' && kk.worldOpen == 1'
        pill(610,793,569,'Open map',go('live'),cond('openMap',empty+' && ('+show+') == 0'),True)
        pill(610,793,569,'Show on World Map',action('awaySubs',kind='module',action='kk.awaySubs'),cond('openWorld',show),True)
        more=calc('qMore','kk.quests > 1')
        own(227,793,chrome.slab(202,92),**gate(more))
        pic(250,804,157,72,'',src_bind='kk.page',**gate(more))
        for x,word,step in [(45,'Prev','kk.quests - 1'),(434,'Next','1')]:
            value=calc('q'+word,'(@flag:questPick + '+step+') % max(1, kk.quests)')
            pill(x,793,181,word,action('q.'+word,kind='flag',flag='questPick',value='$'+value),more)
        journal=cond('active','@flag:questView != 2 && kk.quests > 0')
        for i,title in enumerate(['Pin to map','Unpin']):
            pill(657,793,535,title,action('questPin',kind='module',action='kk.pinQuest'),cond('pin'+str(i),journal+' && kk.pinned == '+str(i)),i==0)
        single=cond('single',journal+' && kk.quests == 1')
        pill(49,793,563,'Show on map',go('live'),cond('jump',single+' && (kk.hasSource == 0 || kk.onSource)'))
        for i,n in [(5,'Track fishing spot'),(6,'Track gathering spot')]:
            pill(49,793,563,n,action('q.track',kind='module',action='kk.nearQuest',argument=2),cond('src'+str(i),single+' && kk.hasSource == '+str(i)+' && kk.onSource == 0'))
        pill(657,793,535,'Main story',action('q.main',kind='flag',flag='questView',value=0),cond('main','@flag:questView == 2 && kk.quests > 0'))
    else:
        for i,(name,cell) in enumerate(zip(['Z Warrior','Cooking','Training','Development','Gods','Adult','Adventure'],[0,2,1,3,5,6,4])):
            x=18+172*i
            unlocked='kk.open'+str(i)
            for chosen,fill,edge in [(False,'#432316','#91502D'),(True,'#FFDC56','#FF982A')]:
                card=Image.new('RGBA',(166,180))
                pen=ImageDraw.Draw(card)
                pen.rounded_rectangle((1,1,164,178),15,fill,edge,4)
                pen.line((20,119,146,119),edge,2)
                own(x,14,card,**(gate('kk.board',i) if chosen else {}))
            pic(x+34,26,98,98,'module:kk:logo:'+str(cell),**gate(unlocked))
            txt(x+6,25,154,95,'Locked',27,'CAAA96','c',**gate(unlocked,0))
            for chosen,color in [(False,CREAM),(True,DARK)]:
                show=gate('kk.board',i) if chosen else gate(calc('bOff'+str(i),f'kk.board != {i}'))
                txt(x+7,135,152,51,name,28,color,'c',**show)
            hit([x,14,166,180],action('b.'+str(i),kind='flag',flag='communityView',value=i),name,unlocked)
        panel(16,208,1208,702)
        pic(39,238,732,549,'',src_bind='kk.layout')
        enabled='cm.stats'
        txt(74,412,1090,160,'No Community Boards unlocked yet',42,GOLD,'c',**gate('kk.board',-1))
        for key,x,y,w in [('rank',790,252,404),('points',790,321,404),('tier',790,465,410),('bonus',790,544,411),('target',790,620,408)]:
            pic(x,y,w,72,'',src_bind='kk.'+key,**gate(enabled))
        rect(790,414,389,3,'975431',**gate(enabled))
        for x,word,step in [(789,'Prev','8'),(995,'Next','0')]:
            own(x,747,chrome.slab(189,99),**gate(enabled))
            txt(x,747,189,99,word,32,CREAM,'c',**gate(enabled))
            value=calc('bonus'+word,'(kk.bonusRank + '+step+') % 10 + 1')
            hit([x,747,189,99],action('bonus.'+word,kind='flag',flag='bonusPick',value='$'+value),word,enabled)
        # The tap centres are generated from the same socket grid as the native renderer.
        import json
        from pathlib import Path
        def soul(n):
            return action('soul'+str(n),kind='module',action='kk.soul',argument=n)
        def tile(x,y,w,h,label,act,show,hot=False):
            own(x,y,chrome.slab(w,h,'#FFDC56' if hot else '#602E1C'),**gate(show))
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
        own(778,231,chrome.panel(420,650),**gate(detail))
        for name,x,y,w,h in [('face',930,243,110,110),('title',799,351,378,56),('link',800,428,376,52),('bonus',800,481,375,48),('partners',799,535,378,148),('number',928,696,120,62)]:
            pic(x,y,w,h,'',src_bind='cm.'+name,**gate(detail))
        rect(811,415,352,3,'BB6931',**gate(detail))
        cycle=calc('cm.cycle','cm.detail && cm.many')
        tile(798,691,121,71,'Prev',soul(700),cycle)
        tile(1053,691,121,71,'Next',soul(701),cycle)
        tile(807,784,356,80,'Back to roster',soul(-1),detail)
        pic(48,806,531,64,'',src_bind='cm.notice',**gate(calc('cm.live','kk.board >= 0')))
        hit([48,798,531,83],soul(705),'Rank bonuses',calc('cm.rankTap','kk.board >= 0 && cm.layouts != 1 && cm.layouts != 2'))
        tile(585,797,167,83,'Undo',action('undoSoul',kind='module',action='kk.undoSoul',argument=3),'cm.undo',True)
        tile(585,797,167,83,'Ranks',soul(705),calc('cm.ranks','kk.board >= 0 && cm.undo == 0 && cm.stats == 0 && cm.layouts != 1 && cm.layouts != 2'))
        tile(585,797,167,83,'Back',soul(-1),calc('cm.exit','cm.stats && cm.undo == 0'))
        # The portrait owns a drag. Swipe on the name to scroll the roster.
        own(778,229,chrome.panel(423,656),**gate('cm.chooser'))
        normal=calc('cm.normal','cm.chooser && cm.rankUp == 0 && cm.previewing != 1')
        def layout(n):return action('layout'+str(n),kind='module',action='kk.layout',argument=n)
        tile(1023,244,163,81,'Layouts',layout(1),normal)
        for name,y,h in [('project',237,48),('impact',285,51)]:
            pic(794,y,390,h,'',src_bind='cm.'+name,**gate('cm.previewing'))
        pic(792,240,228,49,'',src_bind='cm.bestTitle',**gate(calc('cm.bestAll','cm.normal && cm.emptyPick != 1')))
        txt(792,240,228,49,'Best here',29,GOLD,'c',**gate(calc('cm.bestHere','cm.normal && cm.emptyPick == 1')))
        pic(794,237,390,48,'',src_bind='cm.upTitle',**gate('cm.rankUp'))
        pic(794,285,390,51,'',src_bind='cm.upBonus',**gate('cm.rankUp'))
        txt(792,287,225,43,'Drag a portrait',25,CREAM,'c',**gate(calc('cm.drag','cm.normal && cm.none != 1')))
        for mode in (1,2):
            g=calc('cm.mode'+str(mode),f'cm.layouts == {mode}')
            own(778,229,chrome.panel(423,656),**gate(g))
            if mode==1:
                txt(793,238,393,62,'Board layouts',35,GOLD,'c',**gate(g))
                txt(794,298,390,48,'This session only',28,CREAM,'c',**gate(g))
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
        scroll=dict(id='souls',rect=[789,347,402,525],count_bind=calc('cm.poolShown','cm.layouts > 0 ? 0 : cm.poolSize'),row_h=105,bar='#FFFFD960',bar_w=7,reset_bind='kk.board')
        preview=action('dragTap',kind='module',action='kk.previewSoul',argument='$payload')
        for k,(x,y,w,h) in enumerate([(794,352,94,94),(898,353,268,48),(944,400,171,55)]):
            pic(x,y,w,h,'',src_bind='cm.'+['pic','name','value'][k]+'{i}',**gate('cm.chooser'))
            ws[-1].update(scroll='souls' if k else scroll,repeat=160,repeat_bind='cm.poolSize',repeat_dy=105,on_tap=preview,payload='$cm.id{i}')
            if not k:ws[-1].update(draggable=True,drag_scale=1.24)
        returning=calc('cm.returning','kk.board >= 0 && @drag && @drag_payload > 200')
        txt(790,438,398,72,'No free emblems',30,GOLD,'c',**gate('cm.none'))
        own(778,344,chrome.panel(423,541),**gate(returning))
        pic(916,365,146,146,'',src_bind='cm.moving',**gate(returning))
        own(795,536,chrome.slab(389,324,'#613017','#FFCE55'),**gate(returning))
        txt(810,591,360,96,'Return to roster',34,GOLD,'c',**gate(returning))
        txt(810,688,360,80,'Drop here to remove',28,CREAM,'c',**gate(returning))
    tabs(ws,asset,hit,go,idx)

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
    tabs(ws,asset,hit,go,3)
