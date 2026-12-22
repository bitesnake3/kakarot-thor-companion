import math, json
from pathlib import Path
exec(Path("tools/skilltree.py").read_text().split("pas=")[0])
base=rows("LinkBonus")
links=json.loads(Path("tools/community_links.json").read_text())
names={v["SaveNo"]:v["NameId"] for v in base.values()}
for i,_,_,_ in links:
 if i not in names:names[i]='LinkBonusName%03d'%(i+(3 if i<=126 else 4))
out=['// v1.70 LinkBonus rows, keyed by emblem SaveNo.','static const Link links[]={']
for i,count,points,members in links:
 out.append('{"%s",%d,%d,{%s}},'%(names[i],i,points,','.join(map(str,members))))
out.append('};')
Path("native/kk/kk_links.inc").write_text('\n'.join(out)+'\n')
import re
s=Path('native/kk/kk_progress_gen.inc').read_text().split('static const Board boards[]={')[1].split('};')[0]
coords=[]
def roundaway(z):return int(math.copysign(int(abs(z)+.5),z))
for line in s.strip().splitlines():
 pts=json.loads(line[:-1].replace('{','[').replace('}',']'))[-1]
 x,y,_=zip(*pts)
 x=[57+570*(v-min(x))//max(1,max(x)-min(x)) for v in x]
 y=[57+399*(v-min(y))//max(1,max(y)-min(y)) for v in y]
 for _ in range(24):
  for j in range(len(x)):
   for k in range(j+1,len(x)):
    dx=x[k]-x[j];dy=y[k]-y[j];d=math.hypot(dx,dy)
    if not 1<=d<96:continue
    u,v=[roundaway(t*((96-d)*.5/d)) for t in (dx,dy)]
    x[j]=min(626,max(57,x[j]-u));y[j]=min(455,max(57,y[j]-v))
    x[k]=min(635,max(48,x[k]+u));y[k]=min(464,max(48,y[k]+v))
 coords.append([[round(39+732*u/684),round(238+549*v/513)] for u,v in zip(x,y)])
Path('companion/sockets.json').write_text(json.dumps(coords))

