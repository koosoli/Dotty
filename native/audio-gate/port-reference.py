from pathlib import Path
root=Path(__file__).parent
ref=(root/'audio-session-reference.cjs').read_text(encoding='utf-8')
s=ref
def sub(old,new):
 global s
 assert s.count(old)==1,old
 s=s.replace(old,new)
sub("const {encode,waveValid,renderFrame}=require('./render-worker.cjs');","const {encode,waveValid,renderFrame}=require('./render-worker.cjs');\nconst {createGate}=require('./audio-gate.cjs');")
sub("let generation=0,active=null,consumedEpoch=-1,consumedSeq=-1,lastGesture=-1;","const gate=createGate();let active=null;")
sub("function same(session){return active===session&&session.generation===generation&&!session.control.signal.aborted&&fresh(context(),session);}","function same(session){return active===session&&gate.current(session.generation,Boolean(fresh(context(),session)),!session.control.signal.aborted);}")
sub("generation++;\n    const old=active;","gate.next();\n    const old=active;")
start=s.index('  function validate(s,req){')
end=s.index('  async function waitDrain(old)',start)
s=s[:start]+'''  function admit(s,req){
    if(!validState(s)||!req||!['auto','manual'].includes(req.mode)||req.routeEpoch!==s.routeEpoch||
      req.replySequence!==s.replySequence||req.replyId!==s.replyId)return 'stale';
    const auto=req.mode==='auto'&&s.autoReadAloud===true&&s.autoPending===true&&Number.isFinite(s.readyAt)&&s.readyAt<=clock();
    const manual=req.mode==='manual'&&int(req.gesture)&&req.gesture===s.gesture;
    return gate.admit(s.routeEpoch,s.replySequence,manual?req.gesture:0,req.mode==='auto'?0:1,1|(auto?2:0)|(manual?4:0));
  }
'''+s[end:]
sub("const s={...context()},invalid=validate(s,req);\n    if(invalid)return result(invalid);\n    mark(s,req); // consume even on failure; never let polling replay","const s={...context()},invalid=admit(s,req);\n    if(invalid)return result(invalid); // Blood consumes synchronously even on failure")
sub("const epoch=++generation;","const epoch=gate.next();if(!epoch)return result('blocked');")
sub("if(epoch!==generation||!fresh(context(),{...s,mode:req.mode}))return result('stale');","if(!gate.activate(epoch,Boolean(fresh(context(),{...s,mode:req.mode}))))return result('stale');")
sub("let rendered;\n      try{rendered=await render(frame,{signal,timeout:renderTimeout});}finally{frame.fill(0);}","let rendered;\n      try{\n        if(!gate.advance(epoch,2,Boolean(fresh(context(),session)),!signal.aborted)){outcome=session.reason||'stale';return result(outcome);}\n        rendered=await render(frame,{signal,timeout:renderTimeout});\n      }finally{frame.fill(0);}")
sub("const status=await sink.play({sessionId:epoch","if(!gate.advance(epoch,3,Boolean(fresh(context(),session)),!signal.aborted)){outcome=session.reason||'stale';return result(outcome);}\n      const status=await sink.play({sessionId:epoch")
sub("if(active===session)active=null;\n      finish(result(outcome));","gate.finish(epoch);\n      if(active===session)active=null;\n      finish(result(outcome));")
(root/'audio-session-blood.cjs').write_text(s,encoding='utf-8',newline='\n')
