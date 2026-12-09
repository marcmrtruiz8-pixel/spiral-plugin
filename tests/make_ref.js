// Generates a test input, a parameter schedule and the prototype's reference output.
const fs=require('fs');const {SpiralDSP}=require('./proto_dsp.js');
const sr=48000,B=256,blocks=Math.ceil(sr*12/B),n=blocks*B,out=process.argv[2]||'.';
let s=987654;const rnd=()=>(s=s*16807%2147483647)/2147483647*2-1;
const inL=new Float32Array(n),inR=new Float32Array(n);
for(let i=0;i<n;i++){const t=i/sr,beat=(t*2)%1;
  const kick=Math.sin(2*Math.PI*(50*beat+3.4*(1-Math.exp(-beat*35))))*Math.exp(-beat*7)*.7;
  const hat=rnd()*.15*Math.exp(-((t*4)%1)*40), mel=Math.sin(2*Math.PI*660*t)*.2*Math.exp(-((t*2+.25)%1)*10);
  inL[i]=kick+hat+mel;inR[i]=kick+hat*.7+mel*1.2;}
const tone=v=>1200*Math.pow(16000/1200,v);
const sched=b=>{const t=b*B/sr,p={ms:250,glide:180,depth:.6,on:false,freeze:false,bands:[1,1,1],fbMax:.93,diff:.5,tone:.65,width:.3,vol:.85};
  if(t>.5&&t<6)p.on=true;
  if(t>2)p.ms=125; if(t>3)p.ms=500; if(t>3.5){p.ms=31.25;p.glide=600} if(t>4.2){p.ms=10;p.glide=40}
  if(t>4.8){p.ms=1000;p.depth=.9;p.diff=.9;p.tone=.3;p.width=.8;p.bands=[0,1,1]}
  if(t>5.5)p.bands=[1,0,0];
  if(t>7&&t<8.5)p.freeze=true; if(t>9){p.on=true;p.fbMax=.995;p.ms=2000;p.vol=1.1} if(t>10.5)p.on=false;
  return p};
const d=new SpiralDSP(sr);const oL=new Float32Array(n),oR=new Float32Array(n);const lines=[];
for(let b=0;b<blocks;b++){const p=sched(b);d.set(p);
  lines.push([p.on?1:0,p.freeze?1:0,p.ms,p.depth,p.glide,...p.bands,p.fbMax,p.diff,tone(p.tone),p.width,p.vol].join(' '));
  const o=b*B;d.process(inL.subarray(o,o+B),inR.subarray(o,o+B),oL.subarray(o,o+B),oR.subarray(o,o+B),B)}
const w=(f,a)=>fs.writeFileSync(out+'/'+f,Buffer.from(a.buffer));
w('in_l.f32',inL);w('in_r.f32',inR);w('ref_l.f32',oL);w('ref_r.f32',oR);
fs.writeFileSync(out+'/sched.txt',`${sr} ${B} ${blocks}\n`+lines.join('\n')+'\n');
let pk=0;for(let i=0;i<n;i++)pk=Math.max(pk,Math.abs(oL[i]));console.log('reference written, peak',pk.toFixed(3));
