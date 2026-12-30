// Offline audit, Node.js standard library. Reads only the published tables.
// Reconstruct activation, bond identities, heat and first breaks from event rows.
import fs from 'node:fs'
import path from 'node:path'
import {gunzipSync} from 'node:zlib'
import assert from 'node:assert/strict'
const dir=process.argv[2]??'.'
function table(file){
  const p=path.join(dir,file+'.csv')
  const data=fs.existsSync(p)?fs.readFileSync(p):gunzipSync(fs.readFileSync(p+'.gz'))
  const [header,...lines]=data.toString().trim().split(/\r?\n/)
  const names=header.split(',')
  return lines.map(line=>{
    const a=line.split(',')
    assert.equal(a.length,names.length)
    return Object.fromEntries(names.map((k,i)=>[k,k==='group'||k==='end'?a[i]:Number(a[i])]))
  })
}
const rows=table('worlds'), events=table('events'), products=table('products')
const seeds=new Map(rows.map(w=>[w.seed,w]))
assert.equal(seeds.size,656)
assert.equal(rows.length,656)
const sum=(a,k)=>a.reduce((s,w)=>s+w[k],0)
const count=(a,test)=>a.filter(test).length
const bySeed=Map.groupBy(events,e=>e.seed)
const types='XYXYXYXY'
let verified=0
for(const w of rows){
  const ev=bySeed.get(w.seed)??[]
  const active=new Set(), bonds=new Map(), occupied=new Set()
  const n=w.group==='L'?4:8
  const add=(v,i,j,weak)=>{
    const ports=weak?['w'+i,'w'+j]:['o'+i,'i'+j]
    for(const k of ports){assert(!occupied.has(k));occupied.add(k)}
    bonds.set(v,{i,j,weak,ports})
  }
  if(w.group!=='N'){add(1,0,2,false);add(2,2,1,false);add(3,1,3,false)}
  const energy=()=>active.size-[...bonds.values()].reduce((a,b)=>
    a+(!b.weak||types[b.i]===types[b.j]?1:2),0)
  let last=0,cut=-1,serial=bonds.size,heat=0,firstBind=-1,firstJoin=-1
  assert.equal(w.U0,energy())
  assert.equal(ev.length,w.events)
  assert.equal(count(ev,e=>!e.accepted),w.blocked)
  for(const e of ev){
    const {op,i,j,t,bond_serial:v}=e
    assert(last<t&&t<=w.stop&&i<n&&j<n&&i>=0&&j>=0)
    last=t
    const u=energy()
    if(op===0){
      assert.equal(Math.abs(e.dx)+Math.abs(e.dy)+Math.abs(e.da),1)
      assert(e.move_mask>0&&e.move_mask<(1<<n))
    } else {
      assert.equal(e.accepted,1)
      if(op===1){assert(!active.has(i)&&!occupied.has('o'+i));active.add(i)}
      else if(op===2)assert(active.delete(i))
      else if(op===3||op===5){
        assert.equal(v,++serial)
        if(op===3){
          assert(active.delete(i))
          if(i>=4&&j>=4&&firstJoin<0)firstJoin=t
        } else if(i<4&&j>=4&&firstBind<0)firstBind=t
        add(v,i,j,op===5)
      } else {
        assert(op===4||op===6)
        const b=bonds.get(v)
        assert(b&&i===b.i&&j===b.j&&b.weak===(op===6))
        for(const k of b.ports)assert(occupied.delete(k))
        bonds.delete(v)
        if(op===4){
          active.add(i)
          if(w.group!=='N'&&v<=3&&cut<0)cut=t
        }
      }
    }
    assert.equal(e.U,energy())
    assert.equal(e.heat,e.U-u)
    heat+=e.heat
    verified++
  }
  assert.equal(w.cut,cut)
  assert.equal(w.bind,firstBind)
  assert.equal(w.join,firstJoin)
  assert.equal(w.Q,heat)
  assert.equal(w.U,w.U0+heat)
  assert.equal(w.products,products.filter(p=>p.seed===w.seed).length)
  assert.equal(w.stop,w.group==='L'?(cut<0?2:cut):w.group==='D'?8:4)
  if(n===8) assert(Math.abs(w.weak_time+w.unbound_time-w.stop*16)<1e-9)
}
assert.equal(verified,events.length)
const round=x=>+x.toFixed(7)
function wilson(k,n){
  const z=1.95996398454,p=k/n,d=1+z*z/n,m=(p+z*z/(2*n))/d
  const h=z*Math.sqrt(p*(1-p)/n+z*z/(4*n*n))/d
  return [k,n,round(m-h),round(m+h)]
}
console.log('worlds, events, blocked, products',rows.length,verified,sum(rows,'blocked'),products.length)
console.log('Wilson fields: count, n, lower95, upper95. Paired fields: neither, N only, P only, both.')
const groups={}
for(const [g,start,n] of [['L',310000,512],['P',321000,64],['N',322000,64],['D',330000,16]]){
  const a=groups[g]=Array.from({length:n},(_,i)=>seeds.get(start+i))
  a.forEach((w,i)=>{assert.equal(w.group,g);assert.equal(w.init_seed,g==='P'||g==='N'?320000+i:0)})
  console.log(g,'worlds',n,'events',sum(a,'events'),'blocked',sum(a,'blocked'))
  if(g==='L'){
    const surv=[1/3,1,2].map(t=>count(a,w=>w.cut<0||w.cut>t))
    console.log('survival',surv,'RMST',sum(a,'stop')/n,'theory',-Math.expm1(-6)/3)
    continue
  }
  for(const k of ['contact','eligible','bind','join','products']){
    const hit=w=>k==='products'?w[k]>0:w[k]>=0
    console.log(k,wilson(count(a,hit),n))
    if(g!=='N')console.log(k,'before cut',wilson(count(a,w=>hit(w)&&(k==='products'||w.cut<0||w[k]<w.cut)),n))
  }
  if(g!=='N'){
    const races=[0,0,0,0]
    for(const {contact:t,cut:c} of a)
      races[t<0&&c<0?3:t<0?1:c<0||t<c?0:t===c?2:1]++
    console.log('contact first, cut first, tie, neither',races,'censored cut',count(a,w=>w.cut<0))
  }
  for(const key of ['intact_near','intact_far','other_near','other_far']){
    if(g==='N'&&key.startsWith('intact'))continue
    const exp=sum(a,key+'_t'),joins=sum(a,key+'_n')
    console.log(key,'joins, exposure, hazard, zero worlds',joins,round(exp),exp?round(joins/exp):'NA',count(a,w=>!w[key+'_t']))
  }
  for(const k of ['contact_time','eligible_time','weak_time','unbound_time','active_time','charges','relaxations','RR_join','RF_join','binds','offs','rebinds','dimers','trimers','rings'])
    console.log(k,round(sum(a,k)))
}
for(const k of ['contact','bind','join']){
  const cells=[0,0,0,0]
  groups.P.forEach((w,i)=>cells[2*Number(w[k]>=0)+Number(groups.N[i][k]>=0)]++)
  console.log('paired',k,cells)
}
