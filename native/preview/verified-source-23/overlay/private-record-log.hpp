#pragma once
#include "private-settings-static.hpp"
#include <wincrypt.h>
namespace dotty_private_record {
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
struct RootPolicy{std::wstring_view literal;AppProbe* probe;AppValidate* validate;};
struct RawRecord{uint64_t sequence=0;Id id{};Hash hash{};Bytes ciphertext;};
// Fixed RootPolicy is created by trusted C++ compile-time module only,
// never from message/renderer data. Native C probe and validate enforce exact
// corresponding fixed child. No arbitrary path in public record operations.
class Log{
 PrivateApi a_;RootPolicy policy_;std::wstring anchor_path_,path_;Owned anchor_,root_,folder_,lock_;Id anchor_id_{},root_id_{},folder_id_{};
 uint64_t sequence_=0;std::optional<Id> latest_id_;std::optional<Hash> latest_hash_;
 public:
 Log(PrivateApi api,RootPolicy policy,std::wstring anchor,bool activated):a_(api),policy_(policy),anchor_path_(std::move(anchor)){
  if(!activated||!policy_.probe||!policy_.validate||policy_.literal.empty())throw std::runtime_error("private log inactive");
  auto h=a_.open(units(anchor_path_),anchor_path_.size());if(!h)throw std::runtime_error("private anchor");
  anchor_=Owned(a_,h);anchor_id_=anchor_.identity();uint64_t app=0;
  auto status=policy_.probe(anchor_.get(),units(anchor_path_),anchor_path_.size(),idbytes(anchor_id_),sizeof anchor_id_,&app,0,0);
  if(status==1)status=policy_.probe(anchor_.get(),units(anchor_path_),anchor_path_.size(),idbytes(anchor_id_),sizeof anchor_id_,&app,1,1);
  if(status||!app)throw std::runtime_error("private root");
  root_=Owned(a_,app);root_id_=root_.identity();path_=anchor_path_+L"\\"+std::wstring(policy_.literal);
  if(!healthy())throw std::runtime_error("private root identity");
  uint64_t child=0;auto code=a_.probe(root_.get(),units(path_),path_.size(),idbytes(root_id_),sizeof root_id_,&child,0,0);
  if(code==1)code=a_.probe(root_.get(),units(path_),path_.size(),idbytes(root_id_),sizeof root_id_,&child,1,1);
  if(code||!child)throw std::runtime_error("private log");
  folder_=Owned(a_,child);folder_id_=folder_.identity();uint64_t lock=0;
  code=a_.lock(root_.get(),units(path_),path_.size(),idbytes(root_id_),sizeof root_id_,folder_.get(),idbytes(folder_id_),sizeof folder_id_,&lock,1);
  if(code||!lock)throw std::runtime_error("private log writer lock");
  lock_=Owned(a_,lock);
 }
 Log(Log const&)=delete;Log& operator=(Log const&)=delete;
 bool healthy()const{return policy_.validate(anchor_.get(),units(anchor_path_),anchor_path_.size(),idbytes(anchor_id_),sizeof anchor_id_,root_.get(),idbytes(root_id_),sizeof root_id_)==0;}
 Id root_id()const{return root_id_;}uint64_t sequence()const{return sequence_;}
 std::vector<uint64_t> list()const{
  if(!healthy())throw std::runtime_error("private namespace");
  uint64_t seq[8]{};uint32_t count=0,stages=0;
  auto code=a_.list(root_.get(),units(path_),path_.size(),idbytes(root_id_),sizeof root_id_,folder_.get(),idbytes(folder_id_),sizeof folder_id_,lock_.get(),seq,8,&count,&stages);
  if(code||count>8||stages)throw std::runtime_error("private log interrupted/invalid");return {seq,seq+count};
 }
 RawRecord read(uint64_t seq)const{
  if(!healthy())throw std::runtime_error("private namespace");
  Bytes buffer(262144);uint32_t count=0;Id id{};
  auto code=a_.read(root_.get(),units(path_),path_.size(),idbytes(root_id_),sizeof root_id_,folder_.get(),idbytes(folder_id_),sizeof folder_id_,lock_.get(),seq,buffer.data(),buffer.size(),&count,reinterpret_cast<uint8_t*>(&id),sizeof id);
  if(code||!count||count>buffer.size())throw std::runtime_error("private read");buffer.resize(count);
  return {seq,id,sha(buffer),std::move(buffer)};
 }
 std::optional<RawRecord> start(){
  auto l=list();if(l.empty())return {};
  auto newest=read(l.back());sequence_=newest.sequence;latest_id_=newest.id;latest_hash_=newest.hash;return newest;
 }
 bool current()const{
  try{auto l=list();if(!sequence_)return l.empty();if(l.empty()||l.back()!=sequence_||!latest_id_||!latest_hash_)return false;
   auto r=read(sequence_);return same(r.id,*latest_id_)&&same(r.hash,*latest_hash_);
  }catch(...){return false;}
 }
 std::optional<RawRecord> append(uint64_t seq,Bytes const& data){
  if(!current()||sequence_==UINT64_MAX||seq!=sequence_+1||data.empty()||data.size()>262144)return {};
  auto code=a_.publish(root_.get(),units(path_),path_.size(),idbytes(root_id_),sizeof root_id_,folder_.get(),idbytes(folder_id_),sizeof folder_id_,lock_.get(),seq,data.data(),data.size(),1);
  if(code||!healthy())return {};
  auto written=read(seq);if(written.ciphertext!=data||!same(written.hash,sha(data)))return {};
  sequence_=seq;latest_id_=written.id;latest_hash_=written.hash;
  if(!current())return {};return written;
 }
 // Only caller-authenticated earlier record and same newest verified ID;
 // no renderer-supplied path. Existing native primitive protects latest3.
 bool prune_oldest(RawRecord const& verified_oldest){
  try{
   if(!current())return false;auto l=list();if(l.size()<=3||l.front()!=verified_oldest.sequence)return false;
   auto fresh=read(l.front());if(!same(fresh.id,verified_oldest.id)||!same(fresh.hash,verified_oldest.hash)||fresh.ciphertext!=verified_oldest.ciphertext)return false;
   auto code=a_.prune(root_.get(),units(path_),path_.size(),idbytes(root_id_),sizeof root_id_,folder_.get(),idbytes(folder_id_),sizeof folder_id_,lock_.get(),fresh.sequence,idbytes(fresh.id),sizeof fresh.id,1);
   return code==0&&current();
  }catch(...){return false;}
 }
};
inline void wipe(Bytes& b){if(!b.empty())SecureZeroMemory(b.data(),b.size());b.clear();}
struct LocalBlob{
 DATA_BLOB b{};
 ~LocalBlob(){if(b.pbData){SecureZeroMemory(b.pbData,b.cbData);LocalFree(b.pbData);}}
 LocalBlob()=default;LocalBlob(LocalBlob const&)=delete;LocalBlob& operator=(LocalBlob const&)=delete;
};
inline DATA_BLOB blob(Bytes& b){return {DWORD(b.size()),b.data()};}
inline Bytes entropy(std::string_view fixed_domain,Id root){Bytes b(fixed_domain.begin(),fixed_domain.end());putid(b,root);return b;}
inline Bytes protect(Bytes plain,std::string_view fixed_domain,std::array<uint8_t,8> magic,Id root){
 if(plain.empty()||plain.size()>32768){wipe(plain);throw std::runtime_error("private plaintext bounds");}
 auto e=entropy(fixed_domain,root);auto input=blob(plain),ent=blob(e);LocalBlob encrypted;
 auto ok=CryptProtectData(&input,nullptr,&ent,nullptr,nullptr,CRYPTPROTECT_UI_FORBIDDEN,&encrypted.b);wipe(plain);wipe(e);
 if(!ok||!encrypted.b.cbData||encrypted.b.cbData>65536-8)throw std::runtime_error("private protect");
 Bytes out(magic.begin(),magic.end());out.insert(out.end(),encrypted.b.pbData,encrypted.b.pbData+encrypted.b.cbData);return out;
}
inline LocalBlob unprotect(Bytes const& ciphertext,std::string_view fixed_domain,std::array<uint8_t,8> magic,Id root)=delete;
// Callback sees temporary plaintext only while RAII owner holds and wipes it.
// Caller returns typed bounded value, not raw blob or storage authority.
template<class Decode>auto decode(Bytes const& ciphertext,std::string_view fixed_domain,std::array<uint8_t,8> magic,Id root,Decode parse){
 if(ciphertext.size()<=8||ciphertext.size()>65536||!std::equal(magic.begin(),magic.end(),ciphertext.begin()))throw std::runtime_error("private envelope");
 auto e=entropy(fixed_domain,root);auto ent=blob(e);DATA_BLOB in{DWORD(ciphertext.size()-8),const_cast<BYTE*>(ciphertext.data()+8)};LocalBlob plain;
 auto ok=CryptUnprotectData(&in,nullptr,&ent,nullptr,nullptr,CRYPTPROTECT_UI_FORBIDDEN,&plain.b);wipe(e);
 if(!ok||!plain.b.cbData||plain.b.cbData>32768)throw std::runtime_error("private unprotect");
 return parse(std::span<const uint8_t>(plain.b.pbData,plain.b.cbData));
}
}
