'use strict';
const fs = require('node:fs');
const path = require('node:path');
let cached,moduleCache;
function transientCore(){
  moduleCache??=new WebAssembly.Module(fs.readFileSync(path.join(__dirname,'dotty-core.wasm')));
  const instance=new WebAssembly.Instance(moduleCache,{});
  instance.exports.__wasm_call_ctors?.();
  return instance.exports;
}
function loadCore(){return cached??=transientCore();}
// A temporary instance for input bytes: its linear memory does not permanently
// grow the resident core when a large image is selected.
module.exports={loadCore,transientCore};
