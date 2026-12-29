// Include within dotty_preview after existing Frame declaration. Separate
// connected atlas; never changes old Store/index or old phase0/hover keys.
#pragma once
// Include generated binding header before namespace dotty_preview.
struct ConnectedRecord {std::string_view id;unsigned dpi{},ms{},width{},height{};};
class ConnectedFrameSet {
public:
 struct Slot {PreviewKey key{};std::unique_ptr<Frame> frame;};
private:
 fs::path directory_;std::array<Slot,3> slots_;unsigned dpi_{};bool prepared_{};
 static constexpr std::array<unsigned,3> phases{0,700,1400};
 static std::string_view expected(std::string_view n){if(n=="manifest.json")return dotty_connected_current::manifestSha;for(auto const& f:dotty_connected_current::files)if(f.name==n)return f.sha;return {};}
 static bool singleLinkFile(fs::path const& p){if(!regularNoLink(p,false))return false;HANDLE h=CreateFileW(p.c_str(),FILE_READ_ATTRIBUTES,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL|FILE_FLAG_OPEN_REPARSE_POINT,nullptr);if(h==INVALID_HANDLE_VALUE)return false;BY_HANDLE_FILE_INFORMATION i{};bool ok=GetFileInformationByHandle(h,&i)&&i.nNumberOfLinks==1&&!(i.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT)&&!(i.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY);CloseHandle(h);return ok;}
 static std::vector<uint8_t> read(fs::path const& dir,std::string_view n){auto want=expected(n);if(want.size()!=64||n.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789-.")!=std::string_view::npos||n.find("..")!=std::string_view::npos||!regularNoLink(dir,true))throw std::runtime_error("connected asset key");auto path=dir/fs::path(n);HANDLE raw=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL|FILE_FLAG_OPEN_REPARSE_POINT,nullptr);if(raw==INVALID_HANDLE_VALUE)throw std::runtime_error("connected asset open");struct Pin{HANDLE h;~Pin(){CloseHandle(h);}} pin{raw};BY_HANDLE_FILE_INFORMATION info{};LARGE_INTEGER len{};if(!GetFileInformationByHandle(raw,&info)||info.nNumberOfLinks!=1||(info.dwFileAttributes&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DIRECTORY))||!GetFileSizeEx(raw,&len)||len.QuadPart<=0||len.QuadPart>2*1024*1024)throw std::runtime_error("connected asset identity/size");std::vector<uint8_t> data(static_cast<size_t>(len.QuadPart));DWORD actual=0;uint8_t extra=0;if(!ReadFile(raw,data.data(),DWORD(data.size()),&actual,nullptr)||actual!=data.size()||!ReadFile(raw,&extra,1,&actual,nullptr)||actual||hash(data)!=want)throw std::runtime_error("connected asset hash");return data;}
 static bool closed(fs::path const& dir){if(dotty_connected_current::files.size()!=24||dotty_connected_current::records.size()!=6||dotty_connected_current::manifestSha.size()!=64||!dotty_connected_current::visualToken||dotty_connected_current::visualToken==dotty_connected_current::timingToken)return false;if(!regularNoLink(dir,true))return false;unsigned count=0;for(auto const& e:fs::directory_iterator(dir)){auto n=e.path().filename().string();if(expected(n).empty()||!singleLinkFile(e.path())||++count>25)return false;(void)read(dir,n);}return count==25;}
 static std::unique_ptr<Frame> render(fs::path const& dir,ConnectedRecord const& r){
  if(r.dpi!=96&&r.dpi!=144)return {};Size dim{int(r.width),int(r.height)};if((r.dpi==96&&(dim.w!=194||dim.h!=261))||(r.dpi==144&&(dim.w!=291||dim.h!=392)))return {};size_t n=0;if(!layoutBytes(dim,n))return {};
  auto id=std::string(r.id);auto scene=read(dir,id+".scene.pbgra"),hud=read(dir,id+".hud.pbgra"),alpha=read(dir,id+".alpha"),dom=read(dir,id+".dom");if(scene.size()!=n||hud.size()!=n||alpha.size()!=n||dom.size()!=n/4||std::any_of(hud.begin(),hud.end(),[](auto v){return v!=0;}))return {};
  auto f=std::make_unique<Frame>();f->prem.resize(n);f->mask.resize(n/4);f->interactive.resize(n);
  if(dotty_dynamic_compose(scene.data(),n,hud.data(),n,f->prem.data(),n)!=n)return {};for(size_t j=0;j<n;j+=4)if(f->prem[j+3]!=alpha[j+3])return {};
  if(dotty_hit_gate(dom.data(),dom.size(),alpha.data(),n,f->mask.data(),f->mask.size())!=n/4||blood_last_trap_code()!=0)return {};
  if(std::none_of(f->mask.begin(),f->mask.end(),[](auto v){return v==1;})||std::any_of(f->mask.begin(),f->mask.end(),[](auto v){return v>1;}))return {};
  std::vector<uint8_t> visual(n);if(!splitPremultiplied(f->prem,f->mask,visual,f->interactive)||!f->visualDib.create(dim)||!f->inputDib.create(dim)||!f->visualDib.uploadPremultiplied(visual)||!f->inputDib.uploadPremultiplied(f->interactive))return {};
  return f;
 }
 bool prepareUnchecked(fs::path const& dir,unsigned dpi){try{if(prepared_||!closed(dir)||(dpi!=96&&dpi!=144))return false;std::array<Slot,3> next;for(size_t i=0;i<phases.size();++i){auto ms=phases[i];std::optional<ConnectedRecord> record;for(auto const& r:dotty_connected_current::records)if(r.dpi==dpi&&r.ms==ms){if(record)return false;record=ConnectedRecord{r.id,r.dpi,r.ms,r.width,r.height};}if(!record)return false;auto rendered=render(dir,*record);if(!rendered)return false;next[i]={{0,0,135,dpi,6,0,ms,dotty_connected_current::visualToken},std::move(rendered)};}slots_=std::move(next);directory_=dir;dpi_=dpi;prepared_=true;return true;}catch(...){return false;}}
public:
 bool prepare(fs::path const& dir,unsigned dpi){return dotty_connected_current::productionEnabled&&prepareUnchecked(dir,dpi);}
#ifdef DOTTY_CONNECTED_SOURCE_FIXTURE
 bool fixturePrepare(fs::path const& dir,unsigned dpi){return prepareUnchecked(dir,dpi);}
#endif
 bool ready()const{return prepared_;}unsigned dpi()const{return dpi_;}
 std::optional<PreviewKey> key(unsigned ms)const{if(!prepared_)return {};for(auto const& s:slots_)if(s.key.elapsed==ms)return s.key;return {};}
 std::unique_ptr<Frame> take(PreviewKey k){if(!prepared_)return {};for(auto& s:slots_)if(s.key==k)return std::move(s.frame);return {};}
 bool put(PreviewKey k,std::unique_ptr<Frame>& f){if(!prepared_||!f)return false;for(auto& s:slots_)if(s.key==k&&!s.frame){s.frame=std::move(f);return true;}return false;}
};
