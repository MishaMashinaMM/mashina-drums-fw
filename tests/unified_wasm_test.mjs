import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
const {instance}=await WebAssembly.instantiate(readFileSync('build/emu/felucca.wasm'),{});
const e=instance.exports;e._initialize();e.web_ud_init();
assert.equal(e.web_ud_set(0,0,2,10),0);
assert.equal(e.web_ud_set(0,1,2,19),0);
assert.equal(e.web_ud_set(0,0,5,-64),0);
assert.equal(e.web_ud_set(0,1,5,64),0);
assert.equal(e.web_ud_set(0,1,7,20),0);
assert.equal(e.web_ud_hit(36,100),2);
function block(){e.web_ud_render(128);return [e.web_out_l(),e.web_out_r()].map(p=>Array.from(new Float32Array(e.memory.buffer,p,128)).reduce((a,v)=>a+Math.abs(v),0));}
let a=block();assert.ok(a[0]>0);assert.equal(a[1],0);
let right=0;for(let i=0;i<20;i++)right+=block()[1];assert.ok(right>0);
e.web_ud_panic();assert.deepEqual(block(),[0,0]);
assert.ok(e.web_ud_set(16,0,1,1));assert.ok(e.web_ud_set(0,1,3,99));
assert.ok(readFileSync('build/emu/unified.html','utf8').includes('unified-worklet.js'));
console.log('PASS: unified WASM stereo audition, layer delay, panic, validated controls and packaged page');
