// SPDX-License-Identifier: GPL-3.0-only
class Unified extends AudioWorkletProcessor {
 constructor(){super();this.ex=null;this.port.onmessage=async({data:m})=>{
  try{
   if(m.type==="init"){const {instance}=await WebAssembly.instantiate(m.wasm,{});this.ex=instance.exports;this.ex._initialize();this.ex.web_ud_init();this.port.postMessage({type:"ready"});}
   else if(this.ex){if(m.type==="set"){const rc=this.ex.web_ud_set(...m.args);if(rc)this.port.postMessage({type:"error",message:"Invalid parameter"});}
   else if(m.type==="get"){const values=m.fields.map(f=>this.ex.web_ud_get(m.pad,m.layer,f));this.port.postMessage({type:"patch",pad:m.pad,layer:m.layer,token:m.token,fields:m.fields,values});}
   else if(m.type==="hit")this.ex.web_ud_hit(m.note,m.vel);
   else if(m.type==="panic")this.ex.web_ud_panic();}
  }catch(e){this.port.postMessage({type:"error",message:String(e)});}
 };}
 process(_,outputs){const out=outputs[0];if(!this.ex)return true;
 const n=out[0].length;this.ex.web_ud_render(n);
 out[0].set(new Float32Array(this.ex.memory.buffer,this.ex.web_out_l(),n));
 out[1].set(new Float32Array(this.ex.memory.buffer,this.ex.web_out_r(),n));return true;}
}
registerProcessor("unified-drums",Unified);
