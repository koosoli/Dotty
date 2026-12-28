'use strict';
(function(root){function targetForClick(panel,newReply,hasReply){if(panel==='peek')return 'reply';if(panel==='chat'||panel==='reply')return 'none';if(newReply&&hasReply)return 'reply';return 'chat';}const api={targetForClick};if(typeof module!=='undefined'&&module.exports)module.exports=api;else root.DottyNavigation=api;})(typeof window!=='undefined'?window:globalThis);
