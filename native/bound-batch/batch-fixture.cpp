#include "bound-batch.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <thread>
using namespace dotty_batch;
namespace fs=std::filesystem;
template<class F> F symbol(HMODULE m,char const* name){auto p=GetProcAddress(m,name);assert(p);return reinterpret_cast<F>(p);}
std::wstring executable_dir(){
 wchar_t b[32768]{};auto n=GetModuleFileNameW(nullptr,b,32768);assert(n&&n<32768);
 std::wstring path(b,n);path.resize(path.find_last_of(L"\\/"));return path;
}
std::wstring towide(std::string const& x){return std::wstring(x.begin(),x.end());}
AtomicApi real_api{};
bool inject_create_collision=false;
std::wstring uncertain_name;
uint32_t inject_create(uint64_t base,const uint16_t* path,size_t plen,const uint8_t* id,size_t ilen,uint32_t kind,uint64_t* out,uint32_t consent){
 // Test-only deterministic race: create unexpected canonical directory after
 // approval re-probe, immediately before native strict FILE_CREATE.
 if(inject_create_collision){inject_create_collision=false;auto p=std::wstring(reinterpret_cast<const wchar_t*>(path),plen);p+=kind?L"\\workflows":L"\\outputs";assert(CreateDirectoryW(p.c_str(),nullptr));}
 return real_api.output_create(base,path,plen,id,ilen,kind,out,consent);
}
uint32_t inject_publish(uint64_t base,const uint16_t* path,size_t plen,const uint8_t* id,size_t ilen,uint64_t target,const uint8_t* tid,size_t tlen,uint32_t kind,const uint16_t* name,size_t n,const uint8_t* bytes,size_t len,uint32_t consent){
 auto code=real_api.publish(base,path,plen,id,ilen,target,tid,tlen,kind,name,n,bytes,len,consent);
 // Test-only simulation of postcommit ambiguity, AFTER true native successful
 // publication. Do not claim real ancestor/destination mismatch induced.
 if(code==0&&!uncertain_name.empty()&&uncertain_name==std::wstring(reinterpret_cast<const wchar_t*>(name),n)){uncertain_name.clear();return 9;}
 return code;
}
Bytes bytes(std::string const& s){return Bytes(s.begin(),s.end());}
void write_fixture(fs::path const& p,std::string const& s){std::ofstream f(p,std::ios::binary);assert(f);f.write(s.data(),std::streamsize(s.size()));assert(f.good());}
std::string read_fixture(fs::path const& p){std::ifstream f(p,std::ios::binary);assert(f);return {std::istreambuf_iterator<char>(f),{}};}
size_t entries(fs::path const& p){return size_t(std::distance(fs::directory_iterator(p),fs::directory_iterator()));}
Batch batch(Context ctx,uint32_t kind=0){
 DirectoryFacts d{};d.kind=kind;
 if(kind==1)return {ctx,d,{{Kind::recipe,"Dotty-2026-12-29-abcdef01.json",bytes("{\"v\":1}")}},{},"synthetic canonical recipe"};
 return {ctx,d,{{Kind::txt,"Dotty-2026-12-29-abcdef01.txt",bytes("first")},
                 {Kind::csv,"Dotty-2026-12-29-abcdef02.csv",bytes("second")},
                 {Kind::txt,"Dotty-2026-12-29-abcdef03.txt",bytes("third")}}, {sha(bytes("selected synthetic source"))},"synthetic reply/source generation"};
}
int main(){
 auto exe=executable_dir();auto fixture=fs::path(exe)/L"fixtures";assert(fs::create_directory(fixture));
 auto atomic=LoadLibraryExW((exe+L"\\adapter.dll").c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);assert(atomic);
 assert(blood_thread_enter()==0);
 HostApi host{{&dotty_service_init,&dotty_service_prepare,&dotty_service_approve,&dotty_service_revise,&dotty_service_tick,&dotty_service_reset_root},
 &dotty_service_close,&blood_last_trap_code};
 real_api={symbol<decltype(AtomicApi::open)>(atomic,"dotty_os_open_base"),symbol<decltype(AtomicApi::close)>(atomic,"dotty_os_close_base"),
 symbol<decltype(AtomicApi::identity)>(atomic,"dotty_os_base_identity"),symbol<decltype(AtomicApi::default_probe)>(atomic,"dotty_os_default_probe"),
 symbol<decltype(AtomicApi::default_create)>(atomic,"dotty_os_default_create"),symbol<decltype(AtomicApi::output_probe)>(atomic,"dotty_os_output_probe"),
 symbol<decltype(AtomicApi::output_create)>(atomic,"dotty_os_output_create"),symbol<decltype(AtomicApi::publish)>(atomic,"dotty_os_publish_bound")};
 AtomicApi injected=real_api;injected.output_create=inject_create;injected.publish=inject_publish;
 Context ctx{100,200,1,300};uint64_t time=100;int checks=0,rootcounter=0;
 auto root=[&]{auto p=fixture/towide("root"+std::to_string(++rootcounter));assert(fs::create_directory(p));return p;};
 auto verify=[&](bool ok){assert(ok);checks++;};
 {
  auto p=root();Publisher publisher(real_api,host,ctx,time++,0,p.wstring());auto b=batch(ctx);
  auto token=publisher.prepare(b,time++,1,2);verify(bool(token));verify(bool(publisher.review(ctx,*token)));verify(!fs::exists(p/L"outputs"));
  auto r=publisher.approve(ctx,*token,false,b.sources,b.trusted_manifest,time++);
  verify(r.approval_status==3&&r.items.size()==3&&!r.setup_failed&&!fs::exists(p/L"outputs"));
  verify(publisher.approve(ctx,*token,true,b.sources,b.trusted_manifest,time++).approval_status==2);
  token=publisher.prepare(b,time++,1,2);verify(bool(token));verify(bool(publisher.review(ctx,*token)));
  auto review=publisher.review(ctx,*token);verify(review&&review->destination==(p/L"outputs").wstring()&&review->items.size()==3&&review->items[0].filename==b.outputs[0].filename&&review->items[0].length==b.outputs[0].bytes.size()&&same(review->items[0].digest,sha(b.outputs[0].bytes)));
  // Caller mutates its own copy after preview; host still publishes frozen snapshot.
  std::swap(b.outputs[0],b.outputs[2]);b.outputs[0].bytes=bytes("tamper");
  r=publisher.approve(ctx,*token,true,b.sources,b.trusted_manifest,time++);
  verify(r.approval_status==1&&!r.setup_failed&&r.items.size()==3);
  auto original=batch(ctx);for(size_t i=0;i<3;i++){verify(r.items[i].filename==original.outputs[i].filename&&r.items[i].status==ItemStatus::saved&&read_fixture(p/L"outputs"/towide(r.items[i].filename))==std::string(original.outputs[i].bytes.begin(),original.outputs[i].bytes.end()));}
  verify(entries(p/L"outputs")==3);
  verify(publisher.approve(ctx,*token,true,b.sources,b.trusted_manifest,time++).approval_status==2);
  publisher.close(ctx,time++);
 }
 {
  // Partial batch, item 2 target exists, item 1 succeeds, suffix not attempted.
  auto p=root();assert(fs::create_directory(p/L"outputs"));Publisher publisher(real_api,host,ctx,time++,0,p.wstring());auto b=batch(ctx);
  auto token=publisher.prepare(b,time++,1,2);verify(bool(token));verify(bool(publisher.review(ctx,*token)));
  write_fixture(p/L"outputs"/towide(b.outputs[1].filename),"external sentinel");
  auto r=publisher.approve(ctx,*token,true,b.sources,b.trusted_manifest,time++);
  verify(r.approval_status==1&&!r.setup_failed&&r.items[0].status==ItemStatus::saved&&r.items[1].status==ItemStatus::failed&&r.items[1].native_status==7&&r.items[2].status==ItemStatus::not_attempted);
  verify(read_fixture(p/L"outputs"/towide(b.outputs[0].filename))=="first"&&read_fixture(p/L"outputs"/towide(b.outputs[1].filename))=="external sentinel"&&!fs::exists(p/L"outputs"/towide(b.outputs[2].filename))&&entries(p/L"outputs")==2);
  verify(publisher.approve(ctx,*token,true,b.sources,b.trusted_manifest,time++).approval_status==2&&entries(p/L"outputs")==2);
  publisher.close(ctx,time++);
 }
 {
  auto p=root();Publisher publisher(injected,host,ctx,time++,0,p.wstring());auto b=batch(ctx);
  auto token=publisher.prepare(b,time++,1,2);verify(bool(token));verify(bool(publisher.review(ctx,*token)));
  uncertain_name=towide(b.outputs[1].filename);
  auto r=publisher.approve(ctx,*token,true,b.sources,b.trusted_manifest,time++);
  verify(r.approval_status==1&&r.items[0].status==ItemStatus::saved&&r.items[1].status==ItemStatus::uncertain&&r.items[1].native_status==9&&r.items[2].status==ItemStatus::not_attempted);
  verify(read_fixture(p/L"outputs"/towide(b.outputs[1].filename))=="second"&&!fs::exists(p/L"outputs"/towide(b.outputs[2].filename))&&entries(p/L"outputs")==2);
  verify(publisher.approve(ctx,*token,true,b.sources,b.trusted_manifest,time++).approval_status==2&&entries(p/L"outputs")==2);
  publisher.close(ctx,time++);
 }
 {
  // Absent target substituted before approval recheck: evidence mismatch.
  auto p=root();Publisher publisher(real_api,host,ctx,time++,0,p.wstring());auto b=batch(ctx);
  auto token=publisher.prepare(b,time++,1,2);verify(bool(token));verify(bool(publisher.review(ctx,*token)));assert(fs::create_directory(p/L"outputs"));
  auto r=publisher.approve(ctx,*token,true,b.sources,b.trusted_manifest,time++);
  verify(r.approval_status==4&&entries(p/L"outputs")==0);
  verify(publisher.approve(ctx,*token,true,b.sources,b.trusted_manifest,time++).approval_status==2);
  publisher.close(ctx,time++);
 }
 {
  // Deterministic race after recheck but before actual native create.
  auto p=root();Publisher publisher(injected,host,ctx,time++,0,p.wstring());auto b=batch(ctx);
  auto token=publisher.prepare(b,time++,1,2);verify(bool(token));verify(bool(publisher.review(ctx,*token)));inject_create_collision=true;
  auto r=publisher.approve(ctx,*token,true,b.sources,b.trusted_manifest,time++);
  verify(r.approval_status==1&&r.setup_failed&&r.setup_native_status==4&&r.items[0].status==ItemStatus::not_attempted&&entries(p/L"outputs")==0);
  verify(publisher.approve(ctx,*token,true,b.sources,b.trusted_manifest,time++).approval_status==2);
  publisher.close(ctx,time++);
 }
 {
  auto p=root();Publisher publisher(real_api,host,ctx,time++,1,p.wstring());auto b=batch(ctx,1);
  auto token=publisher.prepare(b,time++,1,2);verify(bool(token)&&!fs::exists(p/L"Dotty"));verify(bool(publisher.review(ctx,*token)));
  auto r=publisher.approve(ctx,*token,true,b.sources,b.trusted_manifest,time++);
  verify(r.approval_status==1&&r.items[0].status==ItemStatus::saved&&read_fixture(p/L"Dotty"/L"workflows"/towide(b.outputs[0].filename))=="{\"v\":1}");
  publisher.close(ctx,time++);
 }
 {
  auto p=root();Publisher publisher(real_api,host,ctx,time++,1,p.wstring());auto b=batch(ctx);
  auto token=publisher.prepare(b,time++,1,2);verify(bool(token));verify(bool(publisher.review(ctx,*token)));assert(fs::create_directory(p/L"Dotty"));
  auto r=publisher.approve(ctx,*token,true,b.sources,b.trusted_manifest,time++);
  verify(r.approval_status==4&&entries(p/L"Dotty")==0);publisher.close(ctx,time++);
 }
 {
  auto p=root();Publisher publisher(real_api,host,ctx,time++,0,p.wstring());auto b=batch(ctx);
  auto moved=p; moved+=L"-old";fs::rename(p,moved);assert(fs::create_directory(p));
  verify(!publisher.prepare(b,time++,1,2)&&!fs::exists(p/L"outputs")&&!fs::exists(moved/L"outputs"));publisher.close(ctx,time++);
 }
 {
  auto p=root();Publisher publisher(real_api,host,ctx,time++,0,p.wstring());auto b=batch(ctx);
  auto token=publisher.prepare(b,time++,1,2);verify(bool(token));verify(bool(publisher.review(ctx,*token)));
  auto wrong=b.sources;wrong.front()=sha(bytes("changed source"));
  verify(publisher.approve(ctx,*token,true,wrong,b.trusted_manifest,time++).approval_status==4&&!fs::exists(p/L"outputs"));
  token=publisher.prepare(b,time++,1,2);verify(bool(token));verify(bool(publisher.review(ctx,*token)));
  verify(publisher.approve(ctx,*token,true,b.sources,"changed manifest",time++).approval_status==4&&!fs::exists(p/L"outputs"));
  token=publisher.prepare(b,time++,1,2);verify(bool(token));verify(bool(publisher.review(ctx,*token)));
  Context next=ctx;next.generation++;
  verify(publisher.revise(ctx,next,time++));verify(publisher.approve(ctx,*token,true,b.sources,b.trusted_manifest,time++).approval_status==2&&!fs::exists(p/L"outputs"));
  b.context=next;token=publisher.prepare(b,time++,1,2);verify(bool(token));verify(bool(publisher.review(next,*token)));
  time+=120001;verify(publisher.tick(next,time++));
  verify(publisher.approve(next,*token,true,b.sources,b.trusted_manifest,time++).approval_status==2&&!fs::exists(p/L"outputs"));
  publisher.close(next,time++);
 }
 {
  auto p=root();assert(fs::create_directory(p/L"outputs"));Publisher publisher(real_api,host,ctx,time++,0,p.wstring());auto b=batch(ctx);
  auto token=publisher.prepare(b,time++,1,2);verify(bool(token));verify(bool(publisher.review(ctx,*token)));
  std::error_code ec;fs::rename(p/L"outputs",p/L"old",ec);verify(bool(ec));
  verify(publisher.approve(ctx,*token,true,b.sources,b.trusted_manifest,time++).items[0].status==ItemStatus::saved);
  publisher.close(ctx,time++);
 }
 {
  auto p=root();Publisher publisher(real_api,host,ctx,time++,0,p.wstring());auto b=batch(ctx);
  auto unreviewed=publisher.prepare(b,time++,1,2);verify(bool(unreviewed));verify(publisher.approve(ctx,*unreviewed,true,b.sources,b.trusted_manifest,time++).approval_status==4&&!fs::exists(p/L"outputs"));
  b.outputs[1].filename=b.outputs[0].filename;verify(!publisher.prepare(b,time++,1,2));
  b=batch(ctx);b.outputs.push_back(b.outputs[0]);b.outputs.push_back(b.outputs[0]);verify(!publisher.prepare(b,time++,1,2));
  b=batch(ctx);b.outputs[0].bytes.resize(MaxOutput);verify(!publisher.prepare(std::move(b),time++,1,2));
  verify(!fs::exists(p/L"outputs"));publisher.close(ctx,time++);
 }
 assert(host.trap()==0);blood_thread_leave();
 std::cout<<"PASS: "<<checks<<" bound batch checks; actual native atomic publication, pure Blood one-shot state, partial/uncertain receipts\n";
}
