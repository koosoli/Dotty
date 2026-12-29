from pathlib import Path
import subprocess,sys
repo=Path(sys.argv[1]).resolve();out=Path(sys.argv[2]).resolve();here=Path(__file__).resolve().parent
assert out.parent==repo/'dist' and out.name.startswith('native-panel-share-') and not out.exists()
subprocess.check_call([sys.executable,str(here/'prepare.py'),str(repo),str(out)])
f=out/'instrumented.cpp';s=f.read_bytes().decode('utf-8')
body=(here/'reopen-stage.inc').read_bytes().decode('utf-8')
def replace(old,new):
 global s
 assert s.count(old)==1,old
 s=s.replace(old,new)
replace('LocalBoundary local_bridge;const wstring local_owner=','LocalBoundary local_bridge;uint64_t local_id=2;uint32_t local_generation=1;wstring local_owner=')
replace('local_bridge.bind(2,local_owner,1)','local_bridge.bind(local_id,local_owner,local_generation)')
replace('LocalSource{2,source(local_web.Get()),source(local_web.Get()),true}','LocalSource{local_id,source(local_web.Get()),source(local_web.Get()),true}')
replace('local_bridge.receive({2,source(local_web.Get()),from,true},raw)','local_bridge.receive({local_id,source(local_web.Get()),from,true},raw)')
replace('auto shim=bootstrap(local_owner,1)','auto shim=bootstrap(local_owner,local_generation)')
replace('  // NavigateToString reload is a real same-source navigation.',body+'\r\n'+'  // NavigateToString reload is a real same-source navigation.')
replace('  std::cout<<"MEASURE_LOCAL "<<remote_pid<<" "<<local_pid<<std::endl;measure_hold();','  // original remote sleep close remains a behavioral check; no extra measure hold.')
f.write_bytes(s.encode('utf-8'))
