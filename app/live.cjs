'use strict';
const fs = require('node:fs');
const path = require('node:path');
const routes = ['unselected','closed','other','exact'];
const reasons = ['choose-dot','sleeping','route-mismatch','loading','call','busy','draft','ready','waiting-for-editor'];
const location = root => path.join(root,'dotty-live-v1.json');

function classify({selected,open,exact,loading,call,busy,draft,ready}) {
  if (!selected) return {route:'unselected',reason:'choose-dot'};
  if (!open) return {route:'closed',reason:'sleeping'};
  if (!exact) return {route:'other',reason:'route-mismatch'};
  const reason = loading ? 'loading' : call ? 'call' : busy ? 'busy' :
    draft ? 'draft' : ready ? 'ready' : 'waiting-for-editor';
  return {route:'exact',reason};
}

function read(root) {
  let fd;
  try {
    fd = fs.openSync(location(root),'r');
    const buf = Buffer.alloc(512);
    const count = fs.readSync(fd,buf);
    if (count === buf.length) return 'unavailable';
    const {route,reason,time} = JSON.parse(buf.toString('utf8',0,count));
    const age = Date.now()-time;
    if (Number.isSafeInteger(time) && age>=0 && age<12000 &&
        routes.includes(route) && reasons.includes(reason)) return {route,reason};
  } catch {} finally { if(fd!==undefined) fs.closeSync(fd); }
  return 'unavailable';
}

function start(root,status) {
  const file = location(root);
  function update() {
    try {
      const record = {...classify(status()),time:Date.now()};
      fs.writeFileSync(file+'.tmp',JSON.stringify(record),{flag:'wx',mode:0o600});
      fs.renameSync(file+'.tmp',file);
    } catch { /* Diagnostics must never stop the app. A missed heartbeat expires. */ }
  }
  update();
  const timer = setInterval(update,4000);
  timer.unref();
  return () => {
    clearInterval(timer);
    try { fs.unlinkSync(file); } catch {}
  };
}
module.exports = { classify, read, start };
