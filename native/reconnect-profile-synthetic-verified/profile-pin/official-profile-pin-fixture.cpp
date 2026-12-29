#define NOMINMAX
#include <windows.h>
#include <array>
#include <cassert>
#include <filesystem>
#include <iostream>
#include <thread>
namespace fs=std::filesystem;
extern "C" uint64_t dotty_official_profile_pin(const uint16_t*,size_t,const uint16_t*,size_t,uint32_t,uint8_t*,size_t,uint8_t*,size_t);
extern "C" uint32_t dotty_official_profile_validate(uint64_t,const uint8_t*,size_t,const uint8_t*,size_t);
extern "C" uint32_t dotty_official_profile_close(uint64_t);
using Id=std::array<uint8_t,24>;
const uint16_t* units(std::wstring const& s){return reinterpret_cast<const uint16_t*>(s.data());}
fs::path exedir(){wchar_t b[32768]{};auto n=GetModuleFileNameW(nullptr,b,32768);assert(n&&n<32768);return fs::path(std::wstring(b,n)).parent_path();}
uint64_t pin(fs::path const& root,fs::path const& profile,Id& ri,Id& pi,uint32_t trusted=1){auto r=root.wstring(),p=profile.wstring();return dotty_official_profile_pin(units(r),r.size(),units(p),p.size(),trusted,ri.data(),ri.size(),pi.data(),pi.size());}
bool delete_access(fs::path const& p){auto h=CreateFileW(p.c_str(),DELETE|FILE_READ_ATTRIBUTES,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,OPEN_EXISTING,FILE_FLAG_BACKUP_SEMANTICS|FILE_FLAG_OPEN_REPARSE_POINT,nullptr);if(h==INVALID_HANDLE_VALUE)return false;CloseHandle(h);return true;}
int main(){auto base=exedir()/L"profile-pin-fixtures";assert(fs::create_directory(base));auto root=base/L"DottyNativePreview"/L"OfficialWebView2NamedV2",middle=root/L"EBWebView",profile=middle/L"DottyOfficial",sibling=base/L"other",sub=profile/L"ordinary-child";assert(fs::create_directories(sub)&&fs::create_directory(sibling));
 Id r{},p{};int checks=0;auto v=[&](bool ok){if(!ok)std::cerr<<"Failed check "<<(checks+1)<<" last-error "<<GetLastError()<<"\n";assert(ok);++checks;};v(!pin(root,profile,r,p,0));v(!pin(root,root,r,p));v(!pin(root,sibling,r,p));v(!pin(base,profile,r,p));v(!pin(root,middle/L".."/L"DottyOfficial",r,p));v(!pin(root,middle/L"Absent",r,p));
 auto h=pin(root,profile,r,p);v(h&&r!=p);Id duplicateRoot{},duplicateProfile{};v(!pin(root,profile,duplicateRoot,duplicateProfile));v(dotty_official_profile_validate(h,r.data(),24,p.data(),24)==0);auto bad=p;bad[0]^=1;v(dotty_official_profile_validate(h,r.data(),24,bad.data(),24)!=0);v(dotty_official_profile_validate(h,p.data(),24,r.data(),24)!=0);v(dotty_official_profile_validate(h,r.data(),23,p.data(),24)!=0);
 bool denied=false;std::thread t([&](){denied=dotty_official_profile_validate(h,r.data(),24,p.data(),24)!=0&&dotty_official_profile_close(h)!=0;});t.join();v(denied);v(dotty_official_profile_validate(h,r.data(),24,p.data(),24)==0);
 // No move/delete. Prove held chain refuses DELETE access, then release.
 v(!delete_access(root));v(!delete_access(middle));v(!delete_access(profile));v(delete_access(sub));v(dotty_official_profile_close(h)==0);v(dotty_official_profile_validate(h,r.data(),24,p.data(),24)!=0&&dotty_official_profile_close(h)!=0);v(delete_access(root)&&delete_access(middle)&&delete_access(profile));
 auto second=pin(root,profile,r,p);v(second&&second!=h&&dotty_official_profile_validate(second,r.data(),24,p.data(),24)==0);v(dotty_official_profile_validate(h,r.data(),24,p.data(),24)!=0&&dotty_official_profile_close(h)!=0);v(dotty_official_profile_close(second)==0);
 // Test-owned reparse fixture only, always within explicit fresh synthetic root.
 auto link=root/L"reparse-test";bool linkReady=CreateSymbolicLinkW(link.c_str(),profile.c_str(),SYMBOLIC_LINK_FLAG_DIRECTORY|SYMBOLIC_LINK_FLAG_ALLOW_UNPRIVILEGED_CREATE)!=FALSE;if(linkReady){v(!pin(root,link,r,p));v(!pin(root,link/L"ordinary-child",r,p));}
 std::cout<<"PASS "<<checks<<" held official directory identity checks; reparse fixture "<<(linkReady?"verified":"unavailable/NOT tested")<<"\n";
}
