#define NOMINMAX
#include <windows.h>
#include <winioctl.h>
#include <array>
#include <cassert>
#include <cstddef>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <string>
namespace fs=std::filesystem;
extern "C" uint64_t dotty_official_profile_pin(const uint16_t*,size_t,const uint16_t*,size_t,uint32_t,uint8_t*,size_t,uint8_t*,size_t);
extern "C" uint32_t dotty_official_profile_validate(uint64_t,const uint8_t*,size_t,const uint8_t*,size_t);
extern "C" uint32_t dotty_official_profile_close(uint64_t);
using Id=std::array<uint8_t,24>;
const uint16_t* units(std::wstring const& s){return reinterpret_cast<const uint16_t*>(s.data());}
fs::path exedir(){wchar_t b[32768]{};auto n=GetModuleFileNameW(nullptr,b,32768);assert(n&&n<32768);return fs::path(std::wstring(b,n)).parent_path();}
uint64_t pin(fs::path const& root,fs::path const& profile,Id& ri,Id& pi){auto r=root.wstring(),p=profile.wstring();return dotty_official_profile_pin(units(r),r.size(),units(p),p.size(),1,ri.data(),ri.size(),pi.data(),pi.size());}
// Documented mount-point reparse buffer: eight-byte header, eight-byte names
// metadata, UTF-16 substitute/print strings including terminating NULs.
struct MountPointBuffer{DWORD tag;WORD length,reserved,subOffset,subLength,printOffset,printLength;WCHAR paths[2048];};
static_assert(offsetof(MountPointBuffer,paths)==16&&sizeof(WCHAR)==2);
// Both paths must already be beneath the exact fresh synthetic fixture base.
// This helper creates only a test-owned empty junction directory; no retry with
// privileges, no move/delete, no raw drive or real profile target.
bool strict_descendant(fs::path const& path,fs::path const& base){auto p=path.lexically_normal().wstring(),b=base.lexically_normal().wstring();return p.size()>b.size()+1&&p.compare(0,b.size(),b)==0&&p[b.size()]==L'\\';}
bool junction(fs::path const& link,fs::path const& target,fs::path const& base,DWORD& error){
 assert(strict_descendant(link,base)&&strict_descendant(target,base)&&link!=target&&fs::is_directory(target));
 assert(fs::create_directory(link));auto print=target.wstring(),sub=L"\\??\\"+print;assert(sub.size()+print.size()+2<=2048);
 MountPointBuffer b{};b.tag=IO_REPARSE_TAG_MOUNT_POINT;b.subOffset=0;b.subLength=WORD(sub.size()*sizeof(WCHAR));b.printOffset=WORD(b.subLength+sizeof(WCHAR));b.printLength=WORD(print.size()*sizeof(WCHAR));b.length=WORD(8+b.printOffset+b.printLength+sizeof(WCHAR));
 memcpy(b.paths,sub.data(),b.subLength);memcpy(reinterpret_cast<BYTE*>(b.paths)+b.printOffset,print.data(),b.printLength);
 auto h=CreateFileW(link.c_str(),GENERIC_WRITE|FILE_READ_ATTRIBUTES,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT|FILE_FLAG_BACKUP_SEMANTICS,nullptr);
 if(h==INVALID_HANDLE_VALUE){error=GetLastError();return false;}DWORD bytes=0;BOOL ok=DeviceIoControl(h,FSCTL_SET_REPARSE_POINT,&b,DWORD(8+b.length),nullptr,0,&bytes,nullptr);error=ok?ERROR_SUCCESS:GetLastError();
 FILE_ATTRIBUTE_TAG_INFO tag{};bool actual=ok&&GetFileInformationByHandleEx(h,FileAttributeTagInfo,&tag,sizeof tag)&&(tag.FileAttributes&FILE_ATTRIBUTE_REPARSE_POINT)&&tag.ReparseTag==IO_REPARSE_TAG_MOUNT_POINT;CloseHandle(h);if(ok&&!actual)error=ERROR_INVALID_REPARSE_DATA;return actual;
}
int main(){auto base=exedir()/L"profile-junction-fixtures";assert(fs::create_directory(base));auto parent=base/L"DottyNativePreview",root=parent/L"OfficialWebView2NamedV2",middle=root/L"EBWebView",profile=middle/L"DottyOfficial",child=profile/L"ordinary-child",aliasbase=base/L"alias-parent";assert(fs::create_directories(child)&&fs::create_directory(aliasbase));
 Id r{},p{};auto direct=pin(root,profile,r,p);assert(direct&&dotty_official_profile_validate(direct,r.data(),24,p.data(),24)==0&&dotty_official_profile_close(direct)==0);int checks=1;DWORD error=0;
 auto link=root/L"junction-test";if(!junction(link,profile,base,error)){std::cout<<"NOT VERIFIED: synthetic mount-point creation unavailable, win32="<<error<<". No privilege retry.\n";return 77;}
 assert(!pin(root,link,r,p));++checks;assert(!pin(root,link/L"ordinary-child",r,p));++checks;
 auto aliasparent=aliasbase/L"DottyNativePreview";if(!junction(aliasparent,parent,base,error)){std::cout<<"PARTIAL: direct/intermediate junction refused; ancestor fixture unavailable, win32="<<error<<".\n";return 77;}
 auto aliasroot=aliasparent/L"OfficialWebView2NamedV2";auto aliasprofile=aliasroot/L"EBWebView"/L"DottyOfficial";assert(!pin(aliasroot,aliasprofile,r,p));++checks;
 direct=pin(root,profile,r,p);assert(direct&&dotty_official_profile_validate(direct,r.data(),24,p.data(),24)==0&&dotty_official_profile_close(direct)==0);++checks;
 std::cout<<"PASS "<<checks<<" exact synthetic mount-point reparse cases: leaf, intermediate, UDF ancestor and legitimate path after refusal.\n";
}
