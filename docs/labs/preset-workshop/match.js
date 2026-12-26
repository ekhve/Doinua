// SPDX-License-Identifier: GPL-3.0-only
// Loudness-independent fingerprint of one note, at the engine rate (44100 Hz).
// A Hann window and fractional octave bins tolerate small tuning differences.
function spectrum(x,start) {
  const N=2048, re=new Float64Array(N), im=new Float64Array(N);
  for(let i=0,j=0;i<N;i++) {
    re[j]=(x[start+i]||0)*(0.5-0.5*Math.cos(2*Math.PI*i/N));
    let bit=N>>1;
    while(j&bit) { j^=bit; bit>>=1; }
    j|=bit;
  }
  for(let width=2;width<=N;width*=2) {
    const half=width/2;
    for(let k=0;k<half;k++) {
      const c=Math.cos(2*Math.PI*k/width), s=-Math.sin(2*Math.PI*k/width);
      for(let i=k;i<N;i+=width) {
        const j=i+half, a=re[j]*c-im[j]*s, b=re[j]*s+im[j]*c;
        re[j]=re[i]-a; im[j]=im[i]-b;
        re[i]+=a; im[i]+=b;
      }
    }
  }
  const bands=new Float64Array(60);
  for(let i=1;i<N/2;i++) {
    const index=Math.floor(6*Math.log2(i));
    bands[index]+=re[i]*re[i]+im[i]*im[i];
  }
  return bands;
}
function fingerprint(x) {
  let peak=0,start=0;
  for(const sample of x) peak=Math.max(peak,Math.abs(sample));
  if(!Number.isFinite(peak)||peak<0.00001) return null;
  while(Math.abs(x[start])<peak*0.015) start++;
  const vector=[];
  // Relative amplitude over time, including the release after a 0.74s hold.
  for(let i=0;i<32;i++) {
    let energy=0;
    for(let j=start+i*2048;j<start+(i+1)*2048 && j<x.length;j++) energy+=x[j]*x[j];
    vector.push(Math.sqrt(energy/2048)/peak);
  }
  for(const offset of [0,3072,10000,24000,35840,48000]) {
    const bins=spectrum(x,start+offset);
    const total=bins.reduce((a,b)=>a+b,0);
    const weight=Math.min(1,Math.sqrt(total)/peak/75);
    for(const power of bins) vector.push(total ? weight*Math.sqrt(power/total) : 0);
  }
  return vector;
}
function distance(target,patch,note) {
  const raw=render(patch,note,false);
  const x=new Float32Array(raw.length/2);
  for(let i=0;i<x.length;i++) x[i]=(raw[2*i]+raw[2*i+1])/65536;
  const candidate=fingerprint(x);
  if(!candidate) return Infinity;
  return candidate.reduce((sum,v,i)=>sum+(target[i]-v)**2,0);
}
