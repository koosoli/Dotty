#pragma once
#include "private-settings-static.hpp"
#include "mic-coordinator.hpp"
#include <wincrypt.h>
#include <tuple>
namespace dotty_mic_storage {
using dotty_mic_host::Consent;
using dotty_mic_host::ConsentKey;
using dotty_mic_host::ReadConsent;
using dotty_mic_host::Store;
using dotty_preview_settings::PrivateApi;
using dotty_preview_settings::Owned;
using dotty_export::Id;
using dotty_export::Hash;
using dotty_export::Bytes;
using dotty_export::same;
using dotty_export::sha;
using dotty_export::put64;
using dotty_export::putid;
using dotty_batch::units;
using dotty_batch::idbytes;
using AppProbe=uint32_t(uint64_t,const uint16_t*,size_t,const uint8_t*,size_t,uint64_t*,uint32_t,uint32_t);
using AppValidate=uint32_t(uint64_t,const uint16_t*,size_t,const uint8_t*,size_t,uint64_t,const uint8_t*,size_t);
constexpr size_t MaxKeys=16,MaxPlain=32768,MaxCipher=65536;
}
extern "C" {
dotty_mic_storage::AppProbe dotty_mic_consent_root_probe;
dotty_mic_storage::AppValidate dotty_mic_consent_root_validate;
}
namespace dotty_mic_storage {
inline bool key_valid(ConsentKey const& k){
 return (k.purpose==1||k.purpose==2)&&dotty_official_permission::safe_key(k.principal)&&dotty_official_permission::safe_key(k.profile)&&dotty_official_permission::id_ok(k.selected_id);
}
inline bool key_less(ConsentKey const& a,ConsentKey const& b){return std::tie(a.purpose,a.principal,a.profile,a.selected_id)<std::tie(b.purpose,b.principal,b.profile,b.selected_id);}
inline void wipe(Bytes& b){if(!b.empty())SecureZeroMemory(b.data(),b.size());b.clear();}
struct Record{uint64_t sequence=0;bool clean=false;std::vector<ConsentKey> keys;};
inline Bytes serial(Record r){
 if(!r.sequence||r.keys.size()>MaxKeys)throw std::runtime_error("consent record");
 std::sort(r.keys.begin(),r.keys.end(),key_less);
 Bytes out{'D','M','C','1'};put64(out,r.sequence);out.push_back(r.clean?1:0);out.push_back(uint8_t(r.keys.size()));out.push_back(0);out.push_back(0);
 std::optional<ConsentKey> prior;
 for(auto const& k:r.keys){
  if(!key_valid(k)||(prior&&*prior==k))throw std::runtime_error("consent key");
  prior=k;out.push_back(uint8_t(k.purpose));
  for(auto const* s:{&k.principal,&k.profile,&k.selected_id}){
   auto len=uint16_t(s->size());out.push_back(uint8_t(len));out.push_back(uint8_t(len>>8));
   for(auto c:*s)out.push_back(uint8_t(c));
  }
 }
 if(out.size()>MaxPlain)throw std::runtime_error("consent record size");return out;
}
inline Record parse(std::span<const uint8_t> in,uint64_t expected){
 if(in.size()<16||in.size()>MaxPlain||std::memcmp(in.data(),"DMC1",4)||in[12]>1||in[13]>MaxKeys||in[14]||in[15])throw std::runtime_error("consent schema");
 uint64_t seq=0;for(int i=0;i<8;i++)seq|=uint64_t(in[4+i])<<(8*i);
 if(!seq||seq!=expected)throw std::runtime_error("consent sequence");
 Record out{seq,in[12]==1,{}};size_t p=16;
 for(uint8_t i=0;i<in[13];++i){
  if(p>=in.size())throw std::runtime_error("consent truncation");ConsentKey k;k.purpose=in[p++];
  for(auto* s:{&k.principal,&k.profile,&k.selected_id}){
   if(in.size()-p<2)throw std::runtime_error("consent truncation");size_t n=uint16_t(in[p]|uint16_t(in[p+1])<<8);p+=2;
   if(!n||n>in.size()-p||n>512)throw std::runtime_error("consent key length");
   for(size_t j=0;j<n;++j)s->push_back(wchar_t(in[p++]));
  }
  if(!key_valid(k)||(!out.keys.empty()&&!key_less(out.keys.back(),k)))throw std::runtime_error("consent exact key");
  out.keys.push_back(std::move(k));
 }
 if(p!=in.size())throw std::runtime_error("consent trailing data");return out;
}
inline Bytes entropy(Id root){
 const std::string_view label="Dotty.NativePreview.MicrophoneConsent.v1";Bytes b(label.begin(),label.end());putid(b,root);return b;
}
struct LocalBlob{
 DATA_BLOB b{};
 ~LocalBlob(){if(b.pbData){SecureZeroMemory(b.pbData,b.cbData);LocalFree(b.pbData);}}
 LocalBlob()=default;LocalBlob(LocalBlob const&)=delete;LocalBlob& operator=(LocalBlob const&)=delete;
};
inline DATA_BLOB blob(Bytes& b){return {DWORD(b.size()),b.data()};}
inline Bytes seal(Record const& r,Id root){
 Bytes plain=serial(r);auto e=entropy(root);auto input=blob(plain),ent=blob(e);LocalBlob encrypted;
 auto ok=CryptProtectData(&input,L"Dotty native microphone consent v1",&ent,nullptr,nullptr,CRYPTPROTECT_UI_FORBIDDEN,&encrypted.b);
 wipe(plain);wipe(e);
 if(!ok||!encrypted.b.cbData||encrypted.b.cbData>MaxCipher-8)throw std::runtime_error("protect consent");
 Bytes out{'D','M','C','P','1',0,0,0};out.insert(out.end(),encrypted.b.pbData,encrypted.b.pbData+encrypted.b.cbData);return out;
}
inline Record unseal(Bytes const& ciphertext,uint64_t seq,Id root){
 if(ciphertext.size()<=8||ciphertext.size()>MaxCipher||std::memcmp(ciphertext.data(),"DMCP1\0\0\0",8))throw std::runtime_error("consent envelope");
 auto e=entropy(root);auto ent=blob(e);DATA_BLOB in{DWORD(ciphertext.size()-8),const_cast<BYTE*>(ciphertext.data()+8)};LocalBlob plain;
 auto ok=CryptUnprotectData(&in,nullptr,&ent,nullptr,nullptr,CRYPTPROTECT_UI_FORBIDDEN,&plain.b);wipe(e);
 if(!ok||!plain.b.cbData||plain.b.cbData>MaxPlain)throw std::runtime_error("unprotect consent");
 return parse({plain.b.pbData,plain.b.cbData},seq);
}
enum class Health{inactive,active,blocked,fault,closed};
struct Latest{uint64_t sequence=0;Id id{};Hash hash{};Record record{};};
class Journal{
 PrivateApi a_;std::wstring anchor_path_,path_;Owned anchor_,root_,folder_,lock_;Id anchor_id_{},root_id_{},folder_id_{};
 uint64_t sequence_=0;std::optional<Id> latest_id_;std::optional<Hash> latest_hash_;
 public:
 Journal(PrivateApi api,std::wstring anchor,bool activated):a_(api),anchor_path_(std::move(anchor)){
  if(!activated)throw std::runtime_error("consent storage inactive");
  auto h=a_.open(units(anchor_path_),anchor_path_.size());if(!h)throw std::runtime_error("consent anchor");
  anchor_=Owned(a_,h);anchor_id_=anchor_.identity();uint64_t app=0;
  auto status=dotty_mic_consent_root_probe(anchor_.get(),units(anchor_path_),anchor_path_.size(),idbytes(anchor_id_),sizeof anchor_id_,&app,0,0);
  if(status==1)status=dotty_mic_consent_root_probe(anchor_.get(),units(anchor_path_),anchor_path_.size(),idbytes(anchor_id_),sizeof anchor_id_,&app,1,1);
  if(status||!app)throw std::runtime_error("consent root");
  root_=Owned(a_,app);root_id_=root_.identity();path_=anchor_path_+L"\\DottyNativePreviewConsent";
  if(!healthy())throw std::runtime_error("consent root identity");
  // Existing immutable private-log primitive uses fixed child
  // DottyPreviewSettings and record names; under distinct consent-only root
  // these hold authenticated DPAPI records, not cosmetic preferences.
  uint64_t child=0;
  auto code=a_.probe(root_.get(),units(path_),path_.size(),idbytes(root_id_),sizeof root_id_,&child,0,0);
  if(code==1)code=a_.probe(root_.get(),units(path_),path_.size(),idbytes(root_id_),sizeof root_id_,&child,1,1);
  if(code||!child)throw std::runtime_error("consent private log");
  folder_=Owned(a_,child);folder_id_=folder_.identity();uint64_t lock=0;
  code=a_.lock(root_.get(),units(path_),path_.size(),idbytes(root_id_),sizeof root_id_,folder_.get(),idbytes(folder_id_),sizeof folder_id_,&lock,1);
  if(code||!lock)throw std::runtime_error("consent writer lock");
  lock_=Owned(a_,lock);
 }
 Journal(Journal const&)=delete;Journal& operator=(Journal const&)=delete;
 bool healthy()const{return dotty_mic_consent_root_validate(anchor_.get(),units(anchor_path_),anchor_path_.size(),idbytes(anchor_id_),sizeof anchor_id_,root_.get(),idbytes(root_id_),sizeof root_id_)==0;}
 Id root_id()const{return root_id_;}
 std::vector<uint64_t> list()const{
  if(!healthy())throw std::runtime_error("consent namespace");
  uint64_t seq[8]{};uint32_t count=0,stages=0;
  auto code=a_.list(root_.get(),units(path_),path_.size(),idbytes(root_id_),sizeof root_id_,folder_.get(),idbytes(folder_id_),sizeof folder_id_,lock_.get(),seq,8,&count,&stages);
  if(code||count>8||stages)throw std::runtime_error("consent log interrupted or invalid");
  return {seq,seq+count};
 }
 Latest read(uint64_t seq)const{
  if(!healthy())throw std::runtime_error("consent namespace");
  Bytes buffer(262144);uint32_t count=0;Id id{};
  auto code=a_.read(root_.get(),units(path_),path_.size(),idbytes(root_id_),sizeof root_id_,folder_.get(),idbytes(folder_id_),sizeof folder_id_,lock_.get(),seq,buffer.data(),buffer.size(),&count,reinterpret_cast<uint8_t*>(&id),sizeof id);
  if(code||!count||count>MaxCipher)throw std::runtime_error("consent read");
  buffer.resize(count);auto decrypted=unseal(buffer,seq,root_id_);return {seq,id,sha(buffer),std::move(decrypted)};
 }
 std::optional<Latest> start(){
  auto l=list();if(l.empty())return {};
  auto newest=read(l.back());sequence_=newest.sequence;latest_id_=newest.id;latest_hash_=newest.hash;return newest;
 }
 bool current()const{
  try{
   auto l=list();if(!sequence_)return l.empty();
   if(l.empty()||l.back()!=sequence_||!latest_id_||!latest_hash_)return false;
   auto r=read(sequence_);return same(r.id,*latest_id_)&&same(r.hash,*latest_hash_);
  }catch(...){return false;}
 }
 bool append(bool clean,std::vector<ConsentKey> const& keys){
  if(!current()||sequence_==UINT64_MAX)return false;
  auto seq=sequence_+1;auto encrypted=seal({seq,clean,keys},root_id_);
  auto code=a_.publish(root_.get(),units(path_),path_.size(),idbytes(root_id_),sizeof root_id_,folder_.get(),idbytes(folder_id_),sizeof folder_id_,lock_.get(),seq,encrypted.data(),encrypted.size(),1);
  if(code||!healthy())return false;
  auto written=read(seq);if(!same(written.hash,sha(encrypted))||written.record.clean!=clean||written.record.keys!=keys)return false;
  sequence_=seq;latest_id_=written.id;latest_hash_=written.hash;
  return current();
 }
 bool maintain(){
  // Internal security journal retention, never use an external path or
  // user document. Old ciphertext never treated as authority. Preserve the
  // most recent three verified records; only oldest exact read ID pruned.
  try{
   if(!current())return false;auto l=list();if(l.size()<=3)return true;
   auto first=read(l.front());if(!current())return false;
   auto code=a_.prune(root_.get(),units(path_),path_.size(),idbytes(root_id_),sizeof root_id_,folder_.get(),idbytes(folder_id_),sizeof folder_id_,lock_.get(),first.sequence,idbytes(first.id),sizeof first.id,1);
   return code==0&&current();
  }catch(...){return false;}
 }
};
// Must live exclusively on the privileged native UI thread. The Store
// interface is only invoked by trusted coordinator after exact gesture/route/
// OS checks; DPAPI storage itself never authorises microphone access.
class DurableStore final:public Store{
 DWORD thread_=GetCurrentThreadId();std::unique_ptr<Journal> journal_;std::vector<ConsentKey> grants_;Health health_=Health::inactive;
 bool crash_recovered_=false;
 bool local()const{return thread_==GetCurrentThreadId();}
 bool active(){if(!local()||health_!=Health::active||!journal_)return false;if(!journal_->current()){fault();return false;}return true;}
 void fault(){grants_.clear();health_=Health::fault;}
 bool commit(std::vector<ConsentKey> next){
  try{std::sort(next.begin(),next.end(),key_less);if(!journal_->append(false,next)||!journal_->maintain()){fault();return false;}grants_=std::move(next);return true;}
  catch(...){fault();return false;}
 }
 public:
 // trusted anchor from known-folder resolver, activation by native host.
 // Optional PrivateApi injection used by synthetic failure tests only.
 DurableStore(std::wstring anchor,bool activation,PrivateApi api=dotty_static_settings::private_api()){
  if(!activation)return;
  try{
   journal_=std::make_unique<Journal>(api,std::move(anchor),true);
   auto last=journal_->start();
   // Clean prior snapshot only; dirty previous epoch is an interrupted
   // session and no remembered grant may be resurrected.
   crash_recovered_=last&&!last->record.clean;
   std::vector<ConsentKey> restored;if(last&&last->record.clean)restored=last->record.keys;
   std::sort(restored.begin(),restored.end(),key_less);
   // Critical: append and verify a NEW dirty epoch BEFORE any access.
   if(!journal_->append(false,restored)||!journal_->maintain()){fault();return;}
   grants_=std::move(restored);health_=Health::active;
  }catch(...){grants_.clear();health_=Health::blocked;}
 }
 ~DurableStore() override{grants_.clear();} // NEVER auto-seal on destructor/crash
 DurableStore(DurableStore const&)=delete;DurableStore& operator=(DurableStore const&)=delete;
 Health health()const{return health_;}
 bool healthy(){return active();}
 bool crash_recovered()const{return crash_recovered_;}
 ReadConsent load(ConsentKey const& key)override{
  if(!active()||!key_valid(key))return {};
  auto it=std::find(grants_.begin(),grants_.end(),key);
  return {true,it==grants_.end()?std::optional<Consent>{}:std::optional<Consent>{Consent{1,*it,true}}};
 }
 bool save(Consent const& c)override{
  if(!active()||c.schema!=1||!c.approved||!key_valid(c.key))return false;
  if(std::find(grants_.begin(),grants_.end(),c.key)!=grants_.end())return true;
  if(grants_.size()>=MaxKeys){fault();return false;}
  auto next=grants_;next.push_back(c.key);return commit(std::move(next));
 }
 bool erase(ConsentKey const& key)override{
  if(!active()||!key_valid(key))return false;
  auto next=grants_;auto it=std::find(next.begin(),next.end(),key);
  if(it==next.end())return true;
  next.erase(it);
  // Failure revokes all in-memory grants and prevents clean seal. Previously
  // verified dirty startup epoch prevents old clean grant resurrection.
  return commit(std::move(next));
 }
 bool close_clean(bool coordinator_drained){
  if(!coordinator_drained||!active())return false;
  try{
   // Prune before clean seal, not after: any failure leaves dirty latest.
   if(!journal_->maintain()||!journal_->append(true,grants_)){fault();return false;}
   grants_.clear();health_=Health::closed;return true;
  }catch(...){fault();return false;}
 }
};
}
