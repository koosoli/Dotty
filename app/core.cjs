'use strict';
const fs = require('node:fs');
const path = require('node:path');
let cached;
function loadCore() {
  if(cached)return cached;
  const instance = new WebAssembly.Instance(new WebAssembly.Module(fs.readFileSync(path.join(__dirname, 'dotty-core.wasm'))), {});
  instance.exports.__wasm_call_ctors?.();
  return cached=instance.exports;
}
module.exports = { loadCore };
