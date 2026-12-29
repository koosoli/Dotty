#pragma once
// Read-only bounded diagnostics, never an authorization or command channel.
// Named memory section resides in the current Windows session, no profile/disk.
#include "navigation-diagnostic.hpp"
#include <windows.h>
#include <aclapi.h>
#include <array>
#include <cstdint>
#include <cstring>
#include <optional>
#include <string_view>
#include <vector>
namespace dotty_heartbeat {
inline constexpr wchar_t name[]=L"Local\\DottyNativePreviewDiagnostics-v2";
inline constexpr uint32_t magic=0x32485444U,version=2;
inline constexpr DWORD user_read=SECTION_QUERY|SECTION_MAP_READ|READ_CONTROL;
struct Payload {uint32_t magic_{magic},version_{version},bytes_{sizeof(Payload)},pid{};uint64_t creation{},tick{};uint32_t reason{},observer{},generation{},sequence{},unread{},age{},attempts{},success{},failed{},accepted{},rejected{},flags{},navigationReason{},webError{},httpStatus{},resumeFailure{},manualOutcome{},manualGateFailure{},signInRequired{},knownAuthPage{},blockedDestination{},blockedOrigin{},blockedProvider{},authProvider{};};
static_assert(sizeof(Payload)==128);
struct alignas(8) Wire{volatile LONG64 serial;Payload payload;};
static_assert(sizeof(Wire)==136);
inline uint64_t creation(HANDLE p){FILETIME c{},e{},k{},u{};if(!GetProcessTimes(p,&c,&e,&k,&u))return 0;return(uint64_t(c.dwHighDateTime)<<32)|c.dwLowDateTime;}
struct Security {
 std::vector<unsigned char> token;std::array<unsigned char,SECURITY_MAX_SID_SIZE> system{};std::vector<unsigned char> acl;SECURITY_DESCRIPTOR sd{};SECURITY_ATTRIBUTES sa{};PSID user{};
 bool init(){HANDLE t=nullptr;if(!OpenProcessToken(GetCurrentProcess(),TOKEN_QUERY,&t))return false;DWORD n=0;GetTokenInformation(t,TokenUser,nullptr,0,&n);if(!n||n>65536){CloseHandle(t);return false;}token.resize(n);bool ok=GetTokenInformation(t,TokenUser,token.data(),n,&n)!=0;CloseHandle(t);if(!ok)return false;user=reinterpret_cast<TOKEN_USER*>(token.data())->User.Sid;if(!IsValidSid(user))return false;DWORD sn=DWORD(system.size());if(!CreateWellKnownSid(WinLocalSystemSid,nullptr,system.data(),&sn)||EqualSid(user,system.data()))return false;
  DWORD bytes=sizeof(ACL)+2*(sizeof(ACCESS_ALLOWED_ACE)-sizeof(DWORD))+GetLengthSid(user)+GetLengthSid(system.data());acl.resize(bytes);auto a=reinterpret_cast<PACL>(acl.data());
  if(!InitializeAcl(a,bytes,ACL_REVISION)||!AddAccessAllowedAceEx(a,ACL_REVISION,0,SECTION_ALL_ACCESS,system.data())||!AddAccessAllowedAceEx(a,ACL_REVISION,0,user_read,user)||!InitializeSecurityDescriptor(&sd,SECURITY_DESCRIPTOR_REVISION)||!SetSecurityDescriptorOwner(&sd,user,FALSE)||!SetSecurityDescriptorDacl(&sd,TRUE,a,FALSE)||!SetSecurityDescriptorControl(&sd,SE_DACL_PROTECTED,SE_DACL_PROTECTED))return false;
  sa={sizeof sa,&sd,FALSE};return true;
 }
 bool verify(HANDLE h)const {PSID owner=nullptr;PACL a=nullptr;PSECURITY_DESCRIPTOR desc=nullptr;auto err=GetSecurityInfo(h,SE_KERNEL_OBJECT,OWNER_SECURITY_INFORMATION|DACL_SECURITY_INFORMATION,&owner,nullptr,&a,nullptr,&desc);if(err!=ERROR_SUCCESS||!desc){if(desc)LocalFree(desc);return false;}SECURITY_DESCRIPTOR_CONTROL control=0;DWORD rev=0;bool ok=owner&&EqualSid(owner,user)&&a&&IsValidAcl(a)&&a->AceCount==2&&GetSecurityDescriptorControl(desc,&control,&rev)&&(control&SE_DACL_PROTECTED);bool u=false,s=false;
  if(ok)for(DWORD i=0;i<2;++i){void* raw=nullptr;if(!GetAce(a,i,&raw)||!raw){ok=false;break;}auto ace=static_cast<ACCESS_ALLOWED_ACE*>(raw);auto sid=&ace->SidStart;if(ace->Header.AceType!=ACCESS_ALLOWED_ACE_TYPE||ace->Header.AceFlags||!IsValidSid(sid)){ok=false;break;}if(!u&&EqualSid(sid,user)&&ace->Mask==user_read)u=true;else if(!s&&EqualSid(sid,const_cast<unsigned char*>(system.data()))&&ace->Mask==SECTION_ALL_ACCESS)s=true;else{ok=false;break;}}
  LocalFree(desc);return ok&&u&&s;
 }
};
inline bool safe(Payload const& p,uint64_t now){return p.magic_==magic&&p.version_==version&&p.bytes_==sizeof(Payload)&&p.pid&&p.creation&&p.tick&&now>=p.tick&&now-p.tick<12000&&p.reason<=6&&p.observer<=7&&(p.flags&~15u)==0&&(!(p.flags&8u)||(p.flags&4u))&&(!(p.flags&6u)||(p.flags&1u))&&p.success<=p.attempts&&p.navigationReason<=16&&p.webError<=18&&(!p.httpStatus||(p.httpStatus>=100&&p.httpStatus<=599))&&p.resumeFailure<=4&&p.manualOutcome<=7&&p.manualGateFailure<=6&&p.signInRequired<=1&&p.knownAuthPage<=p.signInRequired&&(!(p.flags&1u)||!p.signInRequired)&&p.blockedDestination<=dotty_nav_diagnostic::destination_max&&p.blockedOrigin<=dotty_nav_diagnostic::origin_max&&p.blockedProvider<=dotty_nav_diagnostic::provider_max&&p.authProvider<=dotty_nav_diagnostic::provider_max&&((p.blockedDestination==0)==(p.blockedOrigin==0))&&(!p.blockedDestination?p.blockedProvider==0:true)&&(!p.authProvider||p.knownAuthPage);}
class Writer {HANDLE section_{};Wire* wire_{};uint64_t born_{};
 bool start_impl(wchar_t const* fixed){if(section_||!fixed)return false;Security sec;if(!sec.init())return false;SetLastError(ERROR_SUCCESS);auto h=CreateFileMappingW(INVALID_HANDLE_VALUE,&sec.sa,PAGE_READWRITE,0,sizeof(Wire),fixed);auto error=GetLastError();if(!h||error==ERROR_ALREADY_EXISTS){if(h)CloseHandle(h);return false;}if(!sec.verify(h)){CloseHandle(h);return false;}auto w=static_cast<Wire*>(MapViewOfFile(h,FILE_MAP_WRITE,0,0,sizeof(Wire)));auto born=creation(GetCurrentProcess());if(!w||!born){if(w)UnmapViewOfFile(w);CloseHandle(h);return false;}section_=h;wire_=w;born_=born;return true;}
public:
 Writer()=default;Writer(Writer const&)=delete;Writer& operator=(Writer const&)=delete;~Writer(){close();}
 bool start(){return start_impl(name);}
#ifdef DOTTY_HEARTBEAT_FIXTURE
 bool fixture_start(wchar_t const* synthetic){if(!synthetic||!std::wstring_view(synthetic).starts_with(L"Local\\DottyHeartbeatFixture-"))return false;return start_impl(synthetic);}
#endif
 bool publish(Payload p){if(!wire_)return false;p.magic_=magic;p.version_=version;p.bytes_=sizeof(Payload);p.pid=GetCurrentProcessId();p.creation=born_;p.tick=GetTickCount64();if(!safe(p,p.tick))return false;InterlockedIncrement64(&wire_->serial);MemoryBarrier();std::memcpy(&wire_->payload,&p,sizeof p);MemoryBarrier();InterlockedIncrement64(&wire_->serial);return true;}
 void close(){if(wire_){InterlockedIncrement64(&wire_->serial);MemoryBarrier();std::memset(&wire_->payload,0,sizeof(Payload));MemoryBarrier();InterlockedIncrement64(&wire_->serial);UnmapViewOfFile(wire_);wire_=nullptr;}if(section_){CloseHandle(section_);section_=nullptr;}born_=0;}
};
inline std::optional<Payload> read_impl(wchar_t const* fixed){Security sec;if(!sec.init())return{};auto h=OpenFileMappingW(FILE_MAP_READ|READ_CONTROL,FALSE,fixed);if(!h)return{};if(!sec.verify(h)){CloseHandle(h);return{};}auto w=static_cast<Wire const*>(MapViewOfFile(h,FILE_MAP_READ,0,0,sizeof(Wire)));if(!w){CloseHandle(h);return{};}std::optional<Payload> result;for(unsigned i=0;i<4;++i){auto first=w->serial;if(first<=0||(first&1))continue;MemoryBarrier();Payload p;std::memcpy(&p,&w->payload,sizeof p);MemoryBarrier();auto last=w->serial;if(first!=last||(last&1)||!safe(p,GetTickCount64()))continue;auto proc=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,FALSE,p.pid);if(!proc)break;bool current=WaitForSingleObject(proc,0)==WAIT_TIMEOUT&&creation(proc)==p.creation;CloseHandle(proc);if(current)result=p;break;}UnmapViewOfFile(w);CloseHandle(h);return result;}
inline std::optional<Payload> read(){return read_impl(name);}
#ifdef DOTTY_HEARTBEAT_FIXTURE
inline std::optional<Payload> fixture_read(wchar_t const* synthetic){if(!synthetic||!std::wstring_view(synthetic).starts_with(L"Local\\DottyHeartbeatFixture-"))return{};return read_impl(synthetic);}
#endif
}