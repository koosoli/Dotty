import pathlib,difflib,sys,hashlib
p=pathlib.Path(__file__).parent
b=pathlib.Path(sys.argv[1]) if len(sys.argv)>1 else p.parent/'agent-preview23-persistence'
def modify(name,changes):
 orig=(b/name).read_text(encoding='utf-8-sig');s=orig
 for old,new in changes:
  assert s.count(old)==1,(name,old,s.count(old));s=s.replace(old,new)
 (p/name).write_text(s,encoding='utf-8',newline='\n')
 (p/(name+'.patch')).write_text(''.join(difflib.unified_diff(orig.splitlines(True),s.splitlines(True),fromfile='a/'+name,tofile='b/'+name)),encoding='utf-8',newline='\n')
modify('adapter.cpp',[
 ('  if(!exact_route(r.current_url,r.expected_id))return {};','  if(!exact_route(r.current_url,r.expected_id))return {};' + '\n' + '  if(r.display_read_authorized&&(r.op!=Op::image_data||r.gesture||r.status.attachments||r.row!=r.status.assistant_id||r.row.empty()))return {};'),
 (' Status status;\n};\nenum class Disposition',' Status status;\n bool display_read_authorized=false; // Host-only current-reply direct PNG display; never rectangle/capture/mutation.\n};\nenum class Disposition'),
 ('case Op::image_rect:case Op::image_data:\n    if(!r.gesture||!r.status.connected||r.row.empty()||r.row!=r.status.image_id||!r.status.latest)return {};','case Op::image_rect:case Op::image_data:\n    if((!r.gesture&&!(r.op==Op::image_data&&r.display_read_authorized))||!r.status.connected||r.row.empty()||r.row!=r.status.image_id||!r.status.latest)return {};'),
])
modify('coordinator.cpp',[
 (' wstring text,label,row,nonce;\n};\nstruct Command',' wstring text,label,row,nonce;\n bool display_read_authorized=false; // Host-owned, not a WebMessage argument or user gesture.\n};\nstruct Command'),
 ('  const auto op=action.op;\n  // Read status','  const auto op=action.op;\n  if(action.display_read_authorized&&(op!=Op::image_data||action.user_gesture||!trusted_status()||transfer_active()||selection_||status_->attachments||action.row!=status_->image_id||action.row!=status_->assistant_id||action.row.empty()||!status_->latest))return {};\n  // Read status'),
 ('req.gesture=action.user_gesture;req.hidden=action.hidden;','req.gesture=action.user_gesture;req.hidden=action.hidden;req.display_read_authorized=action.display_read_authorized;')
])
# Explicit boundary rejection even from direct adapter callers, not just coordinator.
f=p/'adapter.cpp';s=f.read_text();needle='ScriptResult build(Request const& r)';i=s.index(needle);print(s[i:i+250]);print('prepared',p)
