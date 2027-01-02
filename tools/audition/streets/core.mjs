// Drives STREETS' browser build as its own page does (buttons, encoders, keys, MIDI) and takes its sound and screen.
import fs from 'fs';import zlib from 'zlib';
export const SR=44100,BTN=Object.fromEntries(['FX','SEL','ENV','LFO','EDIT','GLO','HOME','SAVE','ARP','SEQ','PLAY','REC','OCT-','OCT+'].map((n,i)=>[n,i]));
export const ENC={SELECT:0,ALGO:1,PRESET:2,K1:3,K2:4,K3:5,K4:6};
export class Box{
 async boot(){const me=this,v=()=>new DataView(me.mem.buffer),any=o=>new Proxy(o,{get:(t,k)=>k in t?t[k]:()=>0});this.t=0;
  const wasi=any({clock_time_get:(a,b,o)=>{v().setBigUint64(o,BigInt(Math.round(me.t/SR*1e9)),true);return 0},fd_write:(f,i,n,o)=>{v().setUint32(o,0,true);return 0}});
  const r=await WebAssembly.instantiate(fs.readFileSync('streets.wasm'),{wasi_snapshot_preview1:wasi,env:any({})});
  const x=this.x=r.instance.exports;this.mem=x.memory;x._initialize?.();x.web_data();x.web_master(3100);x.web_boot();this.out=[];this.rec=false;this.bm=0;this.ms(1500);return this}
 ms(ms){let n=Math.round(ms*SR/1000/128);while(n--){this.x.web_render(128);this.t+=128;if(this.rec){const b=this.mem.buffer,l=new Float32Array(b,this.x.web_out_l(),128),r=new Float32Array(b,this.x.web_out_r(),128),o=new Float32Array(256);for(let i=0;i<128;i++){o[2*i]=l[i];o[2*i+1]=r[i]}this.out.push(o)}}}
 btn(...n){this.bm=n.reduce((a,b)=>a|1<<BTN[b],0);this.x.web_buttons(this.bm)}
 tap(n,hold=80){const p=this.bm;this.x.web_buttons(p|1<<BTN[n]);this.ms(hold);this.x.web_buttons(p);this.ms(120)}
 enc(n,d){const s=Math.sign(d);for(let i=0;i<Math.abs(d);i++){this.x.web_enc(ENC[n],s);this.ms(40)}}
 keys(list){this.x.web_keys(list.reduce((a,k)=>a|1<<k,0))}
 start(){this.out=[];this.rec=true} stop(){this.rec=false;const o=new Float32Array(this.out.length*256);this.out.forEach((a,i)=>o.set(a,i*256));this.out=[];return o}
 str(p){const u=new Uint8Array(this.mem.buffer);let s='';while(p&&u[p])s+=String.fromCharCode(u[p++]);return s}
 labels(){return Array.from({length:27},(_,k)=>this.str(this.x.kn_label(k)))}
 fb(){return new Uint16Array(this.mem.buffer,this.x.web_fb(),57600).slice()}
 png(f){writePng(f,[this.fb()],1)}
}
const crcT=Array.from({length:256},(_,n)=>{let c=n;for(let k=0;k<8;k++)c=c&1?0xedb88320^(c>>>1):c>>>1;return c>>>0});
const crc=b=>{let c=~0;for(const x of b)c=crcT[(c^x)&255]^(c>>>8);return(~c)>>>0};
export function writePng(f,fbs,cols){const rows=Math.ceil(fbs.length/cols),W=240*cols,H=240*rows,raw=Buffer.alloc(H*(1+W*3));
 fbs.forEach((fb,i)=>{const ox=i%cols*240,oy=(i/cols|0)*240;for(let y=0;y<240;y++)for(let x=0;x<240;x++){let p=fb[y*240+x];p=((p>>8)|(p<<8))&65535;const o=(oy+y)*(1+W*3)+1+(ox+x)*3;raw[o]=(p>>11)*255/31;raw[o+1]=((p>>5)&63)*255/63;raw[o+2]=(p&31)*255/31}});
 const ch=(t,d)=>{const b=Buffer.concat([Buffer.from(t),d]),l=Buffer.alloc(4),c=Buffer.alloc(4);l.writeUInt32BE(d.length);c.writeUInt32BE(crc(b));return Buffer.concat([l,b,c])};
 const h=Buffer.alloc(13);h.writeUInt32BE(W);h.writeUInt32BE(H,4);h[8]=8;h[9]=2;
 fs.writeFileSync(f,Buffer.concat([Buffer.from([137,80,78,71,13,10,26,10]),ch('IHDR',h),ch('IDAT',zlib.deflateSync(raw)),ch('IEND',Buffer.alloc(0))]))}
export function writeWav(f,a){const p=Buffer.alloc(44+a.length*2);p.write('RIFF',0);p.writeUInt32LE(36+a.length*2,4);p.write('WAVEfmt ',8);p.writeUInt32LE(16,16);p.writeUInt16LE(1,20);p.writeUInt16LE(2,22);p.writeUInt32LE(SR,24);p.writeUInt32LE(SR*4,28);p.writeUInt16LE(4,32);p.writeUInt16LE(16,34);p.write('data',36);p.writeUInt32LE(a.length*2,40);for(let i=0;i<a.length;i++)p.writeInt16LE(Math.max(-32767,Math.min(32767,Math.round(a[i]*32767))),44+i*2);fs.writeFileSync(f,p)}
