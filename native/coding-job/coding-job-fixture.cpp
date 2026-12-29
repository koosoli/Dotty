#include "coding-job.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <thread>
namespace fs=std::filesystem;
using namespace dotty_coding_job;
template<class F> F symbol(HMODULE m,char const*n){auto p=GetProcAddress(m,n);assert(p);return reinterpret_cast<F>(p);}
int main(){
 assert(blood_thread_enter()==0);
 auto edir=own_dir();auto fixture=fs::path(edir)/"fixtures";assert(fs::create_directory(fixture));
 auto root=fixture/"project";assert(fs::create_directory(root));auto root2=fixture/"project2";assert(fs::create_directory(root2));
 auto dll=LoadLibraryExW((edir+L"\\adapter.dll").c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);assert(dll);
 ReadApi a{symbol<decltype(ReadApi::open)>(dll,"dotty_os_project_open"),symbol<decltype(ReadApi::close)>(dll,"dotty_os_close_base"),symbol<decltype(ReadApi::identity)>(dll,"dotty_os_base_identity"),symbol<decltype(ReadApi::read)>(dll,"dotty_os_project_read")};
 uint64_t owner=77,now=100;auto thread=GetCurrentThreadId();int tests=0;auto verify=[&](bool ok){assert(ok);++tests;};
 {
 Root chosen(a,root.wstring());Id id=chosen.id();serviceprobe_ServiceState s{};assert(dotty_service_init(&s,owner,thread,now++,0,&id)==1);
 Runner r(a,s,owner);
 auto plan=[&](Kind kind){auto time=now++;auto p=r.prepare(owner,time,root.wstring(),kind,true,time+1,time+2);assert(p);return *p;};
 auto run=[&](Kind kind){auto p=plan(kind);assert(r.approve(owner,now++,p.token,true).status==Status::started);Result result;do{result=r.poll(owner,now++,20);}while(result.status==Status::pending);return result;};
 verify(!r.prepare(owner,now++,root.wstring(),Kind::success,false,1,2));
 verify(!r.prepare(owner+1,now++,root.wstring(),Kind::success,true,1,2));
 verify(!r.prepare(owner,now++,root.wstring(),Kind(99),true,1,2));
 verify(!r.prepare(owner,now++,root.wstring(),Kind::success,true,0,0));
 bool other_failed=false;std::thread other([&]{other_failed=!r.prepare(owner,now,root.wstring(),Kind::success,true,1,2);});other.join();verify(other_failed);
 auto p=plan(Kind::success);verify(r.busy()&&p.arg==L"--success"&&p.cwd==root.wstring()&&p.deadline_ms==12000);
 verify(!r.prepare(owner,now++,root2.wstring(),Kind::error,true,1,2));
 auto forged=p.token;forged.a++;verify(r.approve(owner,now++,forged,true).status==Status::denied);
 verify(r.approve(owner,now++,p.token,false).status==Status::cancelled&&!r.busy());
 verify(r.approve(owner,now++,p.token,true).status==Status::denied);
 p=plan(Kind::success);now+=120001;verify(r.approve(owner,now++,p.token,true).status==Status::denied&&!r.busy());
 p=plan(Kind::success);assert(dotty_service_revise(&s,owner,thread,now++)==1);verify(r.approve(owner,now++,p.token,true).status==Status::denied&&!r.busy());
 p=plan(Kind::success);verify(!MoveFileW(root.c_str(),(fixture/"moved").c_str()));verify(r.cancel(owner,now++,p.token).status==Status::cancelled);
 auto success=run(Kind::success);verify(success.status==Status::success&&success.exit==0&&success.out=="fixture ok\r\n"&&success.err=="fixture diagnostic\r\n"&&!r.busy());
 auto error=run(Kind::error);verify(error.status==Status::nonzero&&error.exit==7&&error.err=="fixture failed\r\n"&&!r.busy());
 auto flood=run(Kind::flood);verify(flood.status==Status::output_limit&&!flood.exit&&flood.err.size()<=2048&&!r.busy());
 auto timeout=run(Kind::timeout);verify(timeout.status==Status::timeout&&!timeout.exit&&timeout.ms>=600&&timeout.ms<3000&&!r.busy());
 p=plan(Kind::sleep);verify(r.approve(owner,now++,p.token,true).status==Status::started);
 verify(r.cancel(owner+1,now++,p.token).status==Status::denied);
 verify(r.cancel(owner,now++,forged).status==Status::denied);
 verify(r.cancel(owner,now++,p.token).status==Status::cancelled&&!r.busy());
 p=plan(Kind::sleep);verify(r.approve(owner,now++,p.token,true).status==Status::started);assert(dotty_service_revise(&s,owner,thread,now++)==1);
 verify(r.poll(owner,now++,20).status==Status::cancelled&&!r.busy());
 p=plan(Kind::tree);verify(r.approve(owner,now++,p.token,true).status==Status::started);
 for(int i=0;i<20;i++){auto pending=r.poll(owner,now++,20);verify(pending.status==Status::pending);}
 auto tree=r.cancel(owner,now++,p.token);verify(tree.status==Status::cancelled&&!r.busy()&&tree.out.starts_with("child="));
 auto pid=std::stoul(tree.out.substr(6));WinHandle descendant(OpenProcess(SYNCHRONIZE,FALSE,pid));verify(!descendant||WaitForSingleObject(descendant.h,0)==WAIT_OBJECT_0);
 DWORD before=0,after=0;assert(GetProcessHandleCount(GetCurrentProcess(),&before));
 for(int i=0;i<12;i++){auto v=run(i%2?Kind::error:Kind::success);verify(v.status==(i%2?Status::nonzero:Status::success));}
 assert(GetProcessHandleCount(GetCurrentProcess(),&after));verify(before==after);
 // Wrong executable identity: rename exact fixture temporarily inside isolated
 // build, then place distinct bytes. This never launches the substitute.
 auto exe=fs::path(edir)/"dotty-coding-fixture-worker.exe";auto saved=fs::path(edir)/"fixture-worker-saved.tmp";
 assert(MoveFileW(exe.c_str(),saved.c_str()));{std::ofstream f(exe,std::ios::binary);f<<"not the trusted fixture";}
 verify(!r.prepare(owner,now++,root.wstring(),Kind::success,true,1,2));assert(DeleteFileW(exe.c_str()));assert(MoveFileW(saved.c_str(),exe.c_str()));
 auto alias=fs::path(edir)/"fixture-worker-hardlink.tmp";assert(CreateHardLinkW(alias.c_str(),exe.c_str(),nullptr));
 verify(!r.prepare(owner,now++,root.wstring(),Kind::success,true,1,2));assert(DeleteFileW(alias.c_str()));
 verify(run(Kind::success).status==Status::success);
 assert(dotty_service_close(&s,owner,thread,now++)==1);
 }
 FreeLibrary(dll);std::cout<<"fixed approved synthetic coding worker: "<<tests<<" checks passed\n";
}
