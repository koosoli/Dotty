'use strict';
const fs = require('node:fs');
const path = require('node:path');
function loadCore() {
  const instance = new WebAssembly.Instance(new WebAssembly.Module(fs.readFileSync(path.join(__dirname, 'dotty-core.wasm'))), {});
  instance.exports.__wasm_call_ctors?.();
  return instance.exports;
}
module.exports = { loadCore };
