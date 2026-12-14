/**
 * OZI / UPSF 1080. Exact arithmetic image of controlled damping.
 * See OZI_UPSF_1080_CONTROLLED_DAMPING.txt. No dependencies.
 * Field values are residues, not approximations to complex amplitudes.
 *
 * const world = new Ozi1080Damped();            // Ramanujan seed
 * world.rate(1,1).seek(500);                    // start unit depth
 * world.speed(501,0).pulse(501,0,0,540).tick(); // swap after filtering
 * world.rate(502,0).speed(502,1).seek(540);     // release, resume motion
 * const [low,high] = [world.frame(0),world.frame(1)];
 * const saved = world.checkpoint();             // seed + program, separate
 * const twin = Ozi1080Damped.restore(saved);    // replays trusted program
 * twin.seek(500).cancelFrom(501).damp(501,3).seek(540);
 *
 * For one-word scalar output use new Ozi1080Damped16(). Its rate and
 * damp commands require multiples of 800. Decode with readRGB565(word).
 * Both engines report depth in original units and use distinct checkpoints.
 * Commands use absolute positive ticks. Rewind to change the past.
 * Only restore trusted checkpoint data. Replay work depends on the program.
 */
export const N=1080, P=704161, ETA=80606, OMEGA=145336, MAX_EVENTS=48598;
export const P16=47521, ETA16=1343, OMEGA16=258, QUANTUM16=800;
const K=N/2, M=N*N, LAST=0xffffffff;
export function ramanujanSeed() {
  const mu=new Int32Array(N+1), X=new Int32Array(M);
  mu[1]=1;
  for(let d=1;d<=N;d++) for(let k=2*d;k<=N;k+=d) mu[k]-=mu[d];
  for(let d=1;d<=N;d++) for(let q=d;q<=N;q+=d) {
    const u=d*mu[q/d];
    if(u) for(let x=d-1;x<N;x+=d) X[(q-1)*N+x]+=u;
  }
  return X;
}

export function littleEndianBytes(words) {
  if(!(words instanceof Uint16Array)||words.length!==M) throw new Error("Invalid grid");
  const out=new Uint8Array(2*M);
  for(let i=0;i<M;i++) {out[i*2]=words[i]&255; out[i*2+1]=words[i]>>8;}
  return out;
}
export function wordsFromBytes(bytes) {
  if(!(bytes instanceof Uint8Array)||bytes.length!==2*M) throw new Error("Invalid byte length");
  const out=new Uint16Array(M);
  for(let i=0;i<M;i++) out[i]=bytes[2*i]+256*bytes[2*i+1];
  return out;
}

// A single RGB565 word for the field of order 47521.
const color16=new Uint16Array(P16), inverse16=new Int32Array(65536);
inverse16.fill(-1); inverse16[0]=0;
for(let v=1;v<P16;v++) {
  const s=v>(P16-1)/2?v-P16:v, u=Math.abs(s)-1, h=Math.floor(u/48);
  let r=1;
  while(r*(r+1)/2<=h) r++;
  const b=h-r*(r-1)/2, g=u%48+Math.floor(r/2);
  const c=s>0?(r<<11)|(g<<5)|b:(b<<11)|(g<<5)|r;
  if(inverse16[c]!==-1) throw new Error("Color collision");
  color16[v]=c;
  inverse16[c]=v;
}
export function readRGB565(w) {
  if(!Number.isInteger(w)||w<0||w>65535||inverse16[w]<0) throw new Error("Invalid 47521 color");
  return inverse16[w];
}

// Two timed masks. Use from a fresh seed with zero depth and no other
// contacts. Hold with any speed and any allowed rate, without contacts.
// To release on a preprogrammed timeline, schedule readProtected later.
function firstMask(w,t) {
  w.tilePulse(t,1,4,0,0,K).tilePulse(t,1,4,0,3,K);
}
function secondMask(w,t,dir) {
  for(let j=0;j<4;j++) w.tilePulse(t,1,4,0,j,dir*((j===0||j===3)?135:405));
  w.tilePulse(t,2,1,1,0,K);
}
function maskTime(w,t) {
  if(!Number.isInteger(t)||t<=w.time||t>=LAST) throw new RangeError("Need two future ticks");
}
export function writeProtected(w,t=w.time+1) {
  maskTime(w,t);
  w.rate(t,0).speed(t,0);
  firstMask(w,t);
  w.speed(t+1,1);
  secondMask(w,t+1,1);
  return w;
}
export function readProtected(w,t=w.time+1) {
  maskTime(w,t);
  w.rate(t,0).speed(t,0);
  secondMask(w,t,-1);
  w.speed(t+1,-1);
  firstMask(w,t+1);
  return w;
}

// Call with the two versions of the SAME seed, after writing the pattern
// and before releasing. The caller supplies this provenance.
export function protectedNumerators(fine,compact) {
  if(!(fine instanceof Ozi1080Damped)||!(compact instanceof Ozi1080Damped16))
    throw new TypeError("Expected the fine and compact engines in that order");
  const a=fine.moments(), b=compact.moments();
  function lift(v,w) {
    // 28450 is P^{-1} modulo P16. The signed result is bounded by N^3.
    let x=v+P*((((w-v)*28450)%P16+P16)%P16);
    if(2*x>P*P16) x-=P*P16;
    if(Math.abs(x)>N*M) throw new Error("Inconsistent moment data");
    return x;
  }
  return {sum:lift(a.sum,b.sum),contrast:lift(a.contrast,b.contrast),denominator:M};
}

// Two independent fields use the same schedule and transform algorithm.
function createProfile(P,ETA,OMEGA,MAGIC,quantum,Plane) {
  const PERIOD=P-1;
  const mod = (x,m) => ((x % m)+m)%m;
  const f = x => mod(x,P);
  const n = x => mod(x,N);
  const index = (x,y) => y*N+x;
  const center = x => x>(P-1)/2 ? x-P : x;
  function integer(x,lo,hi) {
    if (!Number.isSafeInteger(x) || x<lo || x>hi) throw new RangeError("Invalid integer or range");
    return x;
  }
  function exponent(h) { return n(integer(h,Number.MIN_SAFE_INTEGER,Number.MAX_SAFE_INTEGER)); }
  function site(x,y) { return index(integer(x,0,N-1),integer(y,0,N-1)); }
  const root = new Plane(N);
  root[0]=1;
  for(let i=1;i<N;i++) root[i]=(OMEGA*root[i-1])%P;

  // Exact mixed-radix transform on one line. The input digit permutation
  // reverses the order of the radix stages. No floating approximations.
  const stages=[];
  let order=[0];
  for(const r of [5,3,3,3,2,2,2]) {
    const m=order.length, length=m*r, stride=N/length;
    const forward=new Plane(length*r), inverse=new Plane(length*r);
    const next=[];
    for(let j=0;j<r;j++) for(const i of order) next.push(j+r*i);
    order=next;
    for(let k=0;k<length;k++) for(let j=0;j<r;j++) {
      forward[k*r+j]=root[n(-j*k*stride)];
      inverse[k*r+j]=root[n(j*k*stride)];
    }
    stages.push({m,r,length,forward,inverse});
  }
  function transform(line,scratch,invert) {
    for(let i=0;i<N;i++) scratch[i]=line[order[i]];
    let read=scratch,write=line;
    for(const s of stages) {
      const {m,r,length}=s, table=invert?s.inverse:s.forward;
      for(let start=0;start<N;start+=length) for(let k=0;k<length;k++) {
        let sum=0;
        const base=start+(k%m), t=k*r;
        for(let j=0;j<r;j++) sum+=read[base+j*m]*table[t+j];
        write[start+k]=sum%P;
      }
      const tmp=read; read=write; write=tmp;
    }
    // Seven stages leave the unnormalized transform in line.
    if(invert) for(let i=0;i<N;i++) line[i]=((P-PERIOD/N)*line[i])%P;
  }
  function project(A,vertical,plus) {
    const out=new Plane(M), line=new Plane(N), tmp=new Plane(N);
    const stride=vertical?N:1;
    for(let r=0;r<N;r++) {
      const base=vertical?r:r*N;
      for(let i=0;i<N;i++) line[i]=A[base+i*stride];
      transform(line,tmp,false);
      line.fill(0,plus?K:0,plus?N:K);
      transform(line,tmp,true);
      for(let i=0;i<N;i++) out[base+i*stride]=line[i];
    }
    return out;
  }
  function minus(X,Y) {
    const out=new Plane(M);
    for(let i=0;i<M;i++) out[i]=(X[i]+P-Y[i])%P;
    return out;
  }
  function split(seed) {
    if(!seed || seed.length!==M) throw new RangeError("Expected 1080 by 1080");
    const X=new Plane(M);
    for(let i=0;i<M;i++) X[i]=f(integer(seed[i],-N,N));
    const pos=project(X,false,true), neg=minus(X,pos);
    const a=project(pos,true,true), b=project(neg,true,true);
    return {a,b,c:minus(neg,b),d:minus(pos,a)};
  }
  // Co-moving coordinates: only b,c take part in contacts.
  function contact(B,C,addr,r,h) {
    const x=(addr%N+r)%N, y=Math.floor(addr/N);
    const i=index(x,(y+N-r)%N), j=index(x,(y+r)%N);
    const delta=f((root[h]-1)*(B[i]-C[j]));
    const half=(delta+(delta%2)*P)/2;
    B[i]=(B[i]+half)%P;
    C[j]=(C[j]+P-half)%P;
  }
  function bump(map,key,h) {
    const t=n((map.get(key)||0)+h);
    if(t) map.set(key,t); else map.delete(key);
  }
  function gcd(a,b) { while(b) {const t=a%b; a=b; b=t;} return a; }

  // etaPower is indexed modulo P-1. The filter acts on a whole plane,
  // including frequencies created outside the initial quadrant by contacts.
  const etaPower=new Plane(PERIOD);
  etaPower[0]=1;
  for(let i=1;i<PERIOD;i++) etaPower[i]=(ETA*etaPower[i-1])%P;
  function filter(A,k) {
    k=mod(k,PERIOD);
    if(!k || !A.some(v=>v!==A[0])) return; // Spatial constants have level zero.
    if(k===PERIOD/2) {
      // (-1)^(|kx|+|ky|) translates by (K,K).
      for(let y=0;y<K;y++) for(let x=0;x<N;x++) {
        const i=index(x,y), j=index((x+K)%N,y+K), v=A[i];
        A[i]=A[j]; A[j]=v;
      }
      return;
    }
    const line=new Plane(N), tmp=new Plane(N), factor=new Plane(N);
    for(let i=0;i<N;i++) factor[i]=etaPower[(k*Math.min(i,N-i))%PERIOD];
    for(const stride of [1,N]) for(let r=0;r<N;r++) {
      const base=stride===1?r*N:r;
      for(let i=0;i<N;i++) line[i]=A[base+i*stride];
      transform(line,tmp,false);
      for(let i=0;i<N;i++) line[i]=(line[i]*factor[i])%P;
      transform(line,tmp,true);
      for(let i=0;i<N;i++) A[base+i*stride]=line[i];
    }
  }

  // A one-tick periodic mask is a set of independent simultaneous gates.
  // For an axis, concatenate the d residue classes of each divisor d of N.
  const starts=new Int32Array(N+1).fill(-1),classes=[];
  for(let d=1;d<=N;d++) if(N%d===0) {
    starts[d]=classes.length;
    for(let i=0;i<d;i++) classes.push([d,i]);
  }
  const RADIX=classes.length;
  function axisClass(period,offset) {
    if(starts[integer(period,1,N)]<0) throw new RangeError("Period must divide 1080");
    return starts[period]+integer(offset,0,period-1);
  }
  function applyTiles(B,C,tiles,r,dir) {
    for(const [code,h] of tiles) {
      if(!h) continue;
      const [dx,x0]=classes[Math.floor(code/RADIX)], [dy,y0]=classes[code%RADIX];
      for(let y=y0;y<N;y+=dy) for(let x=x0;x<N;x+=dx)
        contact(B,C,index(x,y),r,dir>0?h:N-h);
    }
  }

  // Commands are [absolute tick, kind, site/depth/mask, normalized exponent].
  // A pulse contributes for one tick independently of the held setting.
  function compile(log,stop) {
    const points=new Map(), held=new Map();
    function point(t) {
      if(!points.has(t)) points.set(t,{changes:new Map(),extra:0n,tiles:[]});
      return points.get(t);
    }
    if(!stop) return {runs:[],phase:0,depth:0n};
    point(1);
    for(const [t,op,i,h] of log) {
      if(t>stop) break;
      const d=point(t);
      if(op===6) { d.tiles.push([i,h]); if(t<stop) point(t+1); continue; }
      if(op===4) { d.rate=BigInt(i); continue; }
      if(op===5) { d.extra+=BigInt(i); if(t<stop) point(t+1); continue; }
      if(op===3) { d.speed=h; continue; }
      if(op===2) {
        bump(d.changes,i,h);
        if(t<stop) bump(point(t+1).changes,i,-h);
      } else {
        const dh=op===0?h-(held.get(i)||0):h;
        bump(held,i,dh); bump(d.changes,i,dh);
      }
    }
    const times=[...points.keys()].sort((a,b)=>a-b), runs=[];
    let phase=0,speed=1,rate=0n,depth=0n;
    for(let i=0;i<times.length;i++) {
      const first=times[i], last=(times[i+1]??(stop+1))-1;
      const d=points.get(first);
      speed=d.speed??speed;
      rate=d.rate??rate;
      const inc=rate+d.extra;
      depth+=inc*BigInt(last-first+1);
      runs.push({first,last,phase,speed,loss:Number((inc/BigInt(quantum))%BigInt(PERIOD)),tiles:d.tiles,changes:d.changes});
      phase=n(phase+speed*((last-first+1)%N));
    }
    return {runs,phase,depth};
  }
  function runPart(B,C,active,phase,speed,length,dir) {
    if(!active.size || length===0) return;
    if(active.size===1 || speed===0) {
      // At one site, different phases touch disjoint pairs, repeated ones fuse.
      const period=N/gcd(N,speed), laps=Math.floor(length/period), rest=length%period;
      for(const [i,h] of active) for(let j=0;j<Math.min(length,period);j++) {
        const power=n(dir*h*((laps+(j<rest?1:0))%N));
        if(power) contact(B,C,i,n(phase+speed*(j+1)),power);
      }
      return;
    }
    // Distinct sites commute at the same tick. Across ticks keep the order.
    for(let j=0;j<length;j++) {
      const dt=dir>0?j+1:length-j, r=n(phase+speed*(dt%N));
      for(const [i,h] of active) contact(B,C,i,r,dir>0?h:N-h);
    }
  }
  // In the translating coordinates the two untouched planes can be filtered
  // once. For b,c fuse all consecutive depth factors between contacts.
  function walk(D,log,from,to) {
    const lo=Math.min(from,to),hi=Math.max(from,to),dir=to<from?-1:1;
    const full=compile(log,hi), runs=full.runs, active=new Map();
    let total=0,pending=0;
    function flush() {
      if(pending) { filter(D.b,pending); filter(D.c,pending); pending=0; }
    }
    function modify(d,sign) { for(const [i,h] of d) bump(active,i,sign*h); }
    if(dir<0) for(const r of runs) modify(r.changes,1);
    for(let j=0;j<runs.length;j++) {
      const run=runs[dir>0?j:runs.length-1-j];
      if(dir>0) modify(run.changes,1);
      const start=Math.max(lo+1,run.first);
      if(start<=run.last) {
        const before=n(run.phase+run.speed*((start-run.first)%N));
        const length=run.last-start+1, loss=run.loss;
        const span=dir*loss*length%PERIOD;
        total=(total+span)%PERIOD;
        if(run.tiles.length) {
          // Compilation isolates this tick. Same-site exponents add modulo N.
          const r=n(before+run.speed);
          if(dir>0) pending=(pending+loss)%PERIOD;
          flush();
          for(const [i,h] of active) contact(D.b,D.c,i,r,dir>0?h:N-h);
          applyTiles(D.b,D.c,run.tiles,r,dir);
          if(dir<0) pending=-loss;
        } else if(!active.size) pending=(pending+span)%PERIOD;
        else if(!loss) {
          flush();
          runPart(D.b,D.c,active,before,run.speed,length,dir);
        } else {
          for(let l=0;l<length;l++) {
            const dt=dir>0?l+1:length-l,r=n(before+run.speed*(dt%N));
            if(dir>0) pending=(pending+loss)%PERIOD;
            flush();
            for(const [i,h] of active) contact(D.b,D.c,i,r,dir>0?h:N-h);
            if(dir<0) pending=-loss;
          }
        }
      }
      if(dir<0) modify(run.changes,-1);
    }
    flush();
    if(total) { filter(D.a,total); filter(D.d,total); }
    return dir>0 ? full : compile(log,to);
  }

  // At fixed time the two RGB565 exposures share their high color bits.
  // Two groups of four low bits complete the exact scalar residue.
  const coarse=new Uint16Array(1376), nibble=new Uint16Array(16);
  for(let q=0;q<coarse.length;q++) {
    const h=Math.floor(q/12);
    let r=1;
    while(r*(r+1)/2<=h) r++;
    const b=h-r*(r-1)/2, g=q%12+Math.floor(r/4);
    coarse[q]=(r<<12)|(g<<7)|(b<<1);
  }
  for(let t=0;t<16;t++) nibble[t]=((t&8)<<8)|((t&6)<<4)|(t&1);
  function word(v,part) {
    if(quantum>1) return color16[v];
    if(v===0) return 0;
    const s=center(v),u=Math.abs(s)-1, c=coarse[u>>8];
    const base=s>0?c:((c&0xf000)>>11)|(c&0x0780)|((c&0x001e)<<11);
    return base|nibble[(u>>(4*part))&15];
  }
  function tag(w) { return ((w>>8)&8)|((w>>4)&6)|(w&1); }
  function readPair(low,high) {
    integer(low,0,65535); integer(high,0,65535);
    if(quantum>1) {
      if(low!==high) throw new Error("Inconsistent 47521 colors");
      return readRGB565(low);
    }
    if(!low&&!high) return 0;
    if((low^high)&0xf79e) throw new Error("Inconsistent coarse colors");
    const x=low>>12, y=(low>>1)&15, r=Math.max(x,y), b=Math.min(x,y);
    const j=((low>>7)&15)-Math.floor(r/4);
    if(x===y || j<0 || j>=12) throw new Error("Invalid arithmetic color");
    const u=(12*(r*(r-1)/2+b)+j)*256+16*tag(high)+tag(low);
    if(u>=(P-1)/2) throw new Error("Color outside the field");
    return x>y?u+1:P-1-u;
  }
  function sample(D,r,x,y) {
    const xp=(x+r)%N, xm=(x+N-r)%N, yp=(y+r)%N, ym=(y+N-r)%N;
    return [D.a[index(xm,ym)],D.b[index(xp,ym)],
            D.c[index(xp,yp)],D.d[index(xm,yp)]];
  }
  class Ozi1080Damped {
    #seed; #D; #depth=0n; #time=0; #phase=0; #log=[];
    constructor(seed=ramanujanSeed()) {
      if(!seed || seed.length!==M) throw new RangeError("Expected 1080 by 1080");
      this.#seed=new Int16Array(M);
      for(let i=0;i<M;i++) this.#seed[i]=integer(seed[i],-N,N);
      this.#D=split(this.#seed);
    }
    get time() { return this.#time; }
    get phase() { return this.#phase; }
    get depth() { return this.#depth; }
    get program() { return this.#log.map(v=>v.slice()); }
    #schedule(t,op,i,h) {
      integer(t,this.#time+1,LAST);
      if((op===4||op===5)&&i%quantum) throw new RangeError("Depth must be divisible by "+quantum);
      const rec=[t,op,i,exponent(h)];
      let lo=0, hi=this.#log.length;
      while(lo<hi) {
        const mid=Math.floor((lo+hi)/2);
        if(this.#log[mid][0]<=t) lo=mid+1; else hi=mid;
      }
      this.#log.splice(lo,0,rec);
      return this;
    }
    set(t,x,y,h)   { return this.#schedule(t,0,site(x,y),h); }
    add(t,x,y,h)   { return this.#schedule(t,1,site(x,y),h); }
    pulse(t,x,y,h) { return this.#schedule(t,2,site(x,y),h); }
    speed(t,s)     { return this.#schedule(t,3,0,s); }
    rate(t,d)      { return this.#schedule(t,4,integer(d,0,LAST),0); }
    damp(t,d)      { return this.#schedule(t,5,integer(d,0,LAST),0); }
    tilePulse(t,dx,dy,x0,y0,h) {
      return this.#schedule(t,6,axisClass(dx,x0)*RADIX+axisClass(dy,y0),h);
    }
    off(t,x,y)     { return this.set(t,x,y,0); }
    cancelFrom(t) {
      integer(t,this.#time+1,LAST);
      this.#log=this.#log.filter(v=>v[0]<t);
      return this;
    }
    seek(t) {
      integer(t,0,LAST);
      if(t!==this.#time) {
        const result=walk(this.#D,this.#log,this.#time,t);
        this.#phase=result.phase;
        this.#depth=result.depth;
        this.#time=t;
      }
      return this;
    }
    tick() { return this.seek(this.#time+1); }
    pixel(x,y) {
      site(x,y);
      const [a,b,c,d]=sample(this.#D,this.#phase,x,y),residue=(a+b+c+d)%P;
      return {a,b,c,d,residue,rgb565:word(residue,0),rgb565High:word(residue,1)};
    }
    // After writeProtected these are the two unnormalized inner products
    // with 1 and with the alternating pattern, reduced in the current field.
    moments() {
      const {a,b,c}=this.#D;
      let u=0,v=0;
      for(let i=0;i<M;i++) { u+=a[i]; v+=b[i]-c[i]; }
      return {sum:f(u),contrast:f(f(v)*etaPower[M/(2*quantum)])};
    }
    frame(part=0) {
      integer(part,0,1);
      const out=new Uint16Array(M),D=this.#D,r=this.#phase;
      for(let y=0;y<N;y++) {
        const ym=N*((y+N-r)%N),yp=N*((y+r)%N);
        for(let x=0;x<N;x++) {
          const xp=(x+r)%N,xm=(x+N-r)%N;
          const v=(D.a[ym+xm]+D.b[ym+xp]+D.c[yp+xp]+D.d[yp+xm])%P;
          out[index(x,y)]=word(v,part);
        }
      }
      return out;
    }

    // Seed plus ordered commands, including future commands. Replay on restore.
    checkpoint() {
      if(this.#log.length>MAX_EVENTS) throw new RangeError("Checkpoint event capacity exceeded");
      const hdr=new Uint32Array(4+3*this.#log.length);
      hdr.set([MAGIC,1,this.#time,this.#log.length]);
      let j=4;
      for(const [t,op,i,h] of this.#log) {
        hdr[j++]=t; hdr[j++]=i; hdr[j++]=op*N+h;
      }
      const out=new Uint16Array(M);
      for(let i=0;i<M;i++) {
        const digit=i<8*hdr.length?(hdr[i>>3]>>>(4*(i&7)))&15:0;
        out[i]=((this.#seed[i]+N)<<4)|digit;
      }
      return out;
    }
    static restore(words) {
      if(!(words instanceof Uint16Array)||words.length!==M) throw new Error("Expected one 1080 square checkpoint");
      const hdr=new Uint32Array(M/8), seed=new Int16Array(M);
      for(let i=0;i<M;i++) {
        hdr[i>>3]|=(words[i]&15)<<(4*(i&7));
        seed[i]=integer(words[i]>>4,0,2*N)-N;
      }
      if(hdr[0]!==MAGIC||hdr[1]!==1||hdr[3]>MAX_EVENTS) throw new Error("Invalid checkpoint header");
      const log=[],t=hdr[2];
      let j=4,last=0;
      for(let k=0;k<hdr[3];k++) {
        const at=integer(hdr[j++],Math.max(1,last),LAST),i=hdr[j++];
        const value=integer(hdr[j++],0,7*N-1),op=Math.floor(value/N),h=value%N;
        if((op<3&&i>=M)||(op===3&&i!==0)||((op===4||op===5)&&(h!==0||i%quantum))||(op===6&&i>=RADIX*RADIX)) throw new Error("Invalid command");
        log.push([at,op,i,h]); last=at;
      }
      for(;j<hdr.length;j++) if(hdr[j]!==0) throw new Error("Nonzero padding");
      const world=new Ozi1080Damped(seed);
      world.#log=log;
      return world.seek(t);
    }
  }

  // Optional checks. The split, filtering and replay checks use the full grid.
  function check() {
    const assert=(ok,label)=>{ if(!ok) throw new Error("Failed "+label); };
    const fine=quantum===1;
    const [sqrtInv,wave,k0,k2,expected]=fine ?
      [240346,179424,637183,642857,185098] : [4139,4138,11155,46538,39521];
    assert(etaPower[(M/quantum)%PERIOD]===(P+1)/2 && etaPower[M/(2*quantum)]===sqrtInv,"depth root");
    assert(sqrtInv*(root[135]+root[945])%P===1,"compatible roots");
    for(const q of [2,3,5]) assert(root[N/q]!==1,"phase order");
    for(const q of [2,3,5,fine?163:11]) assert(etaPower[PERIOD/q]!==1,"depth order");
    for(let i=0;i<P;i++) assert(readPair(word(i,0),word(i,1))===i,"color");
    const x=new Int16Array(M);
    for(let i=0;i<M;i++) x[i]=1-2*(i&1);
    const w=new Ozi1080Damped(x).speed(1,0).pulse(1,0,0,K).damp(1,quantum).speed(3,1);
    w.seek(2);
    assert(w.pixel(0,0).c===wave && w.pixel(0,0).b===0,"filter before swap");
    w.tick();
    assert(w.pixel(N-1,1).residue===0,"first program");
    w.seek(0).cancelFrom(1).speed(1,0).pulse(1,0,0,K).seek(1);
    assert(w.pixel(0,0).c===1 && w.pixel(0,0).b===0,"reverse and branch");
    w.rate(2,quantum).rate(3,0).speed(3,1).tick();
    assert(w.pixel(0,0).c===k0 && w.pixel(0,2).c===k2,"filter after swap");
    w.tick().pulse(4,N-2,2,K);
    assert(w.depth===BigInt(quantum) && w.phase===1 && w.pixel(N-1,1).residue===expected,"second program");
    const z=Ozi1080Damped.restore(wordsFromBytes(littleEndianBytes(w.checkpoint())));
    assert(z.time===3 && z.depth===BigInt(quantum) && z.program.length===w.program.length,"replay metadata");
    z.tick(); w.tick();
    for(const part of [0,1]) {
      const a=w.frame(part),b=z.frame(part);
      assert(a.every((v,i)=>v===b[i]),"continuation");
    }
    z.seek(0);
    const l=z.frame(0),h=z.frame(1);
    for(let i=0;i<M;i++) assert(readPair(l[i],h[i])===f(x[i]),"rewind");
    return {grid:N,colors:P,depthBeforeSwap:0,depthAfterSwap:expected,restart:true,reverse:true};
  }

  // Write one alternating pattern into the constant difference of b,c.
  // All values are checked at every site. This demo uses only positive
  // time. No inverse filter or saved screen is used for readout.
  function demo(hold=1000000) {
    integer(hold,1,LAST-4);
    const x=new Int16Array(M);
    for(let y=0;y<N;y++) for(let i=0;i<N;i++)
      x[index(i,y)]=(i%2?-1:1)*(y%4<2?1:-1);
    const w=new Ozi1080Damped(x);
    writeProtected(w);
    const hidden=etaPower[M/(2*quantum)];
    w.rate(3,quantum).seek(hold+2);
    if(w.depth!==BigInt(hold)*BigInt(quantum)) throw new Error("Wrong cumulative depth");
    for(let y=0;y<N;y++) for(let i=0;i<N;i++) {
      const v=w.pixel(i,y);
      if(v.a||v.d||v.b!==hidden||v.c!==P-hidden||v.residue) throw new Error("Hidden mode mismatch");
    }
    const m=w.moments();
    if(m.sum || m.contrast!==M%P) throw new Error("Wrong moments");
    readProtected(w);
    w.seek(hold+4);
    const low=w.frame(0), high=w.frame(1);
    for(let i=0;i<M;i++) if(readPair(low[i],high[i])!==f(x[i])) throw new Error("Readout mismatch at "+i);
    return {hold,hidden:[0,hidden,P-hidden,0],recovered:M,time:w.time};
  }

  return {Engine:Ozi1080Damped,readPair,check,demo};
}

const fineProfile=createProfile(P,ETA,OMEGA,0x4f5a4431,1,Uint32Array);
const compactProfile=createProfile(P16,ETA16,OMEGA16,0x4f5a4432,QUANTUM16,Uint16Array);
export const Ozi1080Damped=fineProfile.Engine, Ozi1080Damped16=compactProfile.Engine;
export const readPair=fineProfile.readPair;
export const protectedModeDemo=fineProfile.demo, protectedModeDemo16=compactProfile.demo;
export function selfTest() {
  return [fineProfile.check(),compactProfile.check()];
}

// Small exhaustive certificate for the scalar prime-field model.
// Tests necessary power conditions. The explicit roots checked by
// selfTest provide compatible realizations at the two minima.
export function verifyProfiles() {
  const divisors=[];
  for(let i=1;i*i<=M;i++) if(M%i===0) {
    divisors.push(i);
    if(i*i!==M) divisors.push(M/i);
  }
  divisors.sort((x,y)=>x-y);
  function gcd(a,b) { while(b) {const t=a%b; a=b; b=t;} return a; }
  function pow2(k,p) {
    let v=1,a=2;
    while(k) {
      if(k%2) v=v*a%p;
      a=a*a%p;
      k=Math.floor(k/2);
    }
    return v;
  }
  let primes=0,primes16=0,minDepth=M+1,compactPrime=0;
  const unit=[];
  candidates: for(let k=1;k<=652;k++) {
    const p=k*N+1;
    for(let i=2;i*i<=p;i++) if(p%i===0) continue candidates;
    primes++;
    if(p<=65535) primes16++;
    for(const d of divisors) {
      const n=(p-1)/gcd(M/d,p-1);
      if(pow2(n,p)!==1) continue;
      if(d===1) unit.push(p);
      if(p<=65535 && d<minDepth) { minDepth=d; compactPrime=p; }
      break;
    }
  }
  if(primes!==215||primes16!==26||unit.length!==1||unit[0]!==P||
     minDepth!==QUANTUM16||compactPrime!==P16) throw new Error("Profile certificate failed");
  return {primes,primes16,unit,minDepth,compactPrime};
}
