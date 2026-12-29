from pathlib import Path
import argparse,shutil,hashlib,json
parser=argparse.ArgumentParser();parser.add_argument('base',type=Path);parser.add_argument('out',type=Path);a=parser.parse_args();here=Path(__file__).parent
assert not a.out.exists();a.out.mkdir()
for f in a.base.iterdir():
 if f.is_file() and (f.suffix in ('.h','.hpp','.cpp','.c') or f.name in ('runtime-core.dll','runtime-core.lib','preview-state.json','verified-runtime.json')):shutil.copyfile(f,a.out/f.name)
assets=a.out/'preview-ui-assets';shutil.copytree(a.base/'ui-assets',assets)
H=lambda f:hashlib.sha256(f.read_bytes()).hexdigest()
assert H(assets/'avatar.js')==H(a.base/'ui-assets/avatar.js')
f=a.out/'local-preview-port.hpp';s=f.read_text(encoding='utf-8-sig');s=s.replace('#include <wrl.h>','#include <wrl.h>\n#include <wincrypt.h>');old='#endif\n // Fixed source-only geometry contract';assert s.count(old)==1;s=s.replace(old,(here/'native-hidden-idle-source-port.inc').read_text(encoding='utf-8-sig')+'\n'+old);f.write_text(s,encoding='utf-8',newline='\n')
f=a.out/'preview-local-port-fixture.cpp';s=f.read_text(encoding='utf-8-sig');old=' auto chat=launch::logicalPanel(L"chat",135);';assert s.count(old)==1
extra=''' // Test-only actual hidden native source raster renewal. No desktop capture,
 // keyboard/pointer, account, network or visible DevTools UI. Stop on failure.
 auto safe=[&]{return !IsWindowVisible(h)&&GetFocus()!=h&&GetForegroundWindow()!=h&&!IsChild(h,GetForegroundWindow());};assert(safe());assert(p->prearm()&&safe());
 auto boolCall=[&](auto invoke){auto result=std::make_shared<std::optional<bool>>();if(!invoke([result](bool v){*result=v;}))return false;return wait([&]{return result->has_value();},4000)&&result->value()&&safe();};
 if(!boolCall([&](auto cb){return p->fixtureIdleBackground(cb);})){std::cerr<<"STOP hidden native CDP background unavailable\\n";return 70;}
 const auto captureDir=root/(L"idle-capture-"+std::filesystem::path(argv[1]).filename().wstring());assert(!std::filesystem::exists(captureDir));std::filesystem::create_directory(captureDir);
 auto browserVersion=p->fixtureIdleBrowserVersion();if(!browserVersion){std::cerr<<"STOP exact local renderer version unavailable\\n";return 80;}{std::ofstream f(captureDir/L"webview-version.txt",std::ios::binary);assert(f);f<<std::string(browserVersion->begin(),browserVersion->end());assert(f.good());}
 state.Insert(L"connected",JsonValue::CreateBooleanValue(true));state.Insert(L"ready",JsonValue::CreateBooleanValue(true));state.Insert(L"state",JsonValue::CreateNumberValue(2));state.Insert(L"pose",JsonValue::CreateNumberValue(4));state.Insert(L"busy",JsonValue::CreateBooleanValue(false));state.Insert(L"calling",JsonValue::CreateBooleanValue(false));state.Insert(L"unread",JsonValue::CreateNumberValue(0));state.Insert(L"newReplyPending",JsonValue::CreateBooleanValue(false));state.Insert(L"replyImageAvailable",JsonValue::CreateBooleanValue(false));state.Insert(L"replySequence",JsonValue::CreateNumberValue(1));state.Insert(L"replyRevision",JsonValue::CreateNumberValue(2));state.Insert(L"hop",JsonValue::CreateNullValue());state.Insert(L"activityMode",JsonValue::CreateStringValue(L"idle"));
 for(bool dark:{false,true})for(unsigned dpi:{96u,144u}){
  if(!boolCall([&](auto cb){return p->fixtureIdleMetrics(dpi,cb);})){std::cerr<<"STOP hidden native CDP metrics unavailable\\n";return 71;}
  state.Insert(L"systemDark",JsonValue::CreateBooleanValue(dark));prefs.Insert(L"animations",JsonValue::CreateBooleanValue(false));assert(p->publish(state));auto start=GetTickCount64();assert(wait([&]{return GetTickCount64()>=start+200;},1000));prefs.Insert(L"animations",JsonValue::CreateBooleanValue(true));assert(p->publish(state));start=GetTickCount64();assert(wait([&]{return GetTickCount64()>=start+250;},1000));
  for(unsigned ms:{0u,350u,700u,1050u,1400u,1750u,2100u,2450u}){
   if(!boolCall([&](auto cb){return p->fixtureIdleFreeze(ms,dark,dpi,cb);})){std::cerr<<"STOP current source idle phase proof unavailable\\n";return 72;}
   if(!wait([&]{return boolCall([&](auto cb){return p->fixtureIdleProof(ms,dark,dpi,cb);});},4000)){std::cerr<<"STOP paused source proof unavailable\\n";return 75;}
   auto n=L"idle-bunny-"+std::to_wstring(ms)+L"-"+std::to_wstring(dpi)+L"-135-lilac-"+(dark?L"dark":L"light");
   for(unsigned mode:{1u,2u}){
    if(!boolCall([&](auto cb){return p->fixtureIdleLayer(mode,cb);})){std::cerr<<"STOP source layer CSSOM visibility unavailable\\n";return 77;}if(!boolCall([&](auto cb){return p->fixtureIdleProof(ms,dark,dpi,cb);})){std::cerr<<"STOP source layer paused phase proof unavailable\\n";return 83;}
    auto layer=std::make_shared<std::optional<std::optional<LocalPreviewPort::IdlePng>>>();
    if(!p->fixtureIdlePng([layer](auto v){layer->emplace(std::move(v));})||!wait([&]{return layer->has_value();},4000)||!layer->value()||!safe()){std::cerr<<"STOP hidden source layer unavailable\\n";return 78;}
    if(!boolCall([&](auto cb){return p->fixtureIdleProof(ms,dark,dpi,cb);})||!boolCall([&](auto cb){return p->fixtureIdleLayer(0,cb);})){std::cerr<<"STOP source layer clear failed\\n";return 79;}
    auto const& bytes=layer->value().value();std::ofstream f(captureDir/(n+(mode==1?L"-hud.png":L"-scene.png")),std::ios::binary);assert(f);f.write(reinterpret_cast<char const*>(bytes.data()),bytes.size());assert(f.good());
   }
   auto pngState=std::make_shared<std::optional<std::optional<LocalPreviewPort::IdlePng>>>();if(!p->fixtureIdlePng([pngState](auto v){pngState->emplace(std::move(v));})||!wait([&]{return pngState->has_value();},4000)||!pngState->value()||!safe()){std::cerr<<"STOP hidden native source PNG unavailable; no visibility fallback\\n";return 73;}
   auto maskState=std::make_shared<std::optional<std::optional<std::vector<uint8_t>>>>();if(!p->fixtureIdleDomMask(dpi,[maskState](auto v){maskState->emplace(std::move(v));})||!wait([&]{return maskState->has_value();},4000)||!maskState->value()||!safe()){std::cerr<<"STOP hidden source semantic mask unavailable\\n";return 74;}
   if(!boolCall([&](auto cb){return p->fixtureIdleProof(ms,dark,dpi,cb);})){std::cerr<<"STOP source phase changed during capture\\n";return 76;}
   const auto& png=pngState->value();const auto& mask=maskState->value();
   {std::ofstream f(captureDir/(n+L"-full.png"),std::ios::binary);assert(f);f.write(reinterpret_cast<char const*>(png->data()),png->size());assert(f.good());}{std::ofstream f(captureDir/(n+L".dom-mask"),std::ios::binary);assert(f);f.write(reinterpret_cast<char const*>(mask->data()),mask->size());assert(f.good());}
  }
 }
 std::cout<<"PASS actual hidden native current source 32 independent source scene/HUD and full local renderer frames and semantic masks; comparison to old native oracle still required. No visible/focus/account.\\n";p->show(false);assert(safe());p->close();DestroyWindow(h);return 0;
'''
if (a.base/'settings-panel-capabilities.hpp').exists():
 extra=extra.replace('state.Insert(L\"connected\",JsonValue::CreateBooleanValue(true))','state.Insert(L\"nativeSettingsCapabilities\",dotty_settings_capability::state());state.Insert(L\"connected\",JsonValue::CreateBooleanValue(true))')
# Use short dedicated synthetic profile paths. Windows nested WebView2
# directories under a long scratch path may exceed MAX_PATH before creation.
old_init='assert(wait([&]{p->poll();return completed;}));if(!ready){std::cerr<<"Native local actual controller did not initialize\\n";return 3;}'
assert s.count(old_init)==1
s=s.replace(old_init,'auto begin=GetTickCount64();std::wstring lastStage;auto progressed=[&]{p->poll();std::wstring stage=p->stage();if(stage!=lastStage){lastStage=stage;std::wcout<<L"INIT stage="<<lastStage<<L" elapsed_ms="<<(GetTickCount64()-begin)<<L"\\n";}return completed;};if(!wait(progressed,60000)||!ready){std::wcerr<<L"STOP hidden local initialization stage="<<p->stage()<<L" elapsed_ms="<<(GetTickCount64()-begin)<<L"\\n";p->close();DestroyWindow(h);blood_thread_leave();return 81;}')
old_path='auto root=std::filesystem::path(argv[0]).parent_path();if(root.empty())root=std::filesystem::current_path();auto assets=root/L"preview-ui-assets";'
assert s.count(old_path)==1
s=s.replace(old_path,old_path+'auto udf=std::filesystem::path(argv[1]);if(udf.parent_path()!=root||!udf.filename().wstring().starts_with(L"synthetic-idle-")||udf.wstring().size()>150||root.wstring().size()>110)return 82;')
s=s.replace(old,extra+'\n'+old);f.write_text(s,encoding='utf-8',newline='\n')
local_source_names=['local-preview-port.hpp','local-panel.cpp','composition-surface.hpp','local-ui-script.h','webview_permission.cpp','settings-panel-capabilities.hpp']
base_local={name:H(a.base/name) for name in local_source_names if (a.base/name).is_file()}
provenance={'schema':'dotty-isolated-current-source-fixture-v1','route_enabled':False,'base_local_source':base_local,'files':{f.relative_to(a.out).as_posix():H(f) for f in a.out.iterdir() if f.is_file()}}
(a.out/'fixture-source-provenance.json').write_text(json.dumps(provenance,indent=2)+'\n')
print('source-only hidden native source oracle candidate',a.out)