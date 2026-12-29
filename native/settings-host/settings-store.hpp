#pragma once
#include "native-settings.hpp"
#include "bound-batch.hpp"
namespace dotty_settings {
using dotty_batch::AtomicApi;
using dotty_batch::Handle;
using dotty_batch::open;
using dotty_batch::child;
using dotty_batch::units;
using dotty_batch::idbytes;
using dotty_export::Id;
using dotty_export::same;
using dotty_export::sha;
using dotty_export::Hash;
using ReadLeaf=uint32_t(*)(uint64_t,const uint16_t*,size_t,uint8_t*,size_t,uint32_t*);
inline std::string hex(std::span<const uint8_t> b){const char* h="0123456789abcdef";std::string s;s.reserve(b.size()*2);for(auto n:b){s.push_back(h[n>>4]);s.push_back(h[n&15]);}return s;}
inline std::string unhex(std::wstring_view s){
 if(s.size()%2||s.size()>262144)throw std::runtime_error("envelope hex bounds");
 auto digit=[](wchar_t c)->int{if(c>=L'0'&&c<=L'9')return c-L'0';if(c>=L'a'&&c<=L'f')return c-L'a'+10;return -1;};
 std::string out;out.reserve(s.size()/2);for(size_t i=0;i<s.size();i+=2){auto a=digit(s[i]),b=digit(s[i+1]);if(a<0||b<0)throw std::runtime_error("envelope hex");out.push_back(char(a*16+b));}return out;
}
inline Hash hash_bytes(std::string_view s){return sha(std::span<const uint8_t>(reinterpret_cast<uint8_t const*>(s.data()),s.size()));}
inline std::string hash_hex(std::string_view s){auto h=hash_bytes(s);return hex(std::span<const uint8_t>(reinterpret_cast<uint8_t const*>(&h),sizeof h));}
inline std::wstring generation_name(uint32_t seq){
 if(!seq)throw std::runtime_error("generation zero");
 // Synthetic fixture output namespace only; production fixed private profile
 // name must use a dedicated no-overwrite settings adapter, not workflows.
 std::wstring out=L"Dotty-2026-12-29-00000000.json";char const* h="0123456789abcdef";
 for(int i=0;i<8;i++)out[17+i]=wchar_t(h[(seq>>((7-i)*4))&15]);return out;
}
inline std::string envelope(uint32_t seq,std::string_view raw){
 if(raw.empty()||raw.size()>120000)throw std::runtime_error("generation payload bounds");
 auto payload=hex(std::span<const uint8_t>(reinterpret_cast<uint8_t const*>(raw.data()),raw.size()));
 auto value="{\"v\":1,\"seq\":"+std::to_string(seq)+",\"sha256\":\""+hash_hex(raw)+"\",\"payload\":\""+payload+"\"}";
 if(value.size()>262144)throw std::runtime_error("generation envelope bounds");return value;
}
inline std::string unwrap(uint32_t seq,std::string_view data){
 if(data.empty()||data.size()>262144)throw std::runtime_error("generation envelope bounds");
 auto o=JsonObject::Parse(utf8_strict(data));
 if(o.Size()!=4||o.GetNamedNumber(L"v")!=1||o.GetNamedNumber(L"seq")!=double(seq))throw std::runtime_error("generation schema");
 auto digest=o.GetNamedString(L"sha256"),payload=o.GetNamedString(L"payload");
 auto raw=unhex(std::wstring_view(payload.c_str(),payload.size()));
 auto expected=hash_hex(raw);
 if(raw.empty()||raw.size()>120000||std::wstring_view(digest.c_str(),digest.size())!=std::wstring(expected.begin(),expected.end()))throw std::runtime_error("generation digest");
 return raw;
}
struct StoreResult {uint32_t gate=0;uint32_t native_status=0;bool published=false;bool uncertain=false;};
class SyntheticStore{
 AtomicApi a_;ReadLeaf read_;std::wstring base_path_;Handle base_,target_;Id root_,target_id_{};
 uint64_t owner_;DWORD thread_;uint32_t highest_attempted_=0;
 std::wstring trusted_route_,trusted_output_root_;
 bool local(uint64_t owner)const{return owner==owner_&&GetCurrentThreadId()==thread_;}
 void recheck_root()const{auto again=open(a_,base_path_);if(!same(again.id(),root_))throw std::runtime_error("settings root changed");}
 void recheck_target()const{
  recheck_root();if(!target_)throw std::runtime_error("settings generation directory absent");
  auto again=child(a_,base_,base_path_,root_,1,false);
  if(!again||!same(again.id(),target_id_)||!same(target_.id(),target_id_))throw std::runtime_error("settings generation directory changed");
 }
 public:
 SyntheticStore(AtomicApi a,ReadLeaf read,std::wstring root,uint64_t owner,std::wstring trusted_route=std::wstring(DOT_HOME),std::wstring output_root={}):
  a_(a),read_(read),base_path_(std::move(root)),base_(open(a_,base_path_)),root_(base_.id()),owner_(owner),thread_(GetCurrentThreadId()),trusted_route_(std::move(trusted_route)),trusted_output_root_(std::move(output_root)){
  if(!read_||!owner_)throw std::runtime_error("settings host");
  target_=child(a_,base_,base_path_,root_,1,false);if(target_)target_id_=target_.id();
 }
 Id root_id()const{return root_;}
 // Settings apply is an already trusted local UI event; state revision
 // invalidates outstanding output/picker before saving. No grant from disk.
 StoreResult save(serviceprobe_ServiceState& service,uint64_t owner,uint64_t now,uint32_t seq,Snapshot const& snapshot){
  StoreResult r;
  if(!local(owner)||!seq||seq<=highest_attempted_||snapshot.boolean[21]||snapshot.text[2]!=trusted_route_||snapshot.text[6]!=trusted_output_root_)return r;
  std::string data;std::wstring name;
  try{data=envelope(seq,json_bytes(snapshot));name=generation_name(seq);recheck_root();if(target_)recheck_target();}catch(...){return r;}
  r.gate=dotty_service_revise(&service,owner,thread_,now);
  if(r.gate!=1||blood_last_trap_code()!=0){r.gate=0;return r;}
  highest_attempted_=seq; // no implicit retry, even after I/O failure
  try{
   if(!target_){target_=child(a_,base_,base_path_,root_,1,true);target_id_=target_.id();}
   r.native_status=a_.publish(base_.get(),units(base_path_),base_path_.size(),idbytes(root_),sizeof root_,target_.get(),idbytes(target_id_),sizeof target_id_,
       1,units(name),name.size(),reinterpret_cast<uint8_t const*>(data.data()),data.size(),1);
   r.published=r.native_status==0;r.uncertain=r.native_status==9;
  }catch(dotty_batch::ChildError const&e){r.native_status=e.status;}
  catch(...){r.native_status=4;}
  return r;
 }
 std::string read_exact(uint64_t owner,uint32_t seq)const{
  if(!local(owner))throw std::runtime_error("settings owner");
  recheck_target();auto name=generation_name(seq);Bytes b(262144);uint32_t n=0;
  if(read_(target_.get(),units(name),name.size(),b.data(),b.size(),&n)||!n||n>b.size())throw std::runtime_error("generation read refused");
  recheck_target();
  return unwrap(seq,std::string_view(reinterpret_cast<char const*>(b.data()),n));
 }
 Snapshot read_preview(uint64_t owner,uint32_t seq)const{
  auto raw=read_exact(owner,seq);
  // Current canonical snapshot read uses clean(), while legacy original path
  // migration is a separately approved bounded operation. Disk neither grants
  // mic nor selects target/route. Actual profile remains untouched.
  auto obj=JsonObject::Parse(utf8_strict(raw));if(obj.Size()!=json_order.size())throw std::runtime_error("snapshot schema");for(auto k:json_order)if(!obj.HasKey(hstring(k)))throw std::runtime_error("snapshot field");
  auto safe=preview_safe(normalized(obj,false,trusted_route_),trusted_route_,trusted_output_root_);frame(safe);return safe;
 }
};
}
