#pragma once
#include "patch-review.hpp"
#include "worker-hash.h" // generated from exact packaged fixture bytes
namespace dotty_coding_job {
using dotty_patch::ReadApi; using dotty_patch::Root; using dotty_patch::Token; using dotty_export::Id; using dotty_export::Hash; using dotty_export::Bytes; using dotty_export::same; using dotty_export::sha;
enum class Kind:uint32_t{success,error,flood,sleep,timeout,tree};
inline const wchar_t* argument(Kind k){
 switch(k){case Kind::success:return L"--success";case Kind::error:return L"--error";case Kind::flood:return L"--flood";case Kind::sleep:return L"--sleep";case Kind::timeout:return L"--timeout";case Kind::tree:return L"--tree";default:throw std::runtime_error("fixed descriptor");}
}
struct WinHandle{
 HANDLE h=nullptr;WinHandle()=default;explicit WinHandle(HANDLE a):h(a==INVALID_HANDLE_VALUE?nullptr:a){}
 ~WinHandle(){if(h)CloseHandle(h);}
 WinHandle(WinHandle const&)=delete;WinHandle& operator=(WinHandle const&)=delete;
 WinHandle(WinHandle&& o)noexcept:h(std::exchange(o.h,nullptr)){}
 WinHandle& operator=(WinHandle&& o)noexcept{if(this!=&o){if(h)CloseHandle(h);h=std::exchange(o.h,nullptr);}return *this;}
 explicit operator bool()const{return h!=nullptr;}
};
inline std::wstring final_path(HANDLE h){
 wchar_t b[32768]{};auto n=GetFinalPathNameByHandleW(h,b,32768,FILE_NAME_NORMALIZED|VOLUME_NAME_DOS);if(!n||n>=32768)throw std::runtime_error("canonical");return {b,n};
}
inline Id file_id(HANDLE h,bool directory){
 BY_HANDLE_FILE_INFORMATION b{};FILE_ID_INFO id{};
 if(!GetFileInformationByHandle(h,&b)||!GetFileInformationByHandleEx(h,FileIdInfo,&id,sizeof id)||bool(b.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)!=directory||(b.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT)||(!directory&&b.nNumberOfLinks!=1)||GetFileType(h)!=FILE_TYPE_DISK)throw std::runtime_error("file identity");
 Id result{};static_assert(sizeof result==24);std::memcpy(&result,&id,sizeof result);return result;
}
inline std::wstring own_dir(){wchar_t x[32768]{};auto n=GetModuleFileNameW(nullptr,x,32768);if(!n||n>=32768)throw std::runtime_error("module");std::wstring path(x,n);path.resize(path.find_last_of(L"\\/"));return path;}
struct Worker{WinHandle dir,file;std::wstring path;Id id;Hash digest;};
inline Worker pinned_worker(){
 auto dir=WinHandle(CreateFileW(own_dir().c_str(),FILE_READ_ATTRIBUTES,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT|FILE_FLAG_BACKUP_SEMANTICS,nullptr));
 if(!dir)throw std::runtime_error("package directory");
 file_id(dir.h,true);auto path=final_path(dir.h)+L"\\dotty-coding-fixture-worker.exe";
 auto file=WinHandle(CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,nullptr));
 if(!file||final_path(file.h)!=path)throw std::runtime_error("fixed worker");
 auto id=file_id(file.h,false);LARGE_INTEGER size{};if(!GetFileSizeEx(file.h,&size)||size.QuadPart<64||size.QuadPart>512*1024)throw std::runtime_error("worker size");
 Bytes b(size_t(size.QuadPart));DWORD n=0;if(!ReadFile(file.h,b.data(),DWORD(b.size()),&n,nullptr)||n!=b.size())throw std::runtime_error("read worker");
 auto digest=sha(b);if(std::memcmp(&digest,kWorkerSha,32))throw std::runtime_error("worker hash");
 return {std::move(dir),std::move(file),std::move(path),id,digest};
}
inline bool verify_image(HANDLE process,Worker const& worker){
 try{wchar_t b[32768]{};DWORD n=32768;if(!QueryFullProcessImageNameW(process,0,b,&n)||!n||n>=32768)return false;
  auto h=WinHandle(CreateFileW(b,FILE_READ_ATTRIBUTES,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,nullptr));
  return h&&same(file_id(h.h,false),worker.id)&&final_path(h.h)==worker.path;
 }catch(...){return false;}
}
struct Review{Token token;Kind kind;std::wstring executable,arg,cwd;Hash executable_hash;Id root;uint64_t deadline_ms;};
struct Pending{Review review;Worker worker;std::unique_ptr<Root> root;};
enum class Status{denied,cancelled,started,pending,success,nonzero,timeout,output_limit,failed,quarantined};
struct Result{Status status=Status::denied;std::optional<DWORD> exit;uint64_t ms=0;std::string out,err;};
struct Active{std::unique_ptr<Pending> plan;WinHandle job,process,out,err;bool assigned=false;uint64_t start=0,deadline=0;std::string stdout_text,stderr_text;std::optional<Status> stopping;};
inline bool job_empty(Active const& a){
 if(!a.assigned)return true;JOBOBJECT_BASIC_ACCOUNTING_INFORMATION i{};return QueryInformationJobObject(a.job.h,JobObjectBasicAccountingInformation,&i,sizeof i,nullptr)&&i.ActiveProcesses==0;
}
inline std::pair<WinHandle,WinHandle> pipes(){
 SECURITY_ATTRIBUTES sa{sizeof sa,nullptr,TRUE};HANDLE r=nullptr,w=nullptr;
 if(!CreatePipe(&r,&w,&sa,4096))throw std::runtime_error("pipe");
 WinHandle read(r),write(w);if(!SetHandleInformation(read.h,HANDLE_FLAG_INHERIT,0))throw std::runtime_error("pipe inherit");return {std::move(read),std::move(write)};
}
struct Attr{
 std::vector<uint8_t> mem;LPPROC_THREAD_ATTRIBUTE_LIST p=nullptr;
 Attr(){SIZE_T n=0;InitializeProcThreadAttributeList(nullptr,1,0,&n);if(!n||n>65536)throw std::runtime_error("attrs");mem.resize(n);p=reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(mem.data());if(!InitializeProcThreadAttributeList(p,1,0,&n))throw std::runtime_error("attrs");}
 ~Attr(){if(p)DeleteProcThreadAttributeList(p);}
 Attr(Attr const&)=delete;Attr& operator=(Attr const&)=delete;
};
inline int drain(HANDLE pipe,std::string& out,bool& eof){
 eof=false;for(int i=0;i<8;i++){
  DWORD avail=0;if(!PeekNamedPipe(pipe,nullptr,0,nullptr,&avail,nullptr)){if(GetLastError()==ERROR_BROKEN_PIPE){eof=true;return 0;}return -1;}
  if(!avail)return 0;
  if(avail>2048-out.size())return 1;
  char b[2048];DWORD got=0;if(!ReadFile(pipe,b,avail,&got,nullptr)||!got||got>avail)return -1;
  out.append(b,got);
 }return 0;
}
// UI-only owner thread; call poll in bounded event-loop slices. No model or
// renderer path/argv/handles. Output remains local, never automatically sent.
class Runner{
 ReadApi api_;serviceprobe_ServiceState& state_;uint64_t owner_;DWORD thread_;uint64_t serial_=0;
 std::unique_ptr<Pending> pending_;std::unique_ptr<Active> active_;bool closed_=false;
 bool owner(uint64_t o)const{return !closed_&&o==owner_&&thread_==GetCurrentThreadId();}
 bool advance(uint64_t o,uint64_t now){
  if(!owner(o)||dotty_service_tick(&state_,o,thread_,now)!=1||blood_last_trap_code()!=0)return false;
  if(pending_&&(pending_->review.token.generation!=state_.generation||now>pending_->review.token.expiry||state_.picker.serial||state_.output.serial))pending_.reset();
  if(active_&&active_->plan->review.token.generation!=state_.generation)active_->stopping=Status::cancelled;
  return true;
 }
 Result finish(Status status,std::optional<DWORD> code={}){
  auto& a=*active_;Result r{status,code,GetTickCount64()-a.start,std::move(a.stdout_text),std::move(a.stderr_text)};
  // Control chars sanitized before display; raw data stays local.
  for(auto p:{&r.out,&r.err})for(char& c:*p){auto v=uint8_t(c);if(v<32&&v!=9&&v!=10&&v!=13)c=' ';}
  active_.reset();return r;
 }
 Result stop(Status status){
  if(!active_)return {Status::denied};
  auto& a=*active_;if(!a.stopping)a.stopping=status;
  if(a.assigned){if(!job_empty(a)&&!TerminateJobObject(a.job.h,1))return {Status::quarantined};}
  else if(WaitForSingleObject(a.process.h,0)!=WAIT_OBJECT_0&&!TerminateProcess(a.process.h,1))return {Status::quarantined};
  uint64_t deadline=GetTickCount64()+1000;
  if(WaitForSingleObject(a.process.h,1000)!=WAIT_OBJECT_0)return {Status::quarantined};
  while(!job_empty(a)&&GetTickCount64()<deadline)Sleep(1);
  if(!job_empty(a))return {Status::quarantined};
  bool eof=false;drain(a.out.h,a.stdout_text,eof);drain(a.err.h,a.stderr_text,eof);
  return finish(*a.stopping);
 }
 public:
 Runner(ReadApi api,serviceprobe_ServiceState& state,uint64_t owner):api_(api),state_(state),owner_(owner),thread_(GetCurrentThreadId()){}
 ~Runner(){if(active_){if(active_->assigned)TerminateJobObject(active_->job.h,1);else TerminateProcess(active_->process.h,1);WaitForSingleObject(active_->process.h,1000);}}
 Runner(Runner const&)=delete;Runner& operator=(Runner const&)=delete;
 bool busy()const{return pending_||active_;}
 std::optional<Review> prepare(uint64_t o,uint64_t now,std::wstring selected,Kind kind,bool trusted_selection,uint64_t a,uint64_t b){
  if(!advance(o,now)||busy()||!trusted_selection||state_.picker.serial||state_.output.serial||(!a&&!b)||serial_==UINT64_MAX||now>UINT64_MAX-120000)return {};
  try{
   auto arg=std::wstring(argument(kind));auto root=std::make_unique<Root>(api_,selected);auto id=root->id();auto worker=pinned_worker();
   Review review{{state_.generation,++serial_,a,b,now+120000},kind,worker.path,arg,selected,worker.digest,id,kind==Kind::timeout?600ull:12000ull};
   pending_=std::make_unique<Pending>(Pending{review,std::move(worker),std::move(root)});return review;
  }catch(...){return {};}
 }
 Result approve(uint64_t o,uint64_t now,Token t,bool accepted){
  if(!advance(o,now)||!pending_||!(pending_->review.token==t))return {Status::denied};
  auto p=std::move(pending_);if(!accepted)return {Status::cancelled};
  try{
   auto& r=p->review;Root fresh(api_,r.cwd);if(!same(fresh.id(),r.root)||!same(p->root->id(),r.root))return {Status::denied};
   auto worker=pinned_worker();if(!same(worker.id,p->worker.id)||!same(worker.digest,r.executable_hash)||worker.path!=r.executable)return {Status::denied};
   auto [outread,outwrite]=pipes();auto [errread,errwrite]=pipes();SECURITY_ATTRIBUTES sa{sizeof sa,nullptr,TRUE};
   WinHandle in(CreateFileW(L"NUL",GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,&sa,OPEN_EXISTING,0,nullptr));
   WinHandle job(CreateJobObjectW(nullptr,nullptr));if(!in||!job)throw std::runtime_error("job");
   JOBOBJECT_EXTENDED_LIMIT_INFORMATION lim{};lim.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE|JOB_OBJECT_LIMIT_ACTIVE_PROCESS|JOB_OBJECT_LIMIT_PROCESS_MEMORY;
   lim.BasicLimitInformation.ActiveProcessLimit=2;lim.ProcessMemoryLimit=128*1024*1024;
   if(!SetInformationJobObject(job.h,JobObjectExtendedLimitInformation,&lim,sizeof lim))throw std::runtime_error("job limits");
   JOBOBJECT_EXTENDED_LIMIT_INFORMATION verified{};if(!QueryInformationJobObject(job.h,JobObjectExtendedLimitInformation,&verified,sizeof verified,nullptr)||(verified.BasicLimitInformation.LimitFlags&lim.BasicLimitInformation.LimitFlags)!=lim.BasicLimitInformation.LimitFlags||verified.BasicLimitInformation.ActiveProcessLimit!=2)throw std::runtime_error("job verify");
   Attr attr;HANDLE only[]={in.h,outwrite.h,errwrite.h};if(!UpdateProcThreadAttribute(attr.p,0,PROC_THREAD_ATTRIBUTE_HANDLE_LIST,only,sizeof only,nullptr,nullptr))throw std::runtime_error("inherit");
   STARTUPINFOEXW si{};si.StartupInfo.cb=sizeof si;si.StartupInfo.dwFlags=STARTF_USESTDHANDLES|STARTF_USESHOWWINDOW;si.StartupInfo.wShowWindow=SW_HIDE;si.StartupInfo.hStdInput=in.h;si.StartupInfo.hStdOutput=outwrite.h;si.StartupInfo.hStdError=errwrite.h;si.lpAttributeList=attr.p;
   wchar_t windows[MAX_PATH]{};auto n=GetWindowsDirectoryW(windows,MAX_PATH);if(!n||n>=MAX_PATH)throw std::runtime_error("SystemRoot");
   std::wstring env=L"SystemRoot="+std::wstring(windows);env.push_back(0);env.push_back(0);
   std::wstring cmd=L"\""+r.executable+L"\" "+r.arg;PROCESS_INFORMATION pi{};
   auto active=std::make_unique<Active>();active->plan=std::move(p);active->job=std::move(job);active->out=std::move(outread);active->err=std::move(errread);active->start=GetTickCount64();active->deadline=active->start+r.deadline_ms;
   if(!CreateProcessW(r.executable.c_str(),cmd.data(),nullptr,nullptr,TRUE,CREATE_NO_WINDOW|CREATE_SUSPENDED|EXTENDED_STARTUPINFO_PRESENT|CREATE_UNICODE_ENVIRONMENT,env.data(),r.cwd.c_str(),&si.StartupInfo,&pi))return {Status::failed};
   active->process=WinHandle(pi.hProcess);auto th=WinHandle(pi.hThread);
   active_=std::move(active);outwrite={};errwrite={};in={};
   if(!AssignProcessToJobObject(active_->job.h,active_->process.h))return stop(Status::failed);
   active_->assigned=true;BOOL member=FALSE;
   if(!IsProcessInJob(active_->process.h,active_->job.h,&member)||!member||!verify_image(active_->process.h,active_->plan->worker))return stop(Status::failed);
   Root check(api_,r.cwd);if(!same(check.id(),r.root)||!same(active_->plan->root->id(),r.root))return stop(Status::failed);
   if(ResumeThread(th.h)==DWORD(-1))return stop(Status::failed);return {Status::started};
  }catch(...){if(active_)return stop(Status::failed);return {Status::failed};}
 }
 Result poll(uint64_t o,uint64_t now,uint32_t wait=0){
  if(!advance(o,now)||!active_||wait>20)return {Status::denied};
  auto& a=*active_;if(a.stopping)return stop(*a.stopping);if(GetTickCount64()>=a.deadline)return stop(Status::timeout);
  bool eo=false,ee=false;int x=drain(a.out.h,a.stdout_text,eo),y=drain(a.err.h,a.stderr_text,ee);
  if(x||y)return stop(x>0||y>0?Status::output_limit:Status::failed);
  auto w=WaitForSingleObject(a.process.h,wait);if(w==WAIT_TIMEOUT)return {Status::pending};if(w!=WAIT_OBJECT_0)return stop(Status::failed);
  if(!job_empty(a))return {Status::pending};
  x=drain(a.out.h,a.stdout_text,eo);y=drain(a.err.h,a.stderr_text,ee);
  if(x||y||!eo||!ee)return stop(x>0||y>0?Status::output_limit:Status::failed);
  DWORD code=0;if(!GetExitCodeProcess(a.process.h,&code))return stop(Status::failed);
  return finish(code?Status::nonzero:Status::success,code);
 }
 Result cancel(uint64_t o,uint64_t now,Token token){
  if(!advance(o,now))return {Status::denied};
  if(pending_&&pending_->review.token==token){pending_.reset();return {Status::cancelled};}
  if(!active_||!(active_->plan->review.token==token))return {Status::denied};return stop(Status::cancelled);
 }
};
}
