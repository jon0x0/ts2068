// GPL-3.0. Train four legal ECM banks from the video's 8x1 colour pairs.
const rgb=Array.from({length:256},(_,c)=>[((c>>2)&7)*255/7,(c>>5)*255/7,(c&3)*85]);
const dist=(a,b)=>{let n=0;for(let j=0;j<a.length;j++){const d=a[j]-b[j];n+=d*d;}return n;};
const quant=c=>(Math.round(c[1]*7/255)<<5)|(Math.round(c[0]*7/255)<<2)|Math.round(c[2]*3/255);
function colors(hist){
 const entries=[];for(let c=0;c<256;c++)if(hist[c]>0)entries.push(c);
 if(!entries.length)return Array(8).fill(0);
 const centers=[entries.reduce((a,b)=>hist[b]>hist[a]?b:a)];
 while(centers.length<Math.min(8,entries.length)){
  let chosen=entries[0],best=-1;for(const c of entries){if(centers.includes(c))continue;const e=Math.min(...centers.map(k=>dist(rgb[c],rgb[k])))*Math.sqrt(hist[c]);if(e>best){best=e;chosen=c;}}centers.push(chosen);
 }
 for(let iteration=0;iteration<7;iteration++){
  const sums=centers.map(()=>[0,0,0,0]);for(const c of entries){let at=0,best=Infinity;centers.forEach((k,i)=>{const e=dist(rgb[c],rgb[k]);if(e<best){best=e;at=i;}});sums[at][3]+=hist[c];for(let j=0;j<3;j++)sums[at][j]+=hist[c]*rgb[c][j];}
  const used=[];sums.forEach((s,i)=>{let q=s[3]?quant(s.slice(0,3).map(v=>v/s[3])):centers[i];if(used.includes(q)){
   let best=-1;for(const c of entries){if(used.includes(c))continue;const e=hist[c]*Math.min(...used.map(k=>dist(rgb[c],rgb[k])));if(e>best){best=e;q=c;}}
  }used.push(q);});centers.splice(0,centers.length,...used);
 }
 while(centers.length<8)centers.push(centers.at(-1));return centers.sort((a,b)=>rgb[a][0]+2*rgb[a][1]+rgb[a][2]-rgb[b][0]-2*rgb[b][1]-rgb[b][2]);
}
export function selectPalette(samples){
 const histogram=new Uint32Array(65536);
 for(let at=0;at+23<samples.length;at+=24){
  let low=Infinity,high=-Infinity;const lum=[];for(let x=0;x<8;x++){const p=at+x*3,l=samples[p]+2*samples[p+1]+samples[p+2];lum.push(l);low=Math.min(low,l);high=Math.max(high,l);}
  const sums=[[0,0,0,0],[0,0,0,0]];for(let x=0;x<8;x++){const s=sums[Number(lum[x]>(low+high)/2)];s[3]++;for(let j=0;j<3;j++)s[j]+=samples[at+x*3+j];}
  const pair=sums.map(s=>quant(s[3]?s.slice(0,3).map(v=>v/s[3]):[samples[at],samples[at+1],samples[at+2]]));histogram[pair[0]*256+pair[1]]++;
 }
 // Pure black is already guaranteed by PAPER 0. Letterboxes and space must
 // not consume an entire learned bank at the expense of the actual picture.
 const pairs=[];for(let key=1;key<65536;key++)if(histogram[key]){const a=key>>8,b=key&255;pairs.push({a,b,n:histogram[key],v:[...rgb[a],...rgb[b]],bank:0});}
 if(!pairs.length){if(histogram[0])return new Uint8Array(64);throw Error('No colour samples decoded.');}
 const seeds=[pairs.reduce((a,b)=>b.n>a.n?b:a)];while(seeds.length<4){let chosen=pairs[0],best=-1;for(const p of pairs){const e=Math.min(...seeds.map(s=>dist(p.v,s.v)))*Math.sqrt(p.n);if(e>best){best=e;chosen=p;}}seeds.push(chosen);}
 let centers=seeds.map(p=>p.v.slice());
 for(let iteration=0;iteration<8;iteration++){
  const sums=centers.map(()=>Array(7).fill(0));for(const p of pairs){let best=Infinity;p.bank=0;centers.forEach((c,i)=>{const e=dist(p.v,c);if(e<best){best=e;p.bank=i;}});sums[p.bank][6]+=p.n;for(let j=0;j<6;j++)sums[p.bank][j]+=p.n*p.v[j];}
  centers=sums.map((s,i)=>s[6]?s.slice(0,6).map(v=>v/s[6]):centers[i]);
 }
 let banks;
 for(let iteration=0;iteration<3;iteration++){
  const hist=Array.from({length:8},()=>new Float64Array(256));for(const p of pairs){hist[p.bank*2][p.a]+=p.n;hist[p.bank*2+1][p.b]+=p.n;}
  banks=hist.map(colors);
  const error=banks.map(bank=>rgb.map(c=>Math.min(...bank.map(k=>dist(c,rgb[k])))));
  for(const p of pairs){let best=Infinity;for(let b=0;b<4;b++){const e=error[b*2][p.a]+error[b*2+1][p.b];if(e<best){best=e;p.bank=b;}}}
 }
 const palette=new Uint8Array(banks.flat());
 // Attribute zero fills unused screen space: its PAPER must be black.
 const black=palette.slice(8,16).indexOf(0);if(black>=0)[palette[8],palette[8+black]]=[palette[8+black],palette[8]];else palette[8]=0;
 return palette;
}
