from pathlib import Path
import shutil,subprocess,sys
repo=Path(sys.argv[1]).resolve();out=Path(sys.argv[2]).resolve()
assert out.parent==repo/'dist' and out.name.startswith('native-panel-share-') and not out.exists()
out.mkdir()
baseline=repo/'dist/native-panel-bench-d823c436ad2d42d7a309dbffcaca627a'
original=repo/'dist/native-local-panel-fixture-157fb95a97c546189c5337797f00e819'
# Only whitelisted generated source/fixture assets. Never copy either UDF.
for n in ['scripts.h','local-ui-script.h']: shutil.copy2(original/n,out/n)
shutil.copy2(baseline/'synthetic-state.json',out/'synthetic-state.json')
for n in ['avatar.html','avatar.css','avatar.js','sound-presets.js','navigation.js','film.js','scene.js','protocol.js','fonts/DottyPixels.ttf']:
 p=out/'ui-assets'/n;p.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(baseline/'ui-assets'/n,p)
sources=out/'baseline-source';sources.mkdir()
for name in ['local-panel.cpp','shell.cpp','coordinator.cpp','transport.cpp','adapter.cpp']:
 data=subprocess.check_output(['git','-C',str(repo),'show','4eedf98:native/webview2/'+name])
 (sources/name).write_bytes(data)
s=(baseline/'instrumented.cpp').read_text(encoding='utf-8')
def replace(old,new):
 global s
 assert s.count(old)==1,old
 s=s.replace(old,new)
replace('#include <atomic>','#include <atomic>\n#ifndef DOTTY_LOCAL_PRIVATE\n#define DOTTY_LOCAL_PRIVATE 0\n#endif')
replace('static const wchar_t* html=LR"FIXTURE(', (Path(__file__).resolve().parent/'profile-helpers.inc').read_text(encoding='utf-8')+'\nstatic const wchar_t* html=LR"FIXTURE(')
replace('require(SUCCEEDED(env->CreateCoreWebView2Controller(hwnd,ctlcb.Get())),"controller request failed");', '''ComPtr<ICoreWebView2Environment10> env10;
  require(SUCCEEDED(env.As(&env10))&&env10,"multi-profile environment API unavailable");
  ComPtr<ICoreWebView2ControllerOptions> remote_options;
  require(SUCCEEDED(env10->CreateCoreWebView2ControllerOptions(&remote_options))&&remote_options&&
   SUCCEEDED(remote_options->put_ProfileName(L"DottyFixtureRemote"))&&SUCCEEDED(remote_options->put_IsInPrivateModeEnabled(FALSE)),"remote profile options");
  require(SUCCEEDED(env10->CreateCoreWebView2ControllerWithOptions(hwnd,remote_options.Get(),ctlcb.Get())),"controller profile request failed");''')
replace('  // Exact local avatar assets in a SEPARATE hidden WebView2 environment/profile.', '  // Exact local avatar assets in a SEPARATE named profile within the same hidden environment.')
replace('  auto local_profile=folder.parent_path()/(folder.filename().wstring()+L"-ui");\n  require(!std::filesystem::exists(local_profile),"fresh local UI fixture profile required");','  require(env10&&env,"same fresh synthetic environment required");')
replace('  auto local_envcb=Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>([&](HRESULT hr,ICoreWebView2Environment* value)->HRESULT{result=hr;if(value)local_env=value;ready=true;return S_OK;});\n  require(SUCCEEDED(CreateCoreWebView2EnvironmentWithOptions(nullptr,local_profile.c_str(),opts.Get(),local_envcb.Get())),"local UI environment request");\n  require(wait_for([&]{return ready;},25000)&&SUCCEEDED(result)&&local_env,"local UI environment");','  local_env=env;')
replace('require(SUCCEEDED(local_env->CreateCoreWebView2Controller(local_hwnd,local_ctlcb.Get())),"local UI controller request");','''ComPtr<ICoreWebView2ControllerOptions> local_options;
  require(SUCCEEDED(env10->CreateCoreWebView2ControllerOptions(&local_options))&&local_options&&
   SUCCEEDED(local_options->put_ProfileName(L"DottyFixtureLocal"))&&SUCCEEDED(local_options->put_IsInPrivateModeEnabled(DOTTY_LOCAL_PRIVATE?TRUE:FALSE)),"local profile options");
  require(SUCCEEDED(env10->CreateCoreWebView2ControllerWithOptions(local_hwnd,local_options.Get(),local_ctlcb.Get())),"local profile controller request");''')
replace('  UINT32 remote_pid=0,local_pid=0;','  prove_profiles(web.Get(),local_web.Get(),folder);\n  UINT32 remote_pid=0,local_pid=0;')
replace('  auto measure_hold=[&](){auto until=GetTickCount64()+9000;', '  require(remote_pid==local_pid,"profiles did not share one browser PID");\n  auto measure_hold=[&](){auto until=GetTickCount64()+9000;')
replace('  web.Reset();controller.Reset();env.Reset();\n  std::cout<<"MEASURE_LOCAL "','  web.Reset();controller.Reset();env10.Reset();remote_options.Reset();env.Reset();\n  require(SUCCEEDED(local_web->get_BrowserProcessId(&local_pid))&&local_pid==remote_pid,"local controller lost shared browser after remote close");\n  std::cout<<"MEASURE_LOCAL "')
replace('distinct local/remote environments, immutable owner boundary','shared environment distinct named synthetic profiles, immutable owner boundary')
(out/'instrumented.cpp').write_text(s,encoding='utf-8',newline='\n')
