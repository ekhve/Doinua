// Records the presets: node rec.mjs [bass|keys|lead|strings|drums] in a work folder with streets.wasm and ph.json (docs/audition/streets/README.md).
import {Box,writePng,writeWav} from './core.mjs';import fs from 'fs';
const N=JSON.parse(fs.readFileSync(new URL('names.json',import.meta.url))),P=JSON.parse(fs.readFileSync('ph.json')),BEAT=625;
fs.mkdirSync('wav',{recursive:true});const meta=[];
const zero=b=>{b.tap('GLO');b.ms(400);b.tap('GLO');b.ms(500);b.enc('K1',4);b.tap('GLO');b.ms(400);for(const k of['K1','K2','K3','K4'])b.enc(k,-110);b.ms(1500);const a=b.fb();b.tap('GLO');b.ms(400);for(const k of['K1','K2','K3','K4'])b.enc(k,-110);b.ms(1500);const c=b.fb();b.tap('HOME');b.ms(1000);return[a,c,b.fb()]};
const play=(b,ch,ns,len)=>{const ev=[];for(const[s,l,n,v]of ns){ev.push([s*BEAT,1,n,v]);ev.push([(s+l)*BEAT,0,n,0])}ev.sort((x,y)=>x[0]-y[0]||x[1]-y[1]);
 b.start();const t0=b.t;const at=()=>(b.t-t0)*1000/44100;for(const e of ev){while(at()<e[0])b.ms(3);b.x.web_midi_in(0,(e[1]?9:8)|(((e[1]?0x90:0x80)|ch)<<8)|e[2]<<16|e[3]<<24)}while(at()<len)b.ms(3);return b.stop()};
// drums, 4 bars: kick+hat, +snare, with rim/open/shaker, clap/perc fill; GM notes
const D=[];for(let b=0;b<4;b++){const o=b*4;D.push([o,.2,36,115],[o+1.5,.2,36,85],[o+2.5,.2,36,105],[o+1,.2,38,112],[o+3,.2,38,112]);if(b==1)D.push([o+3.75,.2,38,60]);
 for(let s=0;s<8;s++)if(!(b%2&&s==7))D.push([o+s*.5,.2,42,s&1?65:95]);if(b%2)D.push([o+3.5,.4,46,100]);if(b==2)for(let s=0;s<16;s++)D.push([o+s*.25,.2,70,s%4?55:80]);
 if(b==3)D.push([o+.75,.2,37,90],[o+1,.2,39,105],[o+2,.2,45,100],[o+2.25,.2,47,95],[o+2.5,.2,50,100],[o+2.75,.2,56,80],[o+3,.2,39,105]);if(b==0)D.push([o,.2,49,85])}
const T=[['drums',0,9,()=>D],['bass',1,1,()=>P.bass],['keys',2,2,()=>P.std],['lead',3,3,n=>P.lead],['strings',4,4,()=>P.std]];
const only=process.argv[2];
for(const[g,tr,ch,ph]of T){if(only&&only!==g)continue;const b=await new Box().boot();const z=zero(b);if(g===(only||'bass'))writePng('zero.png',z,3);b.enc('SELECT',tr);b.tap('ENV');b.ms(1500);const shots=[];
 N[g].forEach((nm,i)=>{if(g==='drums'||i>0)b.enc('PRESET',1);b.ms(200);const f=b.fb();b.ms(1500);const a=play(b,ch,ph(nm),g==='drums'?10600:12600);b.ms(1200);
  shots.push(g==='drums'?f:b.fb());const id=`${g}-${String(i+1).padStart(2,'0')}`;let pk=0,e=0;for(const x of a){pk=Math.max(pk,Math.abs(x));e+=x*x}writeWav(`wav/${id}.wav`,a);meta.push({id,g,nm,pk:+pk.toFixed(3),rms:+Math.sqrt(e/a.length).toFixed(4)})});
 writePng(`rec_${g}.png`,shots,10)}
fs.writeFileSync(only?`meta_${only}.json`:'meta.json',JSON.stringify(meta));for(const m of meta)if(m.pk>.99||m.rms<.008)console.log(m);console.log(meta.length);
