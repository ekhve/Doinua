// The WebAssembly out of a saved copy of STREETS' play page. usage: node extract.mjs <play.html> (writes ./streets.wasm)
import fs from 'fs';
const s=fs.readFileSync(process.argv[2],'utf8');
const m=s.match(/window\.STREETS=(\{.*?\})\s*;?\s*<\/script>/s)||s.match(/window\.STREETS=(\{.*\});?/);
const D=JSON.parse(m[1]);fs.writeFileSync('streets.wasm',Buffer.from(D.wasm,'base64'));
console.log(Object.keys(D),fs.statSync('streets.wasm').size);fs.writeFileSync('tapes.json',JSON.stringify(D.tapes));
const M=await WebAssembly.compile(fs.readFileSync('streets.wasm'));
console.log(WebAssembly.Module.exports(M).map(e=>e.name+':'+e.kind).join(' '));console.log(JSON.stringify(WebAssembly.Module.imports(M)));
