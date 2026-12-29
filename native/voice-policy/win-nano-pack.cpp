// Actual Windows read-only pack verifier, COMPILE ONLY in this checkpoint.
// This object is never linked to or run by the synthetic fixture.
#define NOMINMAX
#include <windows.h>
#include <bcrypt.h>
#include <shlobj.h>
#include <cstring>
#include <string>
#include "voice-host.hpp"
namespace dotty_voice_host::win {
class Handle {
    HANDLE h_=INVALID_HANDLE_VALUE;
public:
    Handle()=default;explicit Handle(HANDLE h):h_(h){}~Handle(){if(valid())CloseHandle(h_);}
    Handle(const Handle&)=delete;Handle& operator=(const Handle&)=delete;
    Handle(Handle&& h) noexcept:h_(std::exchange(h.h_,INVALID_HANDLE_VALUE)){}
    Handle& operator=(Handle&& h) noexcept{if(this!=&h){if(valid())CloseHandle(h_);h_=std::exchange(h.h_,INVALID_HANDLE_VALUE);}return *this;}
    bool valid()const{return h_!=INVALID_HANDLE_VALUE&&h_!=nullptr;}HANDLE get()const{return h_;}
};
struct Algorithm { BCRYPT_ALG_HANDLE h{};~Algorithm(){if(h)BCryptCloseAlgorithmProvider(h,0);} };
struct Hash { BCRYPT_HASH_HANDLE h{};~Hash(){if(h)BCryptDestroyHash(h);} };
struct Find { HANDLE h{INVALID_HANDLE_VALUE};~Find(){if(h!=INVALID_HANDLE_VALUE)FindClose(h);} };
inline std::wstring widen_ascii(std::string_view x){std::wstring y;for(auto c:x)y.push_back(static_cast<unsigned char>(c));return y;}
inline bool exact_path(HANDLE h,const std::wstring& expected){
    const DWORD n=GetFinalPathNameByHandleW(h,nullptr,0,FILE_NAME_NORMALIZED|VOLUME_NAME_DOS);if(!n||n>32767)return false;
    std::wstring value(n,L'\0');const DWORD got=GetFinalPathNameByHandleW(h,value.data(),n,FILE_NAME_NORMALIZED|VOLUME_NAME_DOS);if(!got||got>=n)return false;value.resize(got);
    // Only local drive-rooted known folder, no UNC or device/relative aliases.
    if(expected.size()<3||expected[1]!=L':'||expected[2]!=L'\\')return false;
    const auto full=L"\\\\?\\"+expected;return CompareStringOrdinal(value.c_str(),-1,full.c_str(),-1,TRUE)==CSTR_EQUAL;
}
inline std::optional<Identity> id_of(HANDLE h){FILE_ID_INFO i{};if(!GetFileInformationByHandleEx(h,FileIdInfo,&i,sizeof i))return std::nullopt;Identity id{};id.words[0]=i.VolumeSerialNumber;static_assert(sizeof(i.FileId.Identifier)==16);std::memcpy(id.words.data()+1,i.FileId.Identifier,16);if(id==Identity{})return std::nullopt;return id;}
inline bool valid_type(HANDLE h,bool directory,std::uint64_t* bytes=nullptr){
    FILE_ATTRIBUTE_TAG_INFO a{};FILE_STANDARD_INFO s{};
    if(!GetFileInformationByHandleEx(h,FileAttributeTagInfo,&a,sizeof a)||!GetFileInformationByHandleEx(h,FileStandardInfo,&s,sizeof s))return false;
    if(a.FileAttributes&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DEVICE)||s.DeletePending||!!s.Directory!=directory)return false;
    if(!directory){if(s.NumberOfLinks!=1||s.EndOfFile.QuadPart<=0||s.EndOfFile.QuadPart>64000000)return false;if(bytes)*bytes=static_cast<std::uint64_t>(s.EndOfFile.QuadPart);}
    return true;
}
inline Handle open_pinned(const std::wstring& p,bool directory){
    if(p.size()>32760)return {};
    Handle h(CreateFileW(p.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT|(directory?FILE_FLAG_BACKUP_SEMANTICS:FILE_FLAG_SEQUENTIAL_SCAN),nullptr));
    if(!h.valid()||!valid_type(h.get(),directory)||!exact_path(h.get(),p))return {};
    return h;
}
inline bool digest_matches(HANDLE file,std::uint64_t bytes,std::string_view expected){
    LARGE_INTEGER zero{};if(!SetFilePointerEx(file,zero,nullptr,FILE_BEGIN))return false;
    Algorithm a;if(BCryptOpenAlgorithmProvider(&a.h,BCRYPT_SHA256_ALGORITHM,nullptr,0)<0)return false;
    DWORD len=0,read=0;if(BCryptGetProperty(a.h,BCRYPT_OBJECT_LENGTH,reinterpret_cast<PUCHAR>(&len),sizeof len,&read,0)<0||read!=sizeof len||!len||len>1048576)return false;
    std::vector<std::uint8_t> work(len);Hash hash;if(BCryptCreateHash(a.h,&hash.h,work.data(),len,nullptr,0,0)<0)return false;
    std::array<std::uint8_t,65536> chunk{};std::uint64_t consumed=0;
    while(consumed<bytes){const auto want=static_cast<DWORD>((bytes-consumed<chunk.size())?bytes-consumed:chunk.size());DWORD got=0;
        if(!ReadFile(file,chunk.data(),want,&got,nullptr)||!got||got>want||BCryptHashData(hash.h,chunk.data(),got,0)<0)return false;consumed+=got;}
    DWORD extra=0;if(!ReadFile(file,chunk.data(),1,&extra,nullptr)||extra)return false;
    std::array<std::uint8_t,32> out{};if(BCryptFinishHash(hash.h,out.data(),static_cast<ULONG>(out.size()),0)<0||expected.size()!=64)return false;
    static constexpr char hex[]="0123456789abcdef";for(std::size_t i=0;i<out.size();++i)if(expected[2*i]!=hex[out[i]>>4]||expected[2*i+1]!=hex[out[i]&15])return false;
    return true;
}
inline bool exact_entries(const std::wstring& path){
    WIN32_FIND_DATAW data{};Find f;f.h=FindFirstFileW((path+L"\\*").c_str(),&data);if(f.h==INVALID_HANDLE_VALUE)return false;
    std::array<bool,6> seen{};unsigned count=0;
    do{const std::wstring_view name(data.cFileName);if(name==L"."||name==L"..")continue;
        if(data.dwFileAttributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DEVICE)||++count>6)return false;
        bool found=false;for(std::size_t i=0;i<6;++i)if(name==widen_ascii(names[i])){if(seen[i])return false;seen[i]=true;found=true;break;}if(!found)return false;
    }while(FindNextFileW(f.h,&data));return GetLastError()==ERROR_NO_MORE_FILES&&count==6;
}
class WinPinnedNano final:public PinnedNano {
    std::array<std::wstring,4> dirs_{};std::array<Handle,4> dh_{};std::array<Handle,6> fh_{};Identity dir_id_{};std::array<Identity,6> ids_{};
    WinPinnedNano()=default;
public:
    // Internal privileged factory ONLY. Caller checks real audio gate, local
    // gesture/auto opt-in and generation before opening anything. No paths or
    // filenames supplied by WebView, assistant content or command strings.
    static std::unique_ptr<PinnedNano> prepare(){
        PWSTR raw=nullptr;const HRESULT hr=SHGetKnownFolderPath(FOLDERID_LocalAppData,0,nullptr,&raw);
        if(FAILED(hr)||!raw){if(raw)CoTaskMemFree(raw);return {};}
        auto p=std::unique_ptr<WinPinnedNano>(new WinPinnedNano);p->dirs_[0]=raw;CoTaskMemFree(raw);
        if(p->dirs_[0].size()<3||p->dirs_[0].size()>32000||p->dirs_[0].back()==L'\\')return {};
        p->dirs_[1]=p->dirs_[0]+L"\\Dotty";p->dirs_[2]=p->dirs_[1]+L"\\voices";p->dirs_[3]=p->dirs_[2]+L"\\nano-de-v1";
        for(std::size_t i=0;i<4;++i){p->dh_[i]=open_pinned(p->dirs_[i],true);if(!p->dh_[i].valid())return {};}
        const auto dir=id_of(p->dh_[3].get());if(!dir||!exact_entries(p->dirs_[3]))return {};p->dir_id_=*dir;
        for(std::size_t i=0;i<6;++i){p->fh_[i]=open_pinned(p->dirs_[3]+L"\\"+widen_ascii(names[i]),false);if(!p->fh_[i].valid())return {};const auto id=id_of(p->fh_[i].get());if(!id)return {};p->ids_[i]=*id;}
        if(!pack_valid(p->revalidate()))return {};return p;
    }
    PackEvidence revalidate() const override {
        PackEvidence p{};for(std::size_t i=0;i<4;++i)if(!dh_[i].valid()||!valid_type(dh_[i].get(),true)||!exact_path(dh_[i].get(),dirs_[i]))return {};
        const auto d=id_of(dh_[3].get());if(!d||*d!=dir_id_||!exact_entries(dirs_[3]))return {};
        p.directory=*d;p.entries=6;p.exact_app_root=p.directory_pinned=p.non_redirected=true;
        for(std::size_t i=0;i<6;++i){const auto& f=fh_[i];if(!f.valid())return {};const auto id=id_of(f.get());std::uint64_t size=0;
            if(!id||*id!=ids_[i]||!valid_type(f.get(),false,&size)||!exact_path(f.get(),dirs_[3]+L"\\"+widen_ascii(names[i]))||!digest_matches(f.get(),size,hashes[i]))return {};
            const auto final=id_of(f.get());std::uint64_t final_size=0;if(!final||*final!=*id||!valid_type(f.get(),false,&final_size)||size!=final_size)return {};
            p.files[i]={names[i],hashes[i],*id,size,true,true,true};
        }
        if(!exact_entries(dirs_[3]))return {};return p;
    }
};
// Deliberately compile-only: no launcher, no model initialization, no device.
// Production must combine returned pin with exact generation and fixed sibling
// render-only worker (restricted inherited handles/load policy, job kill/reap).
std::unique_ptr<PinnedNano> prepare_known_nano_pack(){return WinPinnedNano::prepare();}
}
