// node regrid.mjs <parent of grid-N-step CLI output folders> > regrid.csv
// Conservative cell-overlap on a gnomonic cube. Reference fields piecewise
// constant on the N128 cells. No interpolation of unobserved local extremes.
import fs from 'node:fs';
import path from 'node:path';
import assert from 'node:assert/strict';
const root=process.argv[2]||'.',size=128;
const compact=process.argv[3]==='worlds';
let R=6371000,directory=root;
function fields(n,k){
  if(compact){
    const lines=fs.readFileSync(path.join(directory,'sample-'+n+'-'+k+'.csv'),'utf8').trim().split(/\r?\n/);
    const radius=+lines.shift();
    if(n===size)R=radius;
    assert(R>0&&R===radius&&lines.length===6*n*n);
    return lines.map(line=>{
      const [a,m,t]=line.split(',').map(Number);
      assert(a>0&&m>=0&&t>0);
      return {a,m,t};
    });
  }
  const f=path.join(root,'grid-'+n+'-'+k);
  const rows=file=>fs.readFileSync(path.join(f,file+'.csv'),'utf8').trim().split(/\r?\n/).slice(1);
  const cells=rows('regions').map((line,i)=>{
    const c=line.split(',');assert.equal(+c[0],i);assert.equal(+c[2],i%n);assert.equal(+c[3],Math.floor(i/n)%n);
    return {a:+c[7],m:+c[12],t:0};
  });
  const env=rows('environment');
  assert.equal(cells.length,6*n*n);assert.equal(env.length,cells.length);
  env.forEach((line,i)=>{const c=line.split(',');assert.equal(+c[0],i);cells[i].t=+c[4];});
  return cells;
}
function slices(n,i){
  let left=i*size,right=(i+1)*size,out=[];
  for(let j=Math.floor(left/n);j<Math.ceil(right/n);++j){
    out.push([j,2*Math.max(left,j*n)/(size*n)-1,2*Math.min(right,(j+1)*n)/(size*n)-1]);
  }
  return out;
}
function integral(u,v){return Math.atan2(u*v,Math.sqrt(1+u*u+v*v));}
function area(x,y,p,q){return R*R*(integral(y,q)-integral(y,p)-integral(x,q)+integral(x,p));}
function compare(n,k,ref){
  const coarse=fields(n,k),segments=Array.from({length:n},(_,i)=>slices(n,i));
  let total=0,maxerr=0,water=0,absolute=0,t_abs=0,maxT=0,sumRef=0,mixed=0;
  for(let id=0;id<coarse.length;++id){
    const c=coarse[id],face=Math.floor(id/(n*n));
    let m=0,t=0,a=0,wet=false,dry=false;
    for(let [i,x,y] of segments[id%n])for(let [j,p,q] of segments[Math.floor(id/n)%n]){
      const part=area(x,y,p,q),s=ref[(face*size+j)*size+i];
      assert(part>0);a+=part;m+=s.m*part/s.a;t+=s.t*part;
      if(s.m>0)wet=true;else dry=true;
    }
    if(wet&&dry)mixed+=c.a;
    const e=Math.abs(t/a-c.t);maxT=Math.max(maxT,e);t_abs+=e*c.a;
    maxerr=Math.max(maxerr,Math.abs(a/c.a-1));total+=c.a;
    water+=c.m;absolute+=Math.abs(m-c.m);sumRef+=m;
  }
  const dm=0.5*absolute/water,dt=t_abs/total;
  assert(maxerr<1e-9&&Math.abs(sumRef/water-1)<1e-10&&Math.abs(total/(4*Math.PI*R*R)-1)<1e-10);
  if(n===size)assert(dt<1e-9&&dm<1e-10);
  const row=[n,k*600,dm,dt,maxT,maxerr,Number(dm<=.02&&dt<=.1)];
  if(compact){row.unshift(path.basename(directory),R);row.push(mixed/total);}
  console.log(row.join(','));
}
const columns='n,time_s,water_half_L1,area_weighted_T_MAE_K,worst_T_diff_K,max_overlap_relative_error,screen_2pct_0p1K';
console.log(compact?'case,radius_m,'+columns+',area_in_cells_overlapping_wet_and_dry_ref':columns);
for(const dir of compact?['202-1','733-1','1976-1','202-1.5','202-0.5']:['']){
  directory=path.join(root,'world-'+dir);
  for(const k of compact?[0,36,144]:[0,144]){
    const ref=fields(size,k);
    for(const n of compact?[32,40,48,56,64,96,128]:[16,32,64,96,128])compare(n,k,ref);
  }
}
