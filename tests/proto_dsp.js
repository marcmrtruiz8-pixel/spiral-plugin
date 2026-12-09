// The SpiralDSP class from the validated web prototype, verbatim (reference for parity tests).
class SpiralDSP{
  constructor(sr){
    this.sr=sr;const N=Math.ceil(sr*4.5)+8;this.N=N;this.b=[new Float32Array(N),new Float32Array(N)];this.w=0;
    this.p={ms:250,glide:180,depth:.6,on:false,freeze:false,bands:[1,1,1],fbMax:.93,diff:.5,tone:.65,width:.3,vol:.85};
    this.cur=[250*sr/1000,250*sr/1000];this.l1=this.cur.map(Math.log);this.l2=this.l1.slice();this.g=0;
    this.xo=[0,1].map(()=>[this.bq(0,250),this.bq(0,250),this.bq(1,2500),this.bq(1,2500)]);
    this.ap=[[3.1,4.7],[3.6,5.3]].map(ch=>ch.map(ms=>({b:new Float32Array(Math.round(ms*sr/1000)),i:0})));
    this.apLen=this.ap.map(ch=>ch.reduce((s,a)=>s+a.b.length,0));
    this.lp=[0,0];this.hs=[0,0];this.meter={ms:250,rate:1,lvl:0};
  }
  bq(hp,f){const w=2*Math.PI*f/this.sr,c=Math.cos(w),al=Math.sin(w)/(2*Math.SQRT1_2),a0=1+al;
    const b0=hp?(1+c)/2:(1-c)/2,b1=hp?-(1+c):1-c;
    return{b0:b0/a0,b1:b1/a0,b2:b0/a0,a1:-2*c/a0,a2:(1-al)/a0,x1:0,x2:0,y1:0,y2:0}}
  run(f,x){const y=f.b0*x+f.b1*f.x1+f.b2*f.x2-f.a1*f.y1-f.a2*f.y2;f.x2=f.x1;f.x1=x;f.y2=f.y1;f.y1=y;return y}
  set(o){Object.assign(this.p,o)}
  sc(x){if(x>3)return 1;if(x<-3)return -1;const q=x*x;return x*(27+q)/(27+9*q)}
  process(inL,inR,oL,oR,n){
    const p=this.p,sr=this.sr,N=this.N;
    const a=1-Math.exp(-1/Math.max(1,p.glide*.5*sr/1000));
    const gT=(p.on&&!p.freeze)?1:0,ga=1-Math.exp(-1/(.008*sr));
    const d=p.depth,fb=p.freeze?1:(.2+(p.fbMax-.2)*Math.sqrt(d));
    const wet=p.freeze?1:Math.min(1,d*1.4),dry=1-.45*d*d;
    const lpa=1-Math.exp(-2*Math.PI*(1200*Math.pow(16000/1200,p.tone))/sr),hpa=1-Math.exp(-2*Math.PI*120/sr);
    const gap=.62*p.diff,base=p.ms*sr/1000,tgt=[base,base*(1+.035*p.width)];
    const c0=this.cur[0];let lv=0;
    for(let i=0;i<n;i++){
      this.g+=(gT-this.g)*ga;
      for(let c=0;c<2;c++){
        const x=c?inR[i]:inL[i],f=this.xo[c];
        const lo=this.run(f[1],this.run(f[0],x)),hi=this.run(f[3],this.run(f[2],x)),mi=x-lo-hi;
        const send=(p.bands[0]?lo:0)+(p.bands[1]?mi:0)+(p.bands[2]?hi:0);
        const lt=Math.log(Math.min(tgt[c],N-4));this.l1[c]+=(lt-this.l1[c])*a;this.l2[c]+=(this.l1[c]-this.l2[c])*a;
        let cur=this.cur[c],st=Math.exp(this.l2[c])-cur;
        if(st>.75)st=.75;if(st<-3)st=-3;cur+=st;this.cur[c]=cur;
        let rd=cur-this.apLen[c];if(rd<2)rd=2;
        let pos=this.w-rd;if(pos<0)pos+=N;
        const i0=pos|0,fr=pos-i0,i1=(i0+1)%N,bf=this.b[c];
        let y=bf[i0]+(bf[i1]-bf[i0])*fr;
        for(const ap of this.ap[c]){const bv=ap.b[ap.i],o=-gap*y+bv;ap.b[ap.i]=y+gap*o;ap.i=(ap.i+1)%ap.b.length;y=o}
        this.lp[c]+=(y-this.lp[c])*lpa;let t=this.lp[c];
        this.hs[c]+=(t-this.hs[c])*hpa;t-=this.hs[c];
        bf[this.w]=send*this.g+this.sc(t*fb);
        const out=this.sc((dry*x+wet*t)*p.vol);
        if(c)oR[i]=out;else oL[i]=out;
        lv+=t*t;
      }
      this.w=(this.w+1)%N;
    }
    this.meter={ms:this.cur[0]/sr*1000,rate:1-(this.cur[0]-c0)/n,lvl:Math.sqrt(lv/(2*n))*wet};
  }
}
module.exports={SpiralDSP};
