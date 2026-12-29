'use strict';
const {test}=require('node:test');
const assert=require('node:assert/strict');
const {prepareCodingRequest}=require('../coding-request.cjs');
test('local coding is proposal only without requesting agent tools',()=>{
 const prompt=prepareCodingRequest('Fix one file','coding');
 assert.match(prompt,/Do not start Work\/Codex or use tools/);
 assert.match(prompt,/dotty-patch/);
 assert.match(prompt,/user reviews and applies/);
 assert.doesNotMatch(prompt,/Folder:/);
});
test('Work is a distinct explicit choice and folder disclosure is optional',()=>{
 assert.equal(prepareCodingRequest('Build','coding-work'),'Task: Build');
 assert.match(prepareCodingRequest('Fix','coding','C:/Project'),/^Folder: C:\/Project/);
 assert.throws(()=>prepareCodingRequest('Fix','unknown'));
});
