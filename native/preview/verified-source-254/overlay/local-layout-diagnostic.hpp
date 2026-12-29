#pragma once
// Separate app-owned read-only layout status. Reuses proven current-session
// heartbeat ACL and process birth verification. No enumerating desktop/windows,
// user text, route/URL, titles, handles, screen pixels or account DOM.
#include "redacted-heartbeat.hpp"
#include <string>
namespace dotty_layout_diag{
inline constexpr wchar_t name[]=L"Local\\DottyNativePreviewLayout-v1";
inline constexpr uint32_t magic=0x31564c44u,version=1;
enum WindowFlag:uint32_t{exists=1,visible=2,minimized=4,ownsForeground=8,ownsFocus=16,hasBounds=32};
struct WindowFact{uint32_t flags{};int32_t x{},y{},w{},h{};uint32_t dpi{};};
enum HostFlag:uint32_t{localReady=1,layoutDirty=2,layoutPending=4,localClaim=8,nativeClaim=16,officialClaim=32,assetsReady=64,testArmed=128,testRunning=256};
struct Payload{uint32_t magic_{magic},version_{version},bytes_{sizeof(Payload)},pid{};uint64_t creation{},tick{};uint32_t surface{},panel{},flags{},reserved{};std::array<WindowFact,4>windows{};};
static_assert(sizeof(WindowFact)==24&&sizeof(Payload)==144);
struct alignas(8) Wire{volatile LONG64 serial;Payload payload;};
static_assert(sizeof(Wire)==152);
inline bool safe_window(WindowFact const& f){
 if(f.flags&~63u)return false;if(!(f.flags&exists))return !f.flags&&!f.x&&!f.y&&!f.w&&!f.h&&!f.dpi;
 if(!(f.flags&hasBounds))return !f.x&&!f.y&&!f.w&&!f.h&&!f.dpi;
 return f.x>=-1048576&&f.x<=1048576&&f.y>=-1048576&&f.y<=1048576&&f.w>0&&f.w<=65536&&f.h>0&&f.h<=65536&&f.dpi>=48&&f.dpi<=768;
}
inline bool safe(Payload const&p,uint64_t now){
 return p.magic_==magic&&p.version_==version&&p.bytes_==sizeof(Payload)&&p.pid&&p.creation&&p.tick&&now>=p.tick&&now-p.tick<12000&&p.surface<=5&&p.panel<=7&&!(p.flags&~511u)&&!p.reserved&&
  safe_window(p.windows[0])&&safe_window(p.windows[1])&&safe_window(p.windows[2])&&safe_window(p.windows[3]);
}
inline WindowFact own_window(HWND hwnd)noexcept{
 WindowFact p;if(!hwnd||!IsWindow(hwnd))return p;DWORD pid=0;auto thread=GetWindowThreadProcessId(hwnd,&pid);
 if(pid!=GetCurrentProcessId()||thread!=GetCurrentThreadId())return p;
 p.flags=exists;if(IsWindowVisible(hwnd))p.flags|=visible;if(IsIconic(hwnd))p.flags|=minimized;
 auto fg=GetForegroundWindow();if(fg&&(fg==hwnd||IsChild(hwnd,fg)))p.flags|=ownsForeground;
 auto focus=GetFocus();if(focus&&(focus==hwnd||IsChild(hwnd,focus)))p.flags|=ownsFocus;
 RECT r{};auto dpi=GetDpiForWindow(hwnd);if(GetWindowRect(hwnd,&r)&&dpi>=48&&dpi<=768){
  int64_t w=int64_t(r.right)-r.left,h=int64_t(r.bottom)-r.top;
  if(r.left>=-1048576&&r.left<=1048576&&r.top>=-1048576&&r.top<=1048576&&w>0&&w<=65536&&h>0&&h<=65536){p.flags|=hasBounds;p.x=r.left;p.y=r.top;p.w=int32_t(w);p.h=int32_t(h);p.dpi=dpi;}
 }
 return p;
}
inline uint32_t panel_code(std::wstring_view p)noexcept{return p==L"chat"?1:p==L"reply"?2:p==L"peek"?3:p==L"history"?4:p==L"settings"?5:p==L"brain"?6:p==L"coding"?7:0;}
class Writer{HANDLE section_{};Wire* wire_{};uint64_t born_{};
 bool start_impl(wchar_t const* fixed){if(section_||!fixed)return false;dotty_heartbeat::Security sec;if(!sec.init())return false;SetLastError(ERROR_SUCCESS);auto h=CreateFileMappingW(INVALID_HANDLE_VALUE,&sec.sa,PAGE_READWRITE,0,sizeof(Wire),fixed);auto error=GetLastError();if(!h||error==ERROR_ALREADY_EXISTS){if(h)CloseHandle(h);return false;}if(!sec.verify(h)){CloseHandle(h);return false;}auto w=static_cast<Wire*>(MapViewOfFile(h,FILE_MAP_WRITE,0,0,sizeof(Wire)));auto born=dotty_heartbeat::creation(GetCurrentProcess());if(!w||!born){if(w)UnmapViewOfFile(w);CloseHandle(h);return false;}section_=h;wire_=w;born_=born;return true;}
public:
 Writer()=default;Writer(Writer const&)=delete;Writer& operator=(Writer const&)=delete;~Writer(){close();}
 bool start(){return start_impl(name);}
#ifdef DOTTY_LAYOUT_DIAG_FIXTURE
 bool fixture_start(wchar_t const* synthetic){return synthetic&&std::wstring_view(synthetic).starts_with(L"Local\\DottyLayoutFixture-")&&start_impl(synthetic);}
#endif
 bool publish(Payload p){if(!wire_)return false;p.magic_=magic;p.version_=version;p.bytes_=sizeof(Payload);p.pid=GetCurrentProcessId();p.creation=born_;p.tick=GetTickCount64();if(!safe(p,p.tick))return false;InterlockedIncrement64(&wire_->serial);MemoryBarrier();std::memcpy(&wire_->payload,&p,sizeof p);MemoryBarrier();InterlockedIncrement64(&wire_->serial);return true;}
 void close(){if(wire_){InterlockedIncrement64(&wire_->serial);MemoryBarrier();std::memset(&wire_->payload,0,sizeof(Payload));MemoryBarrier();InterlockedIncrement64(&wire_->serial);UnmapViewOfFile(wire_);wire_=nullptr;}if(section_){CloseHandle(section_);section_=nullptr;}born_=0;}
};
inline std::optional<Payload> read_impl(wchar_t const* fixed){dotty_heartbeat::Security sec;if(!sec.init())return{};auto h=OpenFileMappingW(FILE_MAP_READ|READ_CONTROL,FALSE,fixed);if(!h)return{};if(!sec.verify(h)){CloseHandle(h);return{};}auto w=static_cast<Wire const*>(MapViewOfFile(h,FILE_MAP_READ,0,0,sizeof(Wire)));if(!w){CloseHandle(h);return{};}std::optional<Payload> result;for(unsigned i=0;i<4;++i){auto first=w->serial;if(first<=0||(first&1))continue;MemoryBarrier();Payload p;std::memcpy(&p,&w->payload,sizeof p);MemoryBarrier();auto last=w->serial;if(first!=last||(last&1)||!safe(p,GetTickCount64()))continue;auto proc=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,FALSE,p.pid);if(!proc)break;bool current=WaitForSingleObject(proc,0)==WAIT_TIMEOUT&&dotty_heartbeat::creation(proc)==p.creation;CloseHandle(proc);if(current)result=p;break;}UnmapViewOfFile(w);CloseHandle(h);return result;}
inline std::optional<Payload> read(){return read_impl(name);}
#ifdef DOTTY_LAYOUT_DIAG_FIXTURE
inline std::optional<Payload> fixture_read(wchar_t const* synthetic){if(!synthetic||!std::wstring_view(synthetic).starts_with(L"Local\\DottyLayoutFixture-"))return{};return read_impl(synthetic);}
#endif
inline std::string public_json(std::optional<Payload> const&p){
 if(!p)return "{\"available\":false}\n";
 std::string out="{\"available\":true,\"schemaVersion\":1";
 auto b=[&](char const* k,bool v){out+=",\"";out+=k;out+="\":";out+=v?"true":"false";};
 auto n=[&](char const*k,int64_t v){out+=",\"";out+=k;out+="\":";out+=std::to_string(v);};
 constexpr char const* surfaces[]={"setup","official","pendingLocal","local","native","closed"};
 constexpr char const* panels[]={"none","chat","reply","peek","history","settings","brain","coding"};
 if(p->magic_!=magic||p->version_!=version||p->bytes_!=sizeof(Payload)||p->surface>5||p->panel>7||(p->flags&~511u)||p->reserved)return "{\"available\":false}\n";
 out+=",\"surface\":\"";out+=surfaces[p->surface];out+="\",\"panel\":\"";out+=panels[p->panel];out+="\"";
 b("localReady",p->flags&localReady);b("layoutDirty",p->flags&layoutDirty);b("layoutPending",p->flags&layoutPending);b("localClaim",p->flags&localClaim);b("nativeClaim",p->flags&nativeClaim);b("officialClaim",p->flags&officialClaim);b("assetsReady",p->flags&assetsReady);b("selfTestArmed",p->flags&testArmed);b("selfTestRunning",p->flags&testRunning);
 constexpr char const* names[]={"localWindow","nativeVisual","nativeInput","setupWindow"};
 for(unsigned i=0;i<4;++i){auto const&f=p->windows[i];if(!safe_window(f))return "{\"available\":false}\n";
  out+=",\"";out+=names[i];out+="\":{\"exists\":";out+=(f.flags&exists)?"true":"false";
  b("visible",f.flags&visible);b("minimized",f.flags&minimized);b("ownsForeground",f.flags&ownsForeground);b("ownsFocus",f.flags&ownsFocus);b("hasBounds",f.flags&hasBounds);
  if(f.flags&hasBounds){n("x",f.x);n("y",f.y);n("width",f.w);n("height",f.h);n("dpi",f.dpi);}out+='}';
 }
 out+="}\n";return out;
}
inline int run_status(){auto p=read();auto out=public_json(p);auto h=GetStdHandle(STD_OUTPUT_HANDLE);if(!h||h==INVALID_HANDLE_VALUE)return p?0:3;DWORD n=0;if(!WriteFile(h,out.data(),DWORD(out.size()),&n,nullptr)||n!=out.size())return 2;return p?0:3;}
}
