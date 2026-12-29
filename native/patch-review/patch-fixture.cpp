#include "patch-review.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <thread>
namespace fs=std::filesystem;
using namespace dotty_patch;
template<class F> F symbol(HMODULE m,char const*n){auto p=GetProcAddress(m,n);assert(p);return reinterpret_cast<F>(p);}
std::wstring exe_dir(){wchar_t b[32768]{};auto n=GetModuleFileNameW(nullptr,b,32768);assert(n&&n<32768);std::wstring s(b,n);s.resize(s.find_last_of(L"\\/"));return s;}
void write(fs::path const& p,std::string const& s){std::ofstream f(p,std::ios::binary);assert(f);f.write(s.data(),s.size());assert(f.good());}
std::string read(fs::path const& p){std::ifstream f(p,std::ios::binary);assert(f);return {std::istreambuf_iterator<char>(f),{}};}
int main(){
 assert(blood_thread_enter()==0);
 auto edir=exe_dir();auto fixture=fs::path(edir)/"fixtures";assert(fs::create_directory(fixture));
 auto root=fixture/"project";assert(fs::create_directory(root));assert(fs::create_directory(root/"src"));
 auto f=root/"src"/"demo.js";std::string old="\xef\xbb\xbf" "const x = 1;\r\n\tconst y = 2;\r\n";write(f,old);
 auto dll=LoadLibraryExW((edir+L"\\adapter.dll").c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);assert(dll);
 ReadApi a{symbol<decltype(ReadApi::open)>(dll,"dotty_os_project_open"),symbol<decltype(ReadApi::close)>(dll,"dotty_os_close_base"),symbol<decltype(ReadApi::identity)>(dll,"dotty_os_base_identity"),symbol<decltype(ReadApi::read)>(dll,"dotty_os_project_read")};
 uint64_t owner=77,now=100;auto thread=GetCurrentThreadId();int tests=0;auto verify=[&](bool ok){assert(ok);++tests;};
 {
 Root chosen(a,root.wstring());Id id=chosen.id();serviceprobe_ServiceState s{};assert(dotty_service_init(&s,owner,thread,now++,0,&id)==1);
 Gate g(a,s,owner);
 Spec spec{1,"src/demo.js","\tconst y = 2;","\tconst y = 3; // Schr\xc3\xb6" "di"};
 verify(!g.select(owner,now++,root.wstring(),spec.file,false));
 verify(!g.select(owner,now++,root.wstring(),"../evil.js",true));
 verify(g.select(owner,now++,root.wstring(),spec.file,true));
 verify(!g.prepare(owner+1,now++,spec,1,2));
 verify(!g.prepare(owner,now++,spec,0,0));
 auto wrong=spec;wrong.file="other.js";verify(!g.prepare(owner,now++,wrong,1,2));
 wrong=spec;wrong.after="bad\r";verify(!g.prepare(owner,now++,wrong,1,2));
 wrong=spec;wrong.before=" ";verify(!g.prepare(owner,now++,wrong,1,2));
 wrong=spec;wrong.after=std::string(901,'x');verify(!g.prepare(owner,now++,wrong,1,2));
 bool failed=false;std::thread other([&]{failed=!g.prepare(owner,now,spec,1,2);});other.join();verify(failed);
 auto p=g.prepare(owner,now++,spec,1,2);verify(bool(p)&&g.busy(owner,now++));
 verify(p->diff=="src/demo.js @ 2\n-     const y = 2;\n+     const y = 3; // Schr\xc3\xb6" "di");
 verify(!g.prepare(owner,now++,spec,1,2));
 verify(!MoveFileW((root/"src").c_str(),(root/"src-moved").c_str()));
 auto forged=p->token;forged.a++;verify(g.approve_copy(owner,now++,forged,true).status==Status::denied);
 verify(g.approve_copy(owner,now++,p->token,false).status==Status::cancelled&&read(f)==old);
 verify(g.approve_copy(owner,now++,p->token,true).status==Status::denied);
 p=g.prepare(owner,now++,spec,1,2);verify(bool(p));
 auto approved=g.approve_copy(owner,now++,p->token,true);
 verify(approved.status==Status::copy_ready&&approved.proposed_copy=="\xef\xbb\xbf" "const x = 1;\r\n\tconst y = 3; // Schr\xc3\xb6" "di\r\n"&&read(f)==old);
 verify(same(sha(asbytes(approved.proposed_copy)),p->new_digest));
 p=g.prepare(owner,now++,spec,1,2);verify(bool(p));write(f,old+"\r\n");
 verify(g.approve_copy(owner,now++,p->token,true).status==Status::stale);write(f,old);
 p=g.prepare(owner,now++,spec,1,2);verify(bool(p));auto replacement=root/"src"/"replace.tmp";write(replacement,old);assert(DeleteFileW(f.c_str()));assert(MoveFileW(replacement.c_str(),f.c_str()));
 verify(g.approve_copy(owner,now++,p->token,true).status==Status::stale&&read(f)==old);
 p=g.prepare(owner,now++,spec,1,2);verify(bool(p));now+=120001;verify(g.approve_copy(owner,now++,p->token,true).status==Status::denied);
 p=g.prepare(owner,now++,spec,1,2);verify(bool(p));assert(dotty_service_revise(&s,owner,thread,now++)==1);
 verify(g.approve_copy(owner,now++,p->token,true).status==Status::denied);
 p=g.prepare(owner,now++,spec,1,2);verify(bool(p));verify(g.apply(owner,now++,p->token).status==Status::apply_unsupported&&read(f)==old);
 verify(g.undo(owner,now++).status==Status::undo_unsupported&&read(f)==old);
 p=g.prepare(owner,now++,spec,1,2);verify(bool(p));g.close(owner);
 verify(g.approve_copy(owner,now++,p->token,true).status==Status::denied);
 assert(dotty_service_close(&s,owner,thread,now++)==1);
 }
 // Differential reference+Blood tests over UTF8, BOM and normalized line endings.
 for(int i=0;i<200;++i){
  std::string e=i%2?"\r\n":"\n";
  std::string old2=(i%3?"":"\xef\xbb\xbf")+std::string("let a=")+std::to_string(i)+e+"\tlet b=2;"+e;
  Spec a2{1,"sample.js","\tlet b=2;",i%4?"// \xf0\x9f\x90\xb1":"\n\tmore"};
  verify(bool(checked(old2,a2)));
 }
 verify(!checked("a\r\nb\n",Spec{1,"a.js","b","c"}));
 verify(!checked("a\na\n",Spec{1,"a.js","a","b"}));
 verify(!checked("let a=1;\n",Spec{1,"a.js","a=1","x"}));
 verify(bool(checked("\xef\xbb\xbf" "let x=1;",Spec{1,"a.js","let x=1;","let x=2;"})));
 // Synthetic evidence ONLY: exclusive same-file handle prevents other
 // opens/renames but torn in-place update after interruption remains visible.
 auto risk=fixture/"inplace-risk.txt";auto backup=fixture/"immutable-backup.txt";
 write(risk,"original");write(backup,"original");
 HANDLE h=CreateFileW(risk.c_str(),GENERIC_READ|GENERIC_WRITE|DELETE,0,nullptr,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,nullptr);assert(h!=INVALID_HANDLE_VALUE);
 FILE_ID_INFO before{};assert(GetFileInformationByHandleEx(h,FileIdInfo,&before,sizeof before));DWORD n=0;
 char b[16]{};verify(ReadFile(h,b,8,&n,nullptr)&&n==8&&std::string(b,n)=="original");
 verify(CreateFileW(risk.c_str(),GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,OPEN_EXISTING,0,nullptr)==INVALID_HANDLE_VALUE);
 verify(!MoveFileExW(risk.c_str(),(fixture/"moved.txt").c_str(),MOVEFILE_REPLACE_EXISTING));
 assert(SetFilePointer(h,0,nullptr,FILE_BEGIN)==0);assert(WriteFile(h,"NEW",3,&n,nullptr)&&n==3);assert(FlushFileBuffers(h));
 FILE_ID_INFO after{};assert(GetFileInformationByHandleEx(h,FileIdInfo,&after,sizeof after));verify(std::memcmp(&before,&after,sizeof before)==0);
 // Simulate process interruption by closing before completing write or rollback.
 CloseHandle(h);verify(read(risk)=="NEWginal"&&read(backup)=="original");
 // The journal/backup enables recovery, but cannot make the source atomically
 // transition or ensure automatic rollback when process/power fails.
 h=CreateFileW(risk.c_str(),GENERIC_READ|GENERIC_WRITE,0,nullptr,OPEN_EXISTING,0,nullptr);assert(h!=INVALID_HANDLE_VALUE);
 assert(WriteFile(h,"original",8,&n,nullptr)&&n==8&&FlushFileBuffers(h));CloseHandle(h);
 verify(read(risk)=="original");
 FreeLibrary(dll);
 std::cout<<"native patch review and interrupted in-place proof: "<<tests<<" checks passed\n";
}
