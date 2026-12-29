#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <filesystem>
#include <cstddef>
#include <string>
#include <vector>
#include <utility>
#include "legacy-interaction.hpp"
namespace dotty_preview::interaction {
class UniqueHandle {
 HANDLE h_{};
public:
 UniqueHandle()=default; explicit UniqueHandle(HANDLE h):h_(h){}
 UniqueHandle(UniqueHandle const&)=delete;UniqueHandle& operator=(UniqueHandle const&)=delete;
 UniqueHandle(UniqueHandle&& r)noexcept:h_(std::exchange(r.h_,nullptr)){}
 UniqueHandle& operator=(UniqueHandle&& r)noexcept{if(this!=&r){reset();h_=std::exchange(r.h_,nullptr);}return *this;}
 ~UniqueHandle(){reset();}
 void reset(HANDLE v=nullptr)noexcept{if(h_&&h_!=INVALID_HANDLE_VALUE)CloseHandle(h_);h_=v;}
 HANDLE get()const noexcept{return h_;}
 explicit operator bool()const noexcept{return h_&&h_!=INVALID_HANDLE_VALUE;}
};
// Only owner STA calls this. The launch accept bit MUST originate from the
// existing package verifier for the exact closed manifest path/hash, not a
// renderer, arbitrary local path, preference text or external message.
// Global keyboard hook NEVER starts in fixture mode.
class LegacyChordPort {
 ChordWire wire_;UniqueHandle process_,stdin_,stdout_;
 uint64_t gen_{},started_{};bool registered_{};
 void shutdownChild()noexcept{
   stdin_.reset();
   // This is the one child we created, not by process-name/PID lookup.
   if(process_&&WaitForSingleObject(process_.get(),500)==WAIT_TIMEOUT){
     TerminateProcess(process_.get(),4);WaitForSingleObject(process_.get(),500);
   }
   process_.reset();stdout_.reset();registered_=false;
 }
 ChordEvent fail()noexcept{auto r=wire_.failure(gen_);shutdownChild();return r;}
public:
 ~LegacyChordPort(){stop();}
 LegacyChordPort()=default;LegacyChordPort(LegacyChordPort const&)=delete;LegacyChordPort& operator=(LegacyChordPort const&)=delete;
 // Owner may only call this when the chosen chat preference is exactly
 // Control+Alt+Shift and no other registered shortcut/old Dotty instance owns
 // that same chord. Fixture always passes fixture=true, which cannot launch.
 bool start(std::filesystem::path const& packageRoot,bool verifiedFixedBinary,bool primary,bool ownerEnabled,bool fixture){
   stop();
   if(fixture||!primary||!ownerEnabled||!verifiedFixedBinary)return false;
   // Fixed leaf only. The package verifier also rejects reparse/hardlink
   // surprises and re-checks sha256 before passing verifiedFixedBinary.
   auto exe=packageRoot/L"dotty-chord.exe"; if(!exe.is_absolute())return false;
   if(GetFileAttributesW(exe.c_str())==INVALID_FILE_ATTRIBUTES)return false;
   SECURITY_ATTRIBUTES sa{sizeof sa,nullptr,TRUE};
   HANDLE ci{},pi{},po{},co{};
   if(!CreatePipe(&ci,&pi,&sa,128))return false;
   UniqueHandle childIn(ci),parentIn(pi);
   if(!CreatePipe(&po,&co,&sa,256))return false;
   UniqueHandle parentOut(po),childOut(co);
   if(!SetHandleInformation(parentIn.get(),HANDLE_FLAG_INHERIT,0)||!SetHandleInformation(parentOut.get(),HANDLE_FLAG_INHERIT,0))return false;
   SIZE_T cb=0;InitializeProcThreadAttributeList(nullptr,1,0,&cb);
   if(!cb||cb>65536)return false;
   std::vector<std::max_align_t> storage((cb+sizeof(std::max_align_t)-1)/sizeof(std::max_align_t));
   auto list=reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(storage.data());
   if(!InitializeProcThreadAttributeList(list,1,0,&cb))return false;
   struct Delete {LPPROC_THREAD_ATTRIBUTE_LIST list;~Delete(){DeleteProcThreadAttributeList(list);}} cleanup{list};
   HANDLE inherited[]={childIn.get(),childOut.get()};
   if(!UpdateProcThreadAttribute(list,0,PROC_THREAD_ATTRIBUTE_HANDLE_LIST,inherited,sizeof inherited,nullptr,nullptr))return false;
   STARTUPINFOEXW si{};si.StartupInfo.cb=sizeof si;si.StartupInfo.dwFlags=STARTF_USESTDHANDLES|STARTF_USESHOWWINDOW;
   si.StartupInfo.wShowWindow=SW_HIDE;si.StartupInfo.hStdInput=childIn.get();si.StartupInfo.hStdOutput=childOut.get();si.StartupInfo.hStdError=childOut.get();si.lpAttributeList=list;
   // No shell and no caller arguments. Legacy only receives EOF on stdin.
   auto command=L"\""+exe.wstring()+L"\"";
   // Match legacy child environment minimization: no app/account credentials,
   // PATH, auth or inherited per-user environment variables.
   wchar_t systemRoot[32768]{};DWORD len=GetEnvironmentVariableW(L"SystemRoot",systemRoot,32768);
   if(!len||len>=32768)return false;
   std::wstring environment=L"SystemRoot=";environment.append(systemRoot,len);environment.push_back(L'\0');environment.push_back(L'\0');
   PROCESS_INFORMATION p{};
   if(!CreateProcessW(exe.c_str(),command.data(),nullptr,nullptr,TRUE,EXTENDED_STARTUPINFO_PRESENT|CREATE_NO_WINDOW|CREATE_UNICODE_ENVIRONMENT,environment.data(),packageRoot.c_str(),&si.StartupInfo,&p))return false;
   UniqueHandle childThread(p.hThread);process_.reset(p.hProcess);stdin_=std::move(parentIn);stdout_=std::move(parentOut);
   childIn.reset();childOut.reset();gen_=wire_.start();started_=GetTickCount64();
   if(!gen_){shutdownChild();return false;}return true;
 }
 void stop()noexcept{wire_.stop();shutdownChild();}
 // Poll bounded ASCII in the owner loop. No pointer/keyboard API in host,
 // no thread sending HWND messages after destruction, no caller-selected output.
 std::vector<ChordEvent> poll(uint64_t now){
   std::vector<ChordEvent> out;if(!process_)return out;
   if(now<started_||(!registered_&&now-started_>=2000)){out.push_back(fail());return out;}
   DWORD n=0;if(!PeekNamedPipe(stdout_.get(),nullptr,0,nullptr,&n,nullptr)){
     out.push_back(fail());return out;
   }
   if(n>128){out.push_back(fail());return out;}
   if(n){
     char buf[128];DWORD read=0;
     if(!ReadFile(stdout_.get(),buf,n,&read,nullptr)||!read||read>n){out.push_back(fail());return out;}
     out=wire_.feed(gen_,std::string_view(buf,read));
     for(auto e:out){if(e==ChordEvent::registered)registered_=true;if(e==ChordEvent::conflict){shutdownChild();return out;}}
   }
   if(process_&&WaitForSingleObject(process_.get(),0)==WAIT_OBJECT_0){
     out.push_back(fail());
   }
   return out;
 }
};
}