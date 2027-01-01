// SPDX-License-Identifier: GPL-3.0-only
// Izar and her forest as shapes: reads the lab's drawing (docs/labs/izar-lab.html) and writes each shape's points to a
// JSON file for pack.py. Her hands are drawn here (held): one over the top, one from below, a fingertip on each hole.
//   node tools/ocarina/shapes.js OUT.json && python3 tools/ocarina/pack.py OUT.json apps/companion/ocarina_art.h
const fs=require('fs');const L=fs.readFileSync(__dirname+'/../../docs/labs/izar-lab.html','utf8').split('\n');
const get=(a)=>{const i=L.findIndex(l=>l.startsWith(a));if(i<0)throw a;if(/\}\s*(\/\*.*)?$/.test(L[i])&&!/\{\s*(\/\*.*)?$/.test(L[i])||a.startsWith('const'))return L[i];let j=i;while(L[j]!=='}'&&!/\} *$/.test(L[j].slice(-3))||j===i){j++;if(L[j]==='}')break}return L.slice(i,j+1).join('\n')};
const grab=(a)=>{const i=L.findIndex(l=>l.startsWith(a));let j=i+1;while(L[j]!=='}'&&!L[j+1].startsWith('const SK'))j++;return L.slice(i,j+1).join('\n')};
const src=`
let sd=7;const rnd=()=>(sd=(sd*16807)%2147483647)/2147483647,jig=j=>(rnd()-.5)*2*j;
${L.find(l=>l.startsWith('const ring ='))}
${L.find(l=>l.startsWith('const leaf ='))}
${L.find(l=>l.startsWith('const starPts'))}
let OUT=[],M=[[1,0,0,1,0,0]],SC=1;const tr=(p)=>{const m=M[M.length-1];return[m[0]*p[0]+m[2]*p[1]+m[4],m[1]*p[0]+m[3]*p[1]+m[5]]};
const wash=(c,pts,col,a=1,base=1)=>OUT.push({t:'f',col,a,pts:pts.map(tr)});
const ink=(c,pts,closed=1,w=.95,col='#46363a')=>{const P=pts.map(tr),q=OUT[OUT.length-1];if(closed&&q&&q.t==='f'&&JSON.stringify(q.pts)===JSON.stringify(P)){q.o=col;return}OUT.push({t:closed?'o':'l',col,w,pts:P})};
const both=(c,p,col,a)=>{wash(c,p,col,a);ink(c,p)};
const dot=(c,x,y,r,col='#38292d')=>{const m=M[M.length-1],p=tr([x,y]);OUT.push({t:'c',col,pts:[p],r:r*Math.hypot(m[0],m[1])})};
const path=()=>{};
const ctx=new Proxy({save(){M.push([...M[M.length-1]])},restore(){M.pop()},translate(x,y){const m=M[M.length-1];m[4]+=m[0]*x+m[2]*y;m[5]+=m[1]*x+m[3]*y},scale(x,y){const m=M[M.length-1];m[0]*=x;m[1]*=x;m[2]*=y;m[3]*=y},rotate(a){const m=M[M.length-1],[p,q,r,s]=m,C=Math.cos(a),D=Math.sin(a);m[0]=p*C+r*D;m[1]=q*C+s*D;m[2]=r*C-p*D;m[3]=s*C-q*D},arc(x,y,r){if(Math.abs(r-1.3)<.01)dot(0,x,y,1.1,'#12284e')}},{get:(o,k)=>k in o?o[k]:()=>{},set:()=>true});
${L.find(l=>l.startsWith('const daisy'))}
${grab('function izar(')}
${grab('function forest(')}
const run=(m,f)=>{OUT=[];M=[m];sd=7;f();return OUT};
return {izar:(o)=>run([1.3,0,0,1.3,22.5,59.5],()=>izar(ctx,o)),forest:()=>run([1,0,0,1,0,0],()=>forest(ctx,1))}`;
const R=new Function(src)();

const X=75,SK='#e8b083',NA='#fbd3c6',INKC='#8a4f36',SL='#2f7448';
const cap=(x0,y0,x1,y1,w0,w1)=>{const a=Math.atan2(y1-y0,x1-x0),c=Math.cos(a),s=Math.sin(a),L=Math.hypot(x1-x0,y1-y0);return [[-w0*.55,0],[0,-w0/2],[L*.55,-(w0+w1)/4*1.04],[L-w1*.1,-w1/2],[L+w1*.5,0],[L-w1*.1,w1/2],[L*.55,(w0+w1)/4*1.04],[0,w0/2]].map(([u,v])=>[x0+u*c-v*s,y0+u*s+v*c])};
/* one hand over the top, the other from below, the ocarina at a slant */
function held(play){const oy=play?85:98,out=[],tl=play?-.14:-.24,T=p=>p.map(([u,v])=>[(X+u)*1.3+22.5,(oy+v)*1.3+59.5]),sh=(p,col,o=INKC)=>out.push({t:'f',col,a:1,o,pts:T(p)}),ln=(p,col='#a8623f')=>out.push({t:'l',col,pts:T(p)}),ro=(p)=>p.map(([u,v])=>[u*Math.cos(tl)-v*Math.sin(tl),u*Math.sin(tl)+v*Math.cos(tl)]);
 const el=(play?105:110)-oy,OC='#2f74d6';
 const finger=(a,b,c,e,w)=>{sh(cap(a,b,c,e,w,w-.4),SK,null);const t=Math.atan2(e-b,c-a),q=(u,v)=>[c+u*Math.cos(t)-v*Math.sin(t),e+u*Math.sin(t)+v*Math.cos(t)],L=Math.hypot(c-a,e-b)*.8;ln([q(-L,-w/2),q(0,-w/2),q(2.3,-.9),q(2.3,.9),q(0,w/2),q(-L,w/2)]);sh([q(-1,-1.2),q(1,-1.1),q(1.6,0),q(1,1.1),q(-1,1.2)],NA,null)};
 sh(cap(-19,86-oy,-33,el,12,12),SL,'#46363a');sh(cap(-33,el,-24,2,12,9),SL,'#46363a');                     /* the left arm goes up behind it */
 sh([[-27,4],[-27,-4],[-22,-9.5],[-14,-13],[-5,-14],[-1,-11],[-3,-4],[-14,4],[-22,7]],SK);
 sh(cap(19,86-oy,33,el,12,12),SL,'#46363a');
 sh(ro([[-1.5,-5],[-.8,-14],[4.6,-14],[6,-5]]),OC,'#46363a');sh(ro([[-23,1],[-17,-6],[-5,-8.7],[7,-8],[17,-3.5],[22,1],[16,6],[4,8.7],[-9,8.2],[-19,5.5]]),OC,'#46363a');
 ln(ro([[-2,-5.6],[4,-5.8],[10,-4]]),'#bedcff');
 const LF=[[-18,-6.5,-15.6,1.6,4.2],[-13.9,-9.2,-11.4,-.4,4.6],[-9.4,-11.2,-7,-2,4.7],[-4.9,-12,-2.8,-3.4,4.5]].map(f=>[...ro([[f[0],f[1]],[f[2],f[3]]]).flat(),f[4]]),RF=[[18,12,8.2,7.4,4.2],[17.6,8.6,5.6,4.0,4.6],[18,4.8,5.8,.2,4.7],[19.6,1.4,8.4,-3.6,4.5]];
 [...LF,...RF].forEach(f=>out.push({t:'c',col:'#12284e',pts:T([[f[2],f[3]]]),r:1.5}));      /* a hole under every fingertip */
 LF.forEach(f=>finger(...f));
 sh(cap(33,el,25,13,12,9.5),SL,'#46363a');                                                                  /* the right one comes from below, across it */
 sh([[27,15],[28,8],[24.5,1],[19,-1.5],[14,2],[12.5,8],[15,13.5],[21,17]],SK);
 RF.forEach(f=>finger(...f));
 sh([[21.5,12.5],[28.5,8.5],[31,12.5],[24.5,18]],'#8a5a3a','#46363a');
 return out}
const bare=(o)=>{const l=R.izar(o);let i=l.findIndex(q=>q.t==='f'&&q.col==='#2f7448'&&q.pts.length===10);return l.slice(0,i)};
const J=(a)=>JSON.stringify(a);
const idle=bare({}),play=bare({eye:'shut',play:1});
fs.writeFileSync(process.argv[2],J({idle,play,held:[held(0),held(1)],forest:R.forest()}));
