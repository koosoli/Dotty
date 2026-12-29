'use strict';
// Exact reference from the original live.cjs, separated only for parity/fallback.
function classify({selected,open,exact,loading,call,busy,draft,ready}) {
  if (!selected) return {route:'unselected',reason:'choose-dot'};
  if (!open) return {route:'closed',reason:'sleeping'};
  if (!exact) return {route:'other',reason:'route-mismatch'};
  const reason = loading ? 'loading' : call ? 'call' : busy ? 'busy' :
    draft ? 'draft' : ready ? 'ready' : 'waiting-for-editor';
  return {route:'exact',reason};
}
module.exports={classify};
