# Independent read-only RC2 audit; Python 3 standard library only.
# Run: python b-independent-geometry-audit.py path/to/b-evidence
import sys,os
os.chdir(sys.argv[1] if len(sys.argv)>1 else '.')
import csv,gzip,math,collections
M=(1<<64)-1
def mt64(seed):
    st=[seed]
    for n in range(1,312):
        prev=st[-1];st.append((6364136223846793005*(prev^(prev>>62))+n)&M)
    while True:
        for i in range(312):
            x=(st[i]&0xffffffff80000000)|(st[(i+1)%312]&0x7fffffff)
            st[i]=st[(i+156)%312]^(x>>1)^(0xb5026f5aa96619e9 if x&1 else 0)
        for x in st:
            x^=(x>>29)&0x5555555555555555;x^=(x<<17)&0x71d67fffeda60000;x^=(x<<37)&0xfff7eee000000000;x^=x>>43
            yield x&M
def init(g,seed):
    p=[(6,7,0),(8,7,0),(7,7,0),(9,7,0)]
    if g=='D':p += [(8,8,4),(6,8,4),(9,8,4),(7,8,4)]
    if g in 'PN':
        rng=mt64(seed)
        def pick(n):
            while True:
                k=next(rng)
                if k >= (1<<64)%n: return k%n
        cells=[i for i in range(256) if i not in range(118,122)]
        for _ in range(4):
            c=cells.pop(pick(len(cells)));p.append((c%16,c//16,pick(8)))
    return p
dirs={(1,0):0,(1,1):1,(0,1):2,(-1,1):3,(-1,0):4,(-1,-1):5,(0,-1):6,(1,-1):7}
def delta(p,i,j):return tuple((p[j][k]-p[i][k]+8)%16-8 for k in (0,1))
def fits(p,i,j,weak):
    d=dirs.get(delta(p,i,j))
    if d is None:return False
    a=(p[i][2]+(2 if weak else 0)-d)%8
    b=(p[j][2]+(2 if weak else 4)-d-4)%8
    return a in (0,1,7) and b in (0,1,7)
def space_ok(p,b):
    return len({(x%16,y%16) for x,y,_ in p})==len(p) and all(fits(p,i,j,w) for i,j,w in b.values())
def read(path):
    with open(path,newline='') as f:return list(csv.DictReader(f))
def close(a,b):return math.isclose(float(a),float(b),rel_tol=1e-10,abs_tol=1e-10)
rows=read('worlds.csv')
events=collections.defaultdict(list)
with gzip.open('events.csv.gz','rt',newline='') as f:
    for e in csv.DictReader(f):events[int(e['seed'])].append(e)
tot=collections.Counter()
for w in rows:
    g=w['group'];seed=int(w['seed']);p=init(g,int(w['init_seed']));n=len(p)
    bonds={} if g=='N' else {1:(0,2,False),2:(2,1,False),3:(1,3,False)}
    active=set();t=0;cut=-1;first={'contact':-1,'eligible':-1};ex=[0.]*4;joins=[0]*4
    contact_time=eligible_time=weak_time=unbound_time=active_time=0.
    def ports():
        return ({i for i,j,k in bonds.values() if not k},{j for i,j,k in bonds.values() if not k},{v for i,j,k in bonds.values() if k for v in (i,j)})
    def stats(dt):
        op,ip,wp=ports()
        near=set();contacts=eligible=0
        for i in range(4):
            for j in range(4,n):
                if delta(p,i,j) not in dirs:continue
                contacts+=1;near.add(j)
                if i not in wp and j not in wp and fits(p,i,j,True):eligible+=1
        if contacts and first['contact']<0:first['contact']=t
        if eligible and first['eligible']<0:first['eligible']=t
        base=0 if g!='N' and cut<0 else 2
        for i in range(4,n):
            for j in range(4,n):
                if i!=j and i in active and i not in op and j not in ip and fits(p,i,j,False):
                    ex[base+int(i not in near and j not in near)]+=dt
        weak=sum(k and ((i<4)!=(j<4)) for i,j,k in bonds.values())
        return near,contacts,eligible,weak
    for e in events[seed]:
        nt=float(e['t']);dt=nt-t;assert dt>0
        near,c,el,wk=stats(dt)
        contact_time+=c*dt;eligible_time+=el*dt;weak_time+=wk*dt;active_time+=len(active)*dt
        if n==8:unbound_time+=(16-wk)*dt
        op=int(e['op']);i=int(e['i']);j=int(e['j']);v=int(e['bond_serial']);accept=int(e['accepted'])
        out,inp,weak=ports()
        if op==0:
            members={k for k in range(n) if int(e['move_mask'])>>k&1}
            d=tuple(int(e[s]) for s in ('dx','dy','da'))
            assert sum(map(abs,d))==1 and members and i==min(members) and j==i
            if len(members)>1:
                assert d[2]==0;comp={i}
                for _ in range(n):
                    for a,b,_ in bonds.values():
                        if a in comp or b in comp:comp.update((a,b))
                assert comp==members
            q=[tuple(x+y for x,y in zip(pos,d)) if k in members else pos for k,pos in enumerate(p)]
            legal=space_ok(q,bonds);assert legal==bool(accept),(seed,e)
            if legal:p=q
        elif op==1:assert i not in active and i not in out;active.add(i)
        elif op==2:assert i in active and i not in out;active.remove(i)
        elif op==3:
            assert i in active and i not in out and j not in inp and fits(p,i,j,False)
            if i>=4 and j>=4:joins[(0 if g!='N' and cut<0 else 2)+int(i not in near and j not in near)]+=1
            active.remove(i);bonds[v]=(i,j,False)
        elif op==4:
            assert bonds.pop(v)==(i,j,False);active.add(i)
            if v<=3 and g!='N' and cut<0:cut=nt
        elif op==5:
            assert i<j and i not in weak and j not in weak and fits(p,i,j,True);bonds[v]=(i,j,True)
        elif op==6:assert bonds.pop(v)==(i,j,True)
        else:raise ValueError(op)
        assert space_ok(p,bonds),(seed,e)
        t=nt;tot['events']+=1
    dt=float(w['stop'])-t;assert dt>=0
    near,c,el,wk=stats(dt)
    contact_time+=c*dt;eligible_time+=el*dt;weak_time+=wk*dt;active_time+=len(active)*dt
    if n==8:unbound_time+=(16-wk)*dt
    for key,x in zip(('contact_time','eligible_time','weak_time','unbound_time','active_time'),(contact_time,eligible_time,weak_time,unbound_time,active_time)):
        assert close(w[key],x),(seed,key,w[key],x)
    for i,key in enumerate(('intact_near','intact_far','other_near','other_far')):
        assert close(w[key+'_t'],ex[i]) and int(w[key+'_n'])==joins[i],(seed,key,w[key+'_t'],ex[i])
    for k in first:assert close(w[k],first[k]),(seed,k,w[k],first[k])
    assert close(w['cut'],cut)
    tot['worlds']+=1
print('independent geometry/eligibility replay',dict(tot),'all per-world contact/eligible/weak/unbound/active times, first contact/eligible/cut, four join strata match')
