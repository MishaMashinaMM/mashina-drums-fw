// SPDX-License-Identifier: GPL-3.0-only
class Unified extends AudioWorkletProcessor {
 constructor(){super();this.ex=null;this.port.onmessage=async({data:m})=>{
  try{
   if(m.type==="init"){const {instance}=await WebAssembly.instantiate(m.wasm,{});this.ex=instance.exports;this.ex._initialize();this.ex.web_ud_init();this.port.postMessage({type:"ready"});}
   else if(this.ex){if(m.type==="set"){const rc=this.ex.web_ud_set(...m.args);if(rc)this.port.postMessage({type:"error",message:"Invalid parameter"});}
   else if(m.type==="get"){const values=m.fields.map(f=>this.ex.web_ud_get(m.pad,m.layer,f));this.port.postMessage({type:"patch",pad:m.pad,layer:m.layer,token:m.token,fields:m.fields,values});}
   else if(m.type==="save-kit"){this.ex.web_ud_kit_save();const bytes=new Uint8Array(this.ex.memory.buffer,this.ex.web_ud_kit_buffer(),this.ex.web_ud_kit_size()).slice();this.port.postMessage({type:"kit-saved",bytes});}
   else if(m.type==="load-kit"){
    if(m.bytes.length!==this.ex.web_ud_kit_size())throw Error("Wrong kit length");
    new Uint8Array(this.ex.memory.buffer,this.ex.web_ud_kit_buffer(),m.bytes.length).set(m.bytes);
    const rc=this.ex.web_ud_kit_load(m.bytes.length);if(rc)throw Error("Kit rejected (code "+rc+"); current kit unchanged");
    const pads=Array.from({length:16},(_,p)=>({note:this.ex.web_ud_get(p,0,0),enabled:this.ex.web_ud_get(p,0,11)!==0,layers:[0,1].map(j=>Object.fromEntries(["enabled","model","kind","level","pan","pitch","delay","curve","vmin","vmax"].map((k,i)=>[k,i===0?!!this.ex.web_ud_get(p,j,i+1):this.ex.web_ud_get(p,j,i+1)])))}));
    this.port.postMessage({type:"kit-loaded",pads});
   }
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
