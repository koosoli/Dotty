'use strict';
const DOT_HOME = 'https://chatgpt.com/dots';
const signInHosts = new Set(['chatgpt.com','auth.openai.com','auth0.openai.com','accounts.google.com','login.microsoftonline.com','appleid.apple.com']);
function asHttps(value) {
  try { const u = new URL(value); return u.protocol === 'https:' && !u.username && !u.password && (!u.port || u.port === '443') ? u : null; }
  catch { return null; }
}
function isChat(value) { const u=asHttps(value); return !!u && u.hostname === 'chatgpt.com'; }
function isDot(value) { const u=asHttps(value); return !!u && u.hostname === 'chatgpt.com' && (u.pathname === '/dots' || u.pathname.startsWith('/dots/')); }
function isAllowed(value) { const u=asHttps(value); return !!u && signInHosts.has(u.hostname); }
function savedDot(value) { if (!isDot(value)) return DOT_HOME; const u = new URL(value); u.hash=''; for(const key of [...u.searchParams.keys()]) if(key!=='id') u.searchParams.delete(key); return u.href; }
function mayAskPermission(permission, requestedURL, mediaTypes=[]) {
  if (!isChat(requestedURL)) return false;
  if (permission === 'media') return mediaTypes.length > 0 && mediaTypes.every(x => x==='audio');
  return permission === 'notifications';
}
module.exports={DOT_HOME,asHttps,isChat,isDot,isAllowed,savedDot,mayAskPermission};
