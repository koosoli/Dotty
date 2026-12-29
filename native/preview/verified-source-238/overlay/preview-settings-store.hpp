#pragma once
// Privileged native preview private-store reference. No Windows profile lookup,
// browser/pin access or UI. Trusted app-owned parent path is supplied by host.
#include "settings-store.hpp"
#include <functional>
namespace dotty_preview_settings {
using namespace dotty_settings;
using dotty_batch::AtomicApi;
using dotty_batch::Handle;
using dotty_batch::units;
using dotty_batch::idbytes;
using dotty_export::Id;
using dotty_export::Bytes;
using dotty_export::put64;
using dotty_export::putstr;
using dotty_export::sha;
using dotty_export::same;
struct PrivateApi{
 uint64_t(*open)(const uint16_t*,size_t);
 void(*close)(uint64_t);
 uint32_t(*identity)(uint64_t,uint8_t*,size_t);
 uint32_t(*probe)(uint64_t,const uint16_t*,size_t,const uint8_t*,size_t,uint64_t*,uint32_t,uint32_t);
 uint32_t(*lock)(uint64_t,const uint16_t*,size_t,const uint8_t*,size_t,uint64_t,const uint8_t*,size_t,uint64_t*,uint32_t);
 uint32_t(*list)(uint64_t,const uint16_t*,size_t,const uint8_t*,size_t,uint64_t,const uint8_t*,size_t,uint64_t,uint64_t*,size_t,uint32_t*,uint32_t*);
 uint32_t(*read)(uint64_t,const uint16_t*,size_t,const uint8_t*,size_t,uint64_t,const uint8_t*,size_t,uint64_t,uint64_t,uint8_t*,size_t,uint32_t*,uint8_t*,size_t);
 uint32_t(*publish)(uint64_t,const uint16_t*,size_t,const uint8_t*,size_t,uint64_t,const uint8_t*,size_t,uint64_t,uint64_t,const uint8_t*,size_t,uint32_t);
 uint32_t(*prune)(uint64_t,const uint16_t*,size_t,const uint8_t*,size_t,uint64_t,const uint8_t*,size_t,uint64_t,uint64_t,const uint8_t*,size_t,uint32_t);
};
class Owned{
 PrivateApi const* api_=nullptr;uint64_t h_=0;
 public:
 Owned()=default;Owned(PrivateApi const& a,uint64_t h):api_(&a),h_(h){}
 ~Owned(){if(h_)api_->close(h_);}
 Owned(Owned const&)=delete;Owned& operator=(Owned const&)=delete;
 Owned(Owned&& o)noexcept:api_(o.api_),h_(std::exchange(o.h_,0)){}
 Owned& operator=(Owned&& o)noexcept{if(this!=&o){if(h_)api_->close(h_);api_=o.api_;h_=std::exchange(o.h_,0);}return *this;}
 uint64_t get()const{return h_;}
 Id identity()const{Id id{};if(!h_||api_->identity(h_,reinterpret_cast<uint8_t*>(&id),sizeof id))throw std::runtime_error("private identity");return id;}
};
inline Snapshot non_sensitive(Snapshot s){
 // Only normalized preference metadata. No route, root, private instructions,
 // machine voice identifier or remembered grant. rememberMic preference is
 // not a grant and can remain as a user-visible toggle.
 s.text[2]=DOT_HOME;s.text[4].clear();s.text[5].clear();s.text[6].clear();s.boolean[21]=false;
 return s;
}
inline Snapshot migrate_non_sensitive(Text const& legacy_fixture_or_approved_input){
 // Exact legacy normalizer, route deliberately default. No automatic file
 // read or legacy discovery; caller must explicitly supply approved bounded
 // bytes. Current native preview never calls this on actual old profile.
 return non_sensitive(normalize(legacy_fixture_or_approved_input,true,DOT_HOME));
}
inline Snapshot stable_safe(Snapshot const& s){
 auto first=non_sensitive(s);
 // Existing next-start normalization may trim trailing whitespace exposed
 // by previous UTF16 truncation; settle once now for immutable canonical record.
 auto normalized_again=normalize(utf8_strict(json_bytes(first)),false,DOT_HOME);
 return non_sensitive(normalized_again);
}
inline std::string hex_sequence(uint64_t seq){
 char const* h="0123456789abcdef";std::string r(16,'0');
 for(int i=0;i<16;i++)r[i]=h[(seq>>(4*(15-i)))&15];return r;
}
inline std::string route_bytes(std::wstring_view route){
 if(route.size()>4096)throw std::runtime_error("route hint size");
 std::string out;out.reserve(route.size()*2);
 for(auto c:route){out.push_back(char(c&255));out.push_back(char(c>>8));}
 return out;
}
inline Text route_decode(std::string_view b){
 if(b.size()%2||b.size()>8192)throw std::runtime_error("route hint framing");
 Text s;for(size_t i=0;i<b.size();i+=2)s.push_back(wchar_t(uint8_t(b[i])|(uint16_t(uint8_t(b[i+1]))<<8)));return s;
}
inline std::string record_hash(uint64_t seq,std::string_view prefs,std::string_view hint){
 Bytes b;putstr(b,"Dotty.Preview.PrivateSettings.v2");put64(b,seq);put64(b,prefs.size());b.insert(b.end(),prefs.begin(),prefs.end());put64(b,hint.size());b.insert(b.end(),hint.begin(),hint.end());
 auto h=sha(b);return hex(std::span<const uint8_t>(reinterpret_cast<uint8_t const*>(&h),sizeof h));
}
struct Record{Snapshot prefs;std::optional<Text> route_hint;bool route_hint_invalid=false;};
using RouteValidator=std::function<bool(std::wstring_view)>;
inline std::string encode_record(uint64_t seq,Snapshot const& snapshot,std::optional<Text> const& hint,bool explicit_remember,RouteValidator const& validate){
 if(!seq)throw std::runtime_error("generation zero");
 auto safe=stable_safe(snapshot);auto prefs=json_bytes(safe);
 if(prefs.size()>110000)throw std::runtime_error("safe prefs bounds");
 std::string route;
 if(hint){
  if(!explicit_remember||!validate||!validate(*hint))throw std::runtime_error("route hint not explicitly allowed");
  route=route_bytes(*hint);
 }
 auto data="{\"v\":2,\"seq\":\""+hex_sequence(seq)+"\",\"sha256\":\""+record_hash(seq,prefs,route)+
     "\",\"prefs\":\""+hex(std::span<const uint8_t>(reinterpret_cast<uint8_t const*>(prefs.data()),prefs.size()))+
     "\",\"route\":\""+hex(std::span<const uint8_t>(reinterpret_cast<uint8_t const*>(route.data()),route.size()))+"\"}";
 if(data.size()>262144)throw std::runtime_error("record bounds");return data;
}
inline Record decode_record(uint64_t seq,std::string_view record,RouteValidator const& validate,bool allow_hint){
 auto o=JsonObject::Parse(utf8_strict(record));auto seq_text=o.GetNamedString(L"seq");auto seq_expected=hex_sequence(seq);
 if(o.Size()!=5||o.GetNamedNumber(L"v")!=2||std::wstring_view(seq_text.c_str(),seq_text.size())!=Text(seq_expected.begin(),seq_expected.end()))throw std::runtime_error("record schema");
 auto ph=o.GetNamedString(L"prefs"),rh=o.GetNamedString(L"route"),dh=o.GetNamedString(L"sha256");
 auto prefs=unhex(std::wstring_view(ph.c_str(),ph.size())),route=unhex(std::wstring_view(rh.c_str(),rh.size()));
 auto digest=record_hash(seq,prefs,route);
 if(std::wstring_view(dh.c_str(),dh.size())!=Text(digest.begin(),digest.end()))throw std::runtime_error("record digest");
 auto obj=JsonObject::Parse(utf8_strict(prefs));if(obj.Size()!=json_order.size())throw std::runtime_error("prefs schema");
 for(auto k:json_order)if(!obj.HasKey(hstring(k)))throw std::runtime_error("prefs field");
 auto safe=stable_safe(normalized(obj,false,DOT_HOME));
 // Reject noncanonical or protected-field content, even with recomputed hash.
 if(json_bytes(safe)!=prefs)throw std::runtime_error("unsafe snapshot");
 Record out{std::move(safe),std::nullopt};
 if(!route.empty()&&allow_hint){
  try{auto hint=route_decode(route);if(!validate||!validate(hint))out.route_hint_invalid=true;else out.route_hint=std::move(hint);}
  catch(...){out.route_hint_invalid=true;}
 }
 // Hint is metadata only; actual Connect/authorization is separate.
 return out;
}
struct Listing{std::vector<uint64_t> generations;uint32_t interrupted=0;};
enum class RecoveryStatus{empty,latest_ok,latest_corrupt,blocked};
struct Recovery{RecoveryStatus status=RecoveryStatus::blocked;uint64_t sequence=0;uint32_t interrupted=0;std::optional<Record> record;};
struct SaveResult{uint32_t gate=0;uint32_t native_status=0;uint64_t sequence=0;bool published=false;bool uncertain=false;};
class PreviewSettingsStore{
 PrivateApi a_;Text path_;Owned parent_,dir_,lock_;Id pid_{},did_{};
 uint64_t owner_;DWORD thread_;RouteValidator route_validator_;uint64_t highest_attempted_=0;
 bool local(uint64_t owner)const{return owner==owner_&&GetCurrentThreadId()==thread_;}
 std::string raw_read(uint64_t seq,Id* exact_id=nullptr)const{
  Bytes b(262144);uint32_t len=0;Id id{};
  auto code=a_.read(parent_.get(),units(path_),path_.size(),idbytes(pid_),sizeof pid_,dir_.get(),idbytes(did_),sizeof did_,lock_.get(),seq,b.data(),b.size(),&len,reinterpret_cast<uint8_t*>(&id),sizeof id);
  if(code||!len||len>b.size())throw std::runtime_error("private read refused");if(exact_id)*exact_id=id;
  return std::string(reinterpret_cast<char const*>(b.data()),len);
 }
 public:
 PreviewSettingsStore(PrivateApi a,Text trusted_app_root,uint64_t owner,bool local_storage_activation,RouteValidator validator):
  a_(a),path_(std::move(trusted_app_root)),owner_(owner),thread_(GetCurrentThreadId()),route_validator_(std::move(validator)){
  if(!owner_||!local_storage_activation||!a_.open||!a_.close||!a_.identity||!a_.probe||!a_.lock||!a_.list||!a_.read||!a_.publish||!a_.prune)throw std::runtime_error("private storage activation");
  auto h=a_.open(units(path_),path_.size());if(!h)throw std::runtime_error("app root refused");
  parent_=Owned(a_,h);pid_=parent_.identity();uint64_t d=0;
  auto code=a_.probe(parent_.get(),units(path_),path_.size(),idbytes(pid_),sizeof pid_,&d,0,0);
  if(code==1)code=a_.probe(parent_.get(),units(path_),path_.size(),idbytes(pid_),sizeof pid_,&d,1,1);
  if(code||!d)throw std::runtime_error("private namespace refused");
  dir_=Owned(a_,d);did_=dir_.identity();uint64_t l=0;
  code=a_.lock(parent_.get(),units(path_),path_.size(),idbytes(pid_),sizeof pid_,dir_.get(),idbytes(did_),sizeof did_,&l,1);
  if(code||!l)throw std::runtime_error("private writer lock refused");
  lock_=Owned(a_,l);
 }
 PreviewSettingsStore(PreviewSettingsStore const&)=delete;PreviewSettingsStore& operator=(PreviewSettingsStore const&)=delete;
 Id parent_id()const{return pid_;}
 Listing list(uint64_t owner)const{
  if(!local(owner))throw std::runtime_error("private owner");
  uint64_t seq[8]{};uint32_t count=0,stages=0;
  auto code=a_.list(parent_.get(),units(path_),path_.size(),idbytes(pid_),sizeof pid_,dir_.get(),idbytes(did_),sizeof did_,lock_.get(),seq,8,&count,&stages);
  if(code||count>8)throw std::runtime_error("private enumeration refused");
  return {std::vector<uint64_t>(seq,seq+count),stages};
 }
 Recovery recover_latest(uint64_t owner)const{
  Recovery r;Listing entries;
  try{entries=list(owner);}catch(...){return r;}
  r.interrupted=entries.interrupted;
  if(entries.generations.empty()){r.status=RecoveryStatus::empty;return r;}
  r.sequence=entries.generations.back();
  try{r.record=decode_record(r.sequence,raw_read(r.sequence),route_validator_,true);r.status=RecoveryStatus::latest_ok;}
  catch(...){r.status=RecoveryStatus::latest_corrupt;}
  return r;
 }
 Record recover_older(uint64_t owner,uint64_t seq,bool explicit_recovery)const{
  if(!local(owner)||!explicit_recovery)throw std::runtime_error("recovery requires explicit choice");
  auto entries=list(owner);
  if(entries.generations.size()<2||seq>=entries.generations.back()||std::find(entries.generations.begin(),entries.generations.end(),seq)==entries.generations.end())throw std::runtime_error("older generation unavailable");
  // Even explicitly recovered earlier benign prefs never restore route hint.
  return decode_record(seq,raw_read(seq),route_validator_,false);
 }
 private:
 SaveResult save_impl(serviceprobe_ServiceState& service,uint64_t owner,uint64_t now,Snapshot const& snapshot,std::optional<Text> const& hint,bool explicit_remember_route,bool explicit_repair){
  SaveResult r;if(!local(owner))return r;
  Listing entries;std::string data;
  try{
   entries=list(owner);if(entries.generations.size()>=8)return r;
   // Refuse to append over corrupt newest generation automatically. Explicit
   // user recovery policy/migration needed before clearing a corrupt history.
   if(!entries.generations.empty()&&!explicit_repair){
    auto latest=entries.generations.back();(void)decode_record(latest,raw_read(latest),route_validator_,true);
   }
   auto highest=entries.generations.empty()?0:entries.generations.back();
   auto seq=std::max(highest,highest_attempted_);
   if(seq==UINT64_MAX)return r;r.sequence=seq+1;
   data=encode_record(r.sequence,snapshot,hint,explicit_remember_route,route_validator_);
  }catch(...){return r;}
  r.gate=dotty_service_revise(&service,owner,thread_,now);
  if(r.gate!=1||blood_last_trap_code()!=0){r.gate=0;return r;}
  highest_attempted_=r.sequence;
  r.native_status=a_.publish(parent_.get(),units(path_),path_.size(),idbytes(pid_),sizeof pid_,dir_.get(),idbytes(did_),sizeof did_,lock_.get(),r.sequence,reinterpret_cast<uint8_t const*>(data.data()),data.size(),1);
  r.published=r.native_status==0;r.uncertain=r.native_status==9;
  return r;
 }
 public:
 SaveResult save(serviceprobe_ServiceState& service,uint64_t owner,uint64_t now,Snapshot const& snapshot,std::optional<Text> const& hint,bool explicit_remember_route){
  return save_impl(service,owner,now,snapshot,hint,explicit_remember_route,false);
 }
 SaveResult repair_from_older(serviceprobe_ServiceState& service,uint64_t owner,uint64_t now,uint64_t seq,bool explicit_recovery){
  if(!explicit_recovery||!local(owner))return {};
  try{auto recovered=recover_older(owner,seq,true);return save_impl(service,owner,now,recovered.prefs,std::nullopt,false,true);}
  catch(...){return {};}
 }
 // Explicit older recovery only; validated old nongeometry safe values and
 // trusted current geometry. Never restore an older route hint or grant.
 SaveResult repair_from_older_exact(serviceprobe_ServiceState& service,uint64_t owner,uint64_t now,uint64_t seq,Snapshot const& candidate,Snapshot const& current,bool explicit_recovery){
  if(!explicit_recovery||!local(owner))return {};
  try{auto recovered=recover_older(owner,seq,true);auto allowed=recovered.prefs;allowed.coordinates=current.coordinates;allowed.panels=current.panels;allowed.boolean[21]=false;allowed.boolean[22]=current.boolean[22];
   if(frame(stable_safe(candidate))!=frame(stable_safe(allowed)))return {};
   return save_impl(service,owner,now,candidate,std::nullopt,false,true);
  }catch(...){return {};}
 }
 bool prune_oldest(uint64_t owner,uint64_t seq,bool explicit_retention){
  if(!local(owner)||!explicit_retention)return false;
  try{
   auto entries=list(owner);if(entries.generations.size()<=3||seq!=entries.generations.front())return false;
   // Only after newest verifies, and only the exact oldest read identity.
   auto newest=entries.generations.back();(void)decode_record(newest,raw_read(newest),route_validator_,true);
   Id id{};(void)decode_record(seq,raw_read(seq,&id),route_validator_,false);
   return a_.prune(parent_.get(),units(path_),path_.size(),idbytes(pid_),sizeof pid_,dir_.get(),idbytes(did_),sizeof did_,lock_.get(),seq,idbytes(id),sizeof id,1)==0;
  }catch(...){return false;}
 }
};
}
