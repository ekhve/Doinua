// Records the crate's 16 bands and the 5 cuts: node crate.mjs, after rec.mjs, in the same work folder.
import {Box,writePng,writeWav} from './core.mjs';
const W=[0,2,4,6,7,9,11,12,14,16,18,19,21,23,24,26],ST=312.5;
async function mk(tr){const b=await new Box().boot();b.tap('GLO');b.ms(400);b.tap('GLO');b.ms(500);b.enc('K1',4);for(let p=0;p<2;p++){b.tap('GLO');b.ms(400);for(const k of['K1','K2','K3','K4'])b.enc(k,-110)}b.tap('HOME');b.ms(800);b.enc('SELECT',tr);b.tap('ENV');b.ms(1500);return b}
function seq(b,ev,len){b.start();const t0=b.t,at=()=>(b.t-t0)*1000/44100;const q=[];for(const[t,d,k]of ev){q.push([t,1,k]);q.push([t+d,0,k])}q.sort((x,y)=>x[0]-y[0]||x[1]-y[1]);for(const e of q){while(at()<e[0])b.ms(3);b.x.web_key(e[2],e[1],e[1]?110:0)}while(at()<len)b.ms(3);return b.stop()}
const pk=a=>a.reduce((m,x)=>Math.max(m,Math.abs(x)),0).toFixed(2);
{const b=await mk(5),s=[];b.enc('K2',-40);b.ms(2500);b.enc('K1',-120);b.ms(2500);
 for(let i=0;i<16;i++){if(i)b.enc('K2',1);b.ms(6000);s.push(b.fb());const ev=W.map((k,j)=>[j*ST,ST-8,k]);const C=[0,0,8,3,4,4,12,2,0,6,8,9,4,12,13,15];C.forEach((c,j)=>ev.push([5000+j*ST,ST-8,W[c]]));const a=seq(b,ev,11000);writeWav(`wav/crate-${String(i+1).padStart(2,'0')}.wav`,a);b.ms(1500);console.log('crate',i,pk(a))}writePng('rec_crate.png',s,8)}
{const b=await mk(6),s=[];for(let i=0;i<5;i++){b.enc('PRESET',1);b.ms(200);s.push(b.fb());b.ms(1500);const ks=[0,2,4,9,11,14];const a=seq(b,ks.map((k,j)=>[j*1250,1230,k]).concat([[7500,1200,18],[8750,300,1],[9375,300,8],[10000,900,23]]),11500);writeWav(`wav/cuts-0${i+1}.wav`,a);b.ms(1500);console.log('cuts',i,pk(a))}writePng('rec_cuts.png',s,8)}
