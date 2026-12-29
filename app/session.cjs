'use strict';
const reference=require('./session-reference.cjs');
const labels=['offline','ready','draft','active'];
let native;
function assess(status,sameRoute,previouslyConnected=false){
  if(native===undefined){try{const e=require('./core.cjs').loadCore();native=typeof e.dotty_session_assess==='function'?e.dotty_session_assess:null;}catch{native=null;}}
  if(!native)return reference.assess(status,sameRoute,previouslyConnected);
  // Preserve the original short-circuit read order and JavaScript truthiness.
  const route=!!sameRoute, connected=route&&status?.connected===true;
  const active=connected&&!!(status.callActive||status.busy);
  const draft=connected&&!active&&!!(status.draftPresent||status.attachmentsPresent);
  const ready=connected&&!active&&!draft&&status.ready===true;
  const flags=Number(route)|Number(connected)<<1|Number(active)<<2|Number(!!previouslyConnected)<<3|Number(draft)<<4|Number(ready)<<5;
  // Pure classification only. Native must not grant 'ready' when JS's
  // authoritative route/status/active/draft/ready checks did not establish it.
  try{
    const code=native(flags), label=labels[code];
    if(label&&(code===1)===ready)return label;
  }catch{}
  return reference.assess(status,sameRoute,previouslyConnected);
}
module.exports={separateProfile:reference.separateProfile,assess};
