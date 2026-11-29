/* SPDX-License-Identifier: GPL-3.0-only */
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
const wasm=readFileSync('build/emu/felucca.wasm');
const nor=e=>new Uint8Array(e.memory.buffer,e.web_nor(),e.web_nor_size());
async function boot(flash,fail=-1){
 const {instance}=await WebAssembly.instantiate(wasm,{}),e=instance.exports;
 e._initialize();e.web_nor_erase();
 if(flash)nor(e).set(flash);
 e.web_ud_flash_fail_after(fail);e.web_boot();return e;
}
const blank=new Uint8Array(0x100000).fill(255);
const legacy=blank.slice();
// Representative occupied legacy sectors, including stock/old settings,
// OTA, reserved areas and current-kit storage, outside the new owner.
for(const a of [0x97000,0x9f000,0xa0000,0xa1000,0xcb000,0xcc000,0xd5000,0xd6000,0xd7000,0xd8000,0xd9000,0xda000,0xdb000,0xdc000,0xe0000,0xe5000,0xe7000,0xfc000,0xfd000,0xfe000])legacy[a+333]=0x42;
const fresh=await boot(legacy);
assert.equal(fresh.web_ud_layout_ready(),1);
for(const a of [0xa0000,0xa1000,0xcb000,0xd8000,0xd9000])assert.ok(nor(fresh).slice(a,a+4096).every(v=>v===255));
for(const [lo,hi] of [[0,0xa0000],[0xcc000,0xd6000],[0xda000,0x100000]])assert.deepEqual(nor(fresh).slice(lo,hi),legacy.slice(lo,hi));
assert.equal(new TextDecoder().decode(nor(fresh).slice(0xd6000,0xd6004)),'UDM1');
assert.equal(new TextDecoder().decode(nor(fresh).slice(0xd7000,0xd7004)),'UDM1');
console.log('PASS: clean transition formats only exact owned sectors; settings/BLE bytes, current kit, reserve, loader and OTA untouched');
// Legacy write paths must be blocked even after initialization.
const pre=nor(fresh).slice();
for(const a of [0x97000,0xa0000,0xc0000,0xcc000,0xd6000,0xd8000,0xdc000,0xe5000,0xfe000])assert.notEqual(fresh.web_ud_legacy_write(a),0);
assert.notEqual(fresh.web_ud_legacy_mprs(),0);assert.notEqual(fresh.web_ud_legacy_lib(),0);
assert.deepEqual(nor(fresh),pre);
console.log('PASS: legacy storage cannot overwrite new layout or reserved sectors');
// Store a complete kit; subsequent boot preserves every byte.
fresh.web_ud_device_set(0,0,12,71);fresh.web_ud_device_kit_save();
const entry=new Uint8Array(fresh.memory.buffer,fresh.web_ud_library_entry(),1184);
entry.fill(0);entry[0]=1;entry.set(new TextEncoder().encode('KEEP'),4);
entry.set(new Uint8Array(fresh.memory.buffer,fresh.web_ud_kit_buffer(),fresh.web_ud_kit_size()),20);
assert.equal(fresh.web_ud_library_write(0,0),0);
const saved=nor(fresh).slice(),updated=await boot(saved);
assert.equal(updated.web_ud_layout_ready(),1);assert.deepEqual(nor(updated),saved);
assert.equal(updated.web_ud_library_recall(0),0);assert.equal(updated.web_ud_device_get(0,0,12),71);
// Either marker alone suffices. Losing both markers can adopt a verified
// compatible layout without erasing any committed kit data.
const one=saved.slice();one[0xd6000]^=1;
const fallback=await boot(one);
assert.equal(fallback.web_ud_layout_ready(),1);assert.deepEqual(nor(fallback),one);
const both=saved.slice();both.fill(255,0xd6000,0xd8000);
const adopt=await boot(both);
assert.equal(adopt.web_ud_layout_ready(),1);
assert.deepEqual(nor(adopt).slice(0xa0000,0xcc000),saved.slice(0xa0000,0xcc000));
assert.equal(adopt.web_ud_library_recall(0),0);assert.equal(adopt.web_ud_device_get(0,0,12),71);
const mixed=both.slice();mixed[0xa2000+1024]=0x55;
const blocked=await boot(mixed);assert.equal(blocked.web_ud_layout_ready(),0);
assert.deepEqual(nor(blocked),mixed);
console.log('PASS: same-layout update, one-marker fallback, prototype adoption and mixed foreign data fail-closed');
// Interrupt each erase/commit in a legacy initialization. Restart from
// the actual partial NOR image; no current kit/settings/reserve erase.
for(let n=0;n<10;n++){
 const interrupted=await boot(legacy,n);
 const image=nor(interrupted).slice();
 const recovered=await boot(image);
 assert.equal(recovered.web_ud_layout_ready(),1,'reboot after '+n);
 assert.deepEqual(nor(recovered).slice(0xda000),legacy.slice(0xda000));
 assert.deepEqual(nor(recovered).slice(0xcc000,0xd6000),legacy.slice(0xcc000,0xd6000));
 assert.equal(recovered.web_ud_library_read(0),3);
}
console.log('PASS: interrupted initialization resumes safely at all ten injected write boundaries');
