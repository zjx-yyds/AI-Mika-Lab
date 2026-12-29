"""Build exact push policies for the original rooms. No device needed."""
from collections import defaultdict,deque
from pathlib import Path
import random, json
ROOT=Path(__file__).resolve().parent
W=11
D=(-11,11,-1,1)
def solve(rows,cap=1800,probe=False):
    raw=''.join(rows)
    assert len(raw)==88 and all(len(r)==11 for r in rows)
    cells={i for i,c in enumerate(raw) if c!='#'}
    goals=tuple(i for i,c in enumerate(raw) if c in '.S')
    initial=tuple(i for i,c in enumerate(raw) if c=='$')
    assert 1<=len(goals)==len(initial)<=3
    door,plate=raw.find('|'),raw.find('S')
    portal=[i for i,c in enumerate(raw) if c=='O']
    assert len(portal) in (0,2) and (plate<0)==(door<0)
    def empty(b):
        area=cells.difference(b)
        if plate not in b:area.discard(door)
        return area
    def flood(p,area):
        if p not in area:return {}
        walk={p:()};q=[p]
        for a in q:
            for k,d in enumerate(D):
                if a+d in area and a+d not in walk:
                    walk[a+d]=walk[a]+(k,);q.append(a+d)
        return walk
    def push(b,x,d,free):
        z=x+d
        if z not in free:return None
        while raw[z]=='~' and z+d in free:z+=d
        if z in portal:
            z=portal[1] if z==portal[0] else portal[0]
            if z not in free:return None
        nb=tuple(sorted((set(b)-{x})|{z}))
        if door>=0 and plate not in nb and (door in nb or x==door):return None
        return nb
    def node(b,p):return b,min(flood(p,empty(b)))
    probes=[]
    start=node(initial,raw.index('@'))
    live={start};todo=[start];reverse=defaultdict(list);win=[]
    # An immobile off-target corner cannot be rescued even if a door opens.
    corners={x for x in cells if x not in goals and (x-1 not in cells or x+1 not in cells) and (x-11 not in cells or x+11 not in cells)}
    for state in todo:
        b,p=state
        if b==goals:win.append(state);continue
        if len(live)>cap:return None
        free=empty(b);touch=flood(p,free)
        for i,x in enumerate(b):
            for k,d in enumerate(D):
                if x-d not in touch:continue
                nb=push(b,x,d,free)
                if probe:probes.append((state,x-d,k,nb,x))
                if not nb or corners.intersection(nb):continue
                target=node(nb,x)
                reverse[target].append((state,4*i+k))
                if target not in live:live.add(target);todo.append(target)
    guide={v:(255,0) for v in win}
    for v in win:
        for u,a in reverse[v]:
            if u not in guide:guide[u]=(a,guide[v][1]+1);win.append(u)
    if start not in guide:return None
    b=initial;p=raw.index('@');moves=[];events=set();changes=0;last=-1
    while b!=goals:
        a,_=guide[node(b,p)];i,k=divmod(a,4);x=b[i];d=D[k]
        path=flood(p,empty(b))[x-d]
        if door>=0:
            for v in path:
                p+=D[v]
                if p==door:events.add('gate')
        nb=push(b,x,d,empty(b));z=next(iter(set(nb)-set(b)))
        if z in portal:events.add('portal')
        if raw[x+d]=='~' and z!=x+d:events.add('ice')
        if z==plate:events.add('switch')
        moves.extend(path+(k,))
        if last!=k:changes+=1
        last=k
        b,p=nb,x
    if probe:return probes,guide,node,goals
    guide={key:val for key,val in guide.items() if val[0]!=255}
    return dict(guide=guide,pushes=guide[start][1],steps=len(moves),path=''.join('UDLR'[k] for k in moves),features=sorted(events),turns=changes,states=len(live))
def candidate(r,n):
    mask=['#']*88
    gate=n>=18
    for y in range(1,7):
        for x in range(1,10):
            if not gate or x!=6:mask[x+11*y]=' '
    if gate:mask[6+11*r.choice([2,3,4,5])]='|'
    def pick(c,fn=lambda x:True):
        available=[i for i,a in enumerate(mask) if a==' ' and fn(i)]
        if not available:raise ValueError
        x=r.choice(available);mask[x]=c;return x
    for _ in range(r.randint(5,11) if not gate else r.randint(2,6)):pick('#')
    if gate:
        pick('S',lambda i:i%11<=5)
        pick('$',lambda i:2<=i%11<=4 and 1<i//11<6)
        pick('$',lambda i:i%11==8 and 1<i//11<6)
        pick('.',lambda i:i%11>=7)
        pick('@',lambda i:i%11<=5)
    else:
        count=1 if n in (1,6,12) else 3 if n in (5,11,17) else 2
        for _ in range(count):pick('$',lambda i:i%11 in range(2,9) and 1<i//11<6)
        for _ in range(count):pick('.')
        pick('@')
    if n in range(12,18) or n>=20:
        a=pick('O',lambda i:1<i%11<6 if gate else 1<i%11<9)
        pick('O',lambda i:abs(a%11-i%11)+abs(a//11-i//11)>=3 and (i%11<6 if gate else True))
    if n in range(6,12) or n in (16,17,19,21,22,23):
        for _ in range(r.randint(5,10)):pick('~')
    return [''.join(mask[i:i+11]) for i in range(0,88,11)]
def make(n):
    if n==0:return ['###########','###########','##       ##','## @ $ . ##','##       ##','##   #   ##','###########','###########']
    # target difficulty per chapter, measured in pushes and walking
    minimum=[2,3,4,5,6,7,2,3,4,5,6,7,2,3,4,5,5,6,3,3,3,3,4,5][n]
    r=random.Random(862174+n)
    required=set()
    if 6<=n<=11 or n in (16,17,19,21,22,23):required.add('ice')
    if 12<=n<=17 or n>=20:required.add('portal')
    if n>=18:required.update(['gate','switch'])
    for _ in range(24000):
        try:rows=candidate(r,n)
        except ValueError:continue
        s=solve(rows,950)
        if s and minimum<=s['pushes']<=minimum+4 and s['steps']<85 and required<=set(s['features']) and len(s['guide'])<490:
            return rows
    raise ValueError(n)
def export(rooms):
    actions=[];levels=[];report=[]
    for n,rows in enumerate(rooms):
        s=solve(rows,5000)
        assert s,n
        guide=s.pop('guide')
        offset=len(actions)
        for (b,p),(a,count) in sorted(guide.items()):
            assert 0<count<255
            actions.append([*b,*([255]*(3-len(b))),p,a,count])
        levels.append((offset,len(actions),s['steps'],s['pushes']))
        report.append(dict(level=n+1,entries=len(guide),**s))
    (ROOT/'solutions.json').write_text(json.dumps(report,indent=2),'ascii')
    fmt=lambda row:'{'+','.join(map(str,row))+'}'
    content='/* Generated by design.py from rooms.json */\n'
    content+='static const char maps[24][89]={\n'+',\n'.join('"'+''.join(row)+'"' for row in rooms)+'};\n'
    content+='static const Room rooms[24]={\n'+',\n'.join(map(fmt,levels))+'};\n'
    content+='static const uint8_t policy[][6]={\n'+',\n'.join(map(fmt,actions))+'};\n'
    (ROOT/'maps.h').write_text(content,'ascii')
    print('states',sum(r['states'] for r in report),'policy',len(actions),'bytes',len(actions)*6)
if __name__=='__main__':
    import sys
    path=ROOT/'rooms.json'
    if '--create' in sys.argv:
        rooms=[]
        for n in range(24):
            r=make(n);rooms.append(r)
            s=solve(r)
            print(n+1,s['pushes'],s['steps'],s['features'],len(s['guide']),flush=True)
            path.write_text(json.dumps(rooms,indent=2),'ascii')
    rooms=json.loads(path.read_text('ascii'));assert len(rooms)==24
    export(rooms)
