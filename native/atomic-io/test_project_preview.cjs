'use strict';
// Synthetic fixture values only. This loads trusted pure transform code, not
// submitted project source; no eval, import, compilation or execution of it.
const assert=require('node:assert/strict');
const fs=require('node:fs');
const {preview}=require('./project-preview-reference.cjs');
const input=JSON.parse(fs.readFileSync(0,'utf8'));
const reference=preview(input.text,input.relative,input.spec);
assert.equal(reference.diff,input.expectedDiff);
assert.equal(reference.next,input.expectedNext);
// A different native preview or substituted replacement is never authoritative.
assert.notEqual(reference.diff,reference.diff+'tamper');
assert.notEqual(reference.next,reference.next+'tamper');
assert.throws(()=>preview(input.text+'\n'+input.spec.before,input.relative,input.spec));
process.stdout.write(JSON.stringify(reference));
