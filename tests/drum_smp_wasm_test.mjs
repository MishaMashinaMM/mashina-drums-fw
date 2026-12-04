/* SPDX-License-Identifier: GPL-3.0-only */
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {crc32} from '../web/emu/drums-library-protocol.mjs';
const {instance}=await WebAssembly.instantiate(readFileSync('build/emu/felucca.wasm'),{}),e=instance.exports;
e._initialize();e.web_nor_erase();e.web_boot();
const nor=new Uint8Array(e.memory.buffer,e.web_nor(),e.web_nor_size());
const pcm=Uint8Array.from({length:10000},(_,i)=>Math.round(Math.sin(i*.14)*90)&255);
const h=new Uint8Array(256),d=new DataView(h.buffer);
h.set(new TextEncoder().encode('SMP1'));d.setUint32(4,1,true);d.setUint32(8,1,true);d.setUint32(12,pcm.length,true);d.setUint32(16,crc32(pcm),true);
d.setUint32(24,pcm.length,true);d.setUint32(28,22050,true);h.set(new TextEncoder().encode('TEST PCM'),32);d.setUint32(252,crc32(h.subarray(0,252)),true);
nor.set(h,0x97000);nor.set(pcm,0x97100);assert.equal(e.web_ud_smp_reload(),pcm.length);
assert.equal(e.web_ud_model_count(),7);assert.equal(e.web_ud_smp_length(1),0);
e.web_ud_init();
assert.equal(e.web_ud_set(0,0,2,23),0);assert.equal(e.web_ud_get(0,0,2),23);
assert.equal(e.web_ud_set(0,0,3,4),1);assert.equal(e.web_ud_set(0,0,52,100),1);
assert.equal(e.web_ud_set(0,0,48,100),1);
assert.equal(e.web_ud_set(0,0,16,100),1);
assert.equal(e.web_ud_hit_pad(0,127),1);
let energy=0;for(let i=0;i<60;i++){e.web_ud_render(512);for(const x of new Float32Array(e.memory.buffer,e.web_out_l(),512))energy+=Math.abs(x);}
assert.ok(energy>1);
e.web_ud_panic();e.web_ud_kit_save();const record=new Uint8Array(e.memory.buffer,e.web_ud_kit_buffer(),e.web_ud_kit_size()).slice();
assert.equal(new TextDecoder().decode(record.slice(0,4)),'UDK7');
assert.equal(e.web_ud_kit_load(record.length),0);assert.equal(e.web_ud_get(0,0,2),23);
e.web_ud_kit_save();assert.deepEqual(new Uint8Array(e.memory.buffer,e.web_ud_kit_buffer(),record.length),record);
assert.equal(e.web_ud_set(0,0,3,1),0);assert.equal(e.web_ud_hit_pad(0,127),0);
nor[0x97100]^=1;assert.equal(e.web_ud_smp_reload(),0);assert.equal(e.web_ud_set(0,0,3,0),0);assert.equal(e.web_ud_hit_pad(0,127),0);
console.log('PASS: validated flash PCM, sample engine, empty/corrupt slots silent, disabled EDIT/LFO/V>S, UDK7 roundtrip');
