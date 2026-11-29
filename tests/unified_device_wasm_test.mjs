import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
const {instance}=await WebAssembly.instantiate(readFileSync('build/emu/felucca.wasm'),{});
const e=instance.exports;e._initialize();e.web_nor_erase();e.web_boot();
e.web_master(700);
function block(n=128){e.web_render(n);return [e.web_out_l(),e.web_out_r()].map(p=>Array.from(new Float32Array(e.memory.buffer,p,n)).reduce((a,v)=>a+Math.abs(v),0));}
function run(blocks=12){let sum=[0,0];for(let i=0;i<blocks;i++){let a=block();sum[0]+=a[0];sum[1]+=a[1];}return sum;}
run(900); // boot splash, beyond the key lock
for(const p of [0,1,2,3,4])for(const j of [0,1])for(const f of [12,13,14,15])e.web_ud_device_set(p,j,f,0);
for(const [p,j,f,v] of [[0,0,5,-64],[0,1,2,19],[0,1,5,64],[0,1,7,20],[0,1,1,1]])assert.equal(e.web_ud_device_set(p,j,f,v),0);
assert.ok(e.web_ud_device_midi(1,0x90,36,100));assert.ok(e.web_ud_device_midi(1,0x80,36,0));
let a=run(4);assert.ok(a[0]>0,'real mixer plays A');assert.ok(e.web_ud_device_source(1)===2,'one input creates two independent voices');
a=run(15);assert.ok(a[1]>0,'delayed B reaches output');
e.web_ud_device_panic();run(6);assert.equal(e.web_ud_device_busy(),0);
for(const [source,note] of [[1,37],[2,38],[3,39],[4,40]])assert.ok(e.web_ud_device_midi(source,0x90,note,100));
run(2);
for(let i=1;i<=4;i++)assert.equal(e.web_ud_device_source(i),1,'source '+i);
assert.ok(e.web_ud_device_midi(3,0,0,0));run(2);
assert.equal(e.web_ud_device_source(3),0);
for(const i of [1,2,4])assert.equal(e.web_ud_device_source(i),1);
assert.ok(e.web_ud_device_midi(2,0xb0,120,0));run(2);
assert.equal(e.web_ud_device_source(2),0);assert.equal(e.web_ud_device_source(4),1);
e.web_ud_device_panic();run(6);assert.equal(e.web_ud_device_busy(),0);
// Both layers independently reach all three shared processors.
for(const j of [0,1])for(const f of [12,13,14])e.web_ud_device_set(0,j,f,0);
e.web_ud_device_set(0,0,12,100);e.web_ud_device_set(0,1,13,100);e.web_ud_device_set(0,1,14,100);
e.web_ud_device_midi(1,0x90,36,120);
let fx=0;for(let i=0;i<4;i++){block();fx |= e.web_ud_device_fx_input();}
assert.equal(fx,1,'immediate A goes only to chorus');
fx=0;for(let i=0;i<18;i++){block();fx |= e.web_ud_device_fx_input();}
assert.equal(fx&6,6,'delayed B feeds both delay and reverb');
for(const f of [12,13,14])assert.equal(e.web_ud_device_get(1,0,f),0,'other pad remains dry');
e.web_ud_device_kit_save();const bytes=new Uint8Array(e.memory.buffer,e.web_ud_kit_buffer(),e.web_ud_kit_size()).slice();
e.web_ud_device_set(0,0,12,0);
new Uint8Array(e.memory.buffer,e.web_ud_kit_buffer(),bytes.length).set(bytes);
assert.equal(e.web_ud_device_kit_load(bytes.length),0);assert.equal(e.web_ud_device_get(0,0,12),100);
console.log('PASS: independent per-layer effect buses and integrated kit restore');
e.web_ud_device_panic();run(8);e.web_ud_device_cores(2);
for(let p=0;p<6;p++){e.web_ud_device_set(p,0,2,[10,15,19,20][p%4]);e.web_ud_device_set(p,0,3,0);e.web_ud_device_set(p,1,1,0);e.web_ud_device_midi(1,0x90,36+p,110);}
let split=0;for(let i=0;i<5;i++){block();split|=e.web_ud_device_core_mask();}
assert.ok(split,'integrated mixer schedules active synthesis on simulated second core');
assert.ok(e.web_ud_device_busy()>0);
e.web_ud_device_cores(1);run(3);assert.equal(e.web_ud_device_core_mask(),0);
console.log('PASS: integrated simulated dual-core synthesis and one-core fallback');
console.log('PASS: unified device mixer, MIDI note/release, USB/TRS/BLE1/BLE2 isolation, panic and FX sends');
