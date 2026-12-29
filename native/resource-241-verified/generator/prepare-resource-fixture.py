from pathlib import Path
import hashlib,json,shutil,sys
base,out,binding=map(Path,sys.argv[1:]);here=Path(__file__).parent
assert not out.exists() and out.name.startswith('agent-own241-') and len(str(out))<=110
b=json.loads(binding.read_text());H=lambda x:hashlib.sha256(x.read_bytes()).hexdigest()
assert b['route_enabled'] is False and H(base/'preview-main.cpp')==b['verified_241_main_sha256'] and H(base/'runtime-core.dll')==b['runtime_dll_sha256']
for n,h in b['local_source_sha256'].items():assert H(base/n)==h
out.mkdir()
for f in base.iterdir():
 if f.is_file() and (f.suffix in ('.h','.hpp','.cpp','.c') or f.name in ('runtime-core.dll','runtime-core.lib','preview-state.json','verified-runtime.json')):shutil.copyfile(f,out/f.name)
shutil.copytree(base/'ui-assets',out/'preview-ui-assets')
assert {f.relative_to(out/'preview-ui-assets').as_posix():H(f) for f in (out/'preview-ui-assets').rglob('*') if f.is_file()}==b['exact_source']
shutil.copyfile(here.parent/'agent-idle239-owner-lease'/'owner-lease.hpp',out/'owner-lease.hpp')
f=out/'local-preview-port.hpp';s=f.read_text(encoding='utf-8-sig');needle='#endif\n // Fixed source-only geometry contract';assert s.count(needle)==1;s=s.replace(needle,(here/'local-retirement-fixture.inc').read_text(encoding='utf-8-sig')+'\n'+needle);f.write_text(s,encoding='utf-8',newline='\n')
f=out/'preview-local-port-fixture.cpp';s=f.read_text(encoding='utf-8-sig');s=s.replace('#define DOTTY_PREVIEW_FIXTURE 1','#define DOTTY_PREVIEW_FIXTURE 1\n#define DOTTY_OWNER_LEASE_SYNTHETIC_FIXTURE 1');s=s.replace('using namespace dotty_preview;', 'using namespace dotty_preview;\n'+(here/'retirement-fixture-header.inc').read_text(encoding='utf-8-sig'))
old=' auto chat=launch::logicalPanel(L"chat",135);';assert s.count(old)==1;s=s.replace(old,(here/'retirement-fixture-body.inc').read_text(encoding='utf-8-sig')+'\n'+old)
old_path='auto root=std::filesystem::path(argv[0]).parent_path();if(root.empty())root=std::filesystem::current_path();auto assets=root/L"preview-ui-assets";';assert s.count(old_path)==1;s=s.replace(old_path,old_path+'auto udf=std::filesystem::path(argv[1]);if(udf.parent_path()!=root||!udf.filename().wstring().starts_with(L"synthetic-own-")||udf.wstring().size()>150||root.wstring().size()>110)return 80;')
# Preserve exact current local initialization and bounded failure. Use actual
# synthetic local controller only, close it on timeout; no fallback visibility.
old_init='assert(wait([&]{p->poll();return completed;}));if(!ready){std::cerr<<"Native local actual controller did not initialize\\n";return 3;}';assert s.count(old_init)==1;s=s.replace(old_init,'if(!wait([&]{p->poll();return completed;},60000)||!ready){std::wcerr<<L"STOP hidden local initialization stage="<<p->stage()<<L"\\n";p->close();DestroyWindow(h);blood_thread_leave();return 81;}')
s=s.replace('auto collapsedPlan=plan(L"none",21);','state.Insert(L"nativeSettingsCapabilities",dotty_settings_capability::state());state.Insert(L"connected",JsonValue::CreateBooleanValue(true));state.Insert(L"ready",JsonValue::CreateBooleanValue(true));state.Insert(L"state",JsonValue::CreateNumberValue(2));state.Insert(L"pose",JsonValue::CreateNumberValue(4));state.Insert(L"busy",JsonValue::CreateBooleanValue(false));state.Insert(L"calling",JsonValue::CreateBooleanValue(false));state.Insert(L"unread",JsonValue::CreateNumberValue(0));state.Insert(L"newReplyPending",JsonValue::CreateBooleanValue(false));state.Insert(L"hop",JsonValue::CreateNullValue());state.Insert(L"activityMode",JsonValue::CreateStringValue(L"idle"));assert(p->publish(state));auto collapsedPlan=plan(L"none",21);')
f.write_text(s,encoding='utf-8',newline='\n')
m={'schema':'dotty-hidden-owner-resource-fixture-v1','route_enabled':False,'source_binding_sha256':H(binding),'base_local_source':b['local_source_sha256'],'files':{x.relative_to(out).as_posix():H(x) for x in out.rglob('*') if x.is_file()}}
(out/'fixture-resource-provenance.json').write_text(json.dumps(m,indent=2)+'\n');print('Prepared source-only actual hidden local resource fixture',out)
