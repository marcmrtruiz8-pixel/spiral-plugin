// X-Pad maths of the web prototype (padAt / layoutPads), sampled over the strip.
// Only change: the 4 s ceiling becomes 8 s, as agreed for the plugin.
const BEATS=[1/16,1/8,1/4,1/2,3/4,1,2,4,8,16];
const lines=[];
for(const bpm of [124,90,174])for(const layout of ['equal','log'])for(const snap of [true,false]){
  const beatMs=i=>Math.min(8000,Math.max(10,BEATS[i]*60000/bpm));
  const NP=10,padMs=j=>j===0?10:beatMs(j-1),M=.045;let pos;
  if(layout!=='log')pos=Array.from({length:NP},(_,j)=>(j+.5)/NP);
  else{const L=Array.from({length:NP},(_,j)=>Math.log(padMs(j))),a=L[0],b=L[NP-1];pos=L.map(l=>M+(1-2*M)*(l-a)/(b-a))}
  const nearestPad=f=>{let bj=0;pos.forEach((p,j)=>{if(Math.abs(p-f)<Math.abs(pos[bj]-f))bj=j});return bj};
  for(let k=0;k<=400;k++){let f=k/400,ms;
    if(snap)ms=padMs(nearestPad(f));
    else{let j0=0;while(j0<NP-2&&f>pos[j0+1])j0++;const j1=j0+1,t=Math.min(1,Math.max(0,(f-pos[j0])/(pos[j1]-pos[j0])));
      ms=(t<.002||t>.998)?padMs(t<.5?j0:j1):Math.exp(Math.log(padMs(j0))*(1-t)+Math.log(padMs(j1))*t)}
    lines.push([bpm,layout==='log'?1:0,snap?1:0,f,ms].join(' '))}}
require('fs').writeFileSync(process.argv[2],lines.join('\n')+'\n');
