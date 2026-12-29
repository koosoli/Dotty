'use strict';
const {isChat}=require('./policy.cjs');
function eligible({origin,mainFrame,selected,audioOnly,os,until,now}){
  return isChat(origin)&&mainFrame===true&&selected===true&&audioOnly===true&&
    ['granted','not-determined','unknown'].includes(os)&&until>now;
}
module.exports={eligible};
