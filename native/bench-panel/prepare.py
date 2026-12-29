"""Instrument exact hidden local/remote synthetic panel fixture (source-only)."""
from pathlib import Path
import sys
r=Path(__file__).resolve().parents[2];out=Path(sys.argv[1]).resolve();assert out.name.startswith('native-panel-bench-') and out.parent.name=='dist'
s=(r/'native/webview2/runtime-local-panel-fixture.cpp').read_text(encoding='utf-8')
needle='  // NavigateToString reload is a real same-source navigation.'
assert s.count(needle)==1
s=s.replace(needle,r"""
  UINT32 remote_pid=0,local_pid=0;
  require(SUCCEEDED(web->get_BrowserProcessId(&remote_pid))&&remote_pid&&SUCCEEDED(local_web->get_BrowserProcessId(&local_pid))&&local_pid,"fixture process IDs");
  auto measure_hold=[&](){auto until=GetTickCount64()+9000;
   require(wait_for([&]{require(!IsWindowVisible(hwnd)&&!IsWindowVisible(local_hwnd)&&!fixture_focused&&!own_focus(GetForegroundWindow()),"fixture measurement became visible/focused");return GetTickCount64()>=until;},12000),"fixture hold");
  };
  std::cout<<"MEASURE_ACTIVE "<<remote_pid<<" "<<local_pid<<std::endl;measure_hold();
"""+needle)
needle='  std::cout<<"Integrated exact local avatar WebView fixture passed:'
assert s.count(needle)==1
s=s.replace(needle,r"""
  web.Reset();controller.Reset();env.Reset();
  std::cout<<"MEASURE_LOCAL "<<remote_pid<<" "<<local_pid<<std::endl;measure_hold();
"""+needle)
(out/'instrumented.cpp').write_text(s,encoding='utf-8',newline='\n')
