#pragma once
#include "timing-record.hpp"
#include "private-settings-static.hpp"
namespace dotty_timing {
using dotty_preview_settings::PrivateApi;
using dotty_preview_settings::Owned;
using dotty_export::Id;
using dotty_export::Hash;
using dotty_export::Bytes;
using dotty_export::same;
using dotty_export::sha;
using dotty_export::putstr;
using dotty_export::putid;
using dotty_batch::units;
using dotty_batch::idbytes;
using AppProbe=uint32_t(uint64_t,const uint16_t*,size_t,const uint8_t*,size_t,uint64_t*,uint32_t,uint32_t);
using AppValidate=uint32_t(uint64_t,const uint16_t*,size_t,const uint8_t*,size_t,uint64_t,const uint8_t*,size_t);
}
extern "C" {
dotty_timing::AppProbe dotty_timing_root_probe;
dotty_timing::AppValidate dotty_timing_root_validate;
uint32_t dotty_timing_lock_existing(uint64_t,const uint16_t*,size_t,const uint8_t*,size_t,uint64_t,const uint8_t*,size_t,uint64_t*);
}
namespace dotty_timing {
inline Hash digest(Body const& body,Id root){Bytes b;putstr(b,"Dotty.NativePreview.Timing.v1");putid(b,root);b.insert(b.end(),body.begin(),body.end());return sha(b);}
inline Bytes encode(Snapshot const& s,Id root){auto body=pack(s);if(!body)throw std::runtime_error("timing body");auto h=digest(*body,root);Bytes out(body->begin(),body->end());auto p=reinterpret_cast<uint8_t const*>(&h);out.insert(out.end(),p,p+sizeof h);return out;}
inline Snapshot decode(Bytes const& data,uint64_t seq,Id root){
 if(data.size()!=20+sizeof(Hash))throw std::runtime_error("timing record size");Body body;std::copy_n(data.begin(),20,body.begin());auto h=digest(body,root);
 if(std::memcmp(&h,data.data()+20,sizeof h)!=0)throw std::runtime_error("timing record digest");auto actual=parse(body,seq);if(!actual)throw std::runtime_error("timing record framing");return *actual;
}
enum class OpenState{absent,blocked};
class OpenError:public std::runtime_error{public:OpenState state;explicit OpenError(OpenState s):std::runtime_error(s==OpenState::absent?"timing root absent":"timing store blocked"),state(s){}};
struct Latest{Id id{};Hash hash{};Snapshot snapshot{};};
class NativeTimingStore final:public Store{
 PrivateApi a_;std::wstring anchor_path_,path_;Owned anchor_,root_,folder_,lock_;Id anchor_id_{},root_id_{},folder_id_{};
 std::optional<Latest> expected_;bool loaded_=false,blocked_=false,uncertain_=false;DWORD thread_=GetCurrentThreadId();
 bool local()const{return GetCurrentThreadId()==thread_;}
 bool healthy()const{return local()&&dotty_timing_root_validate(anchor_.get(),units(anchor_path_),anchor_path_.size(),idbytes(anchor_id_),sizeof anchor_id_,root_.get(),idbytes(root_id_),sizeof root_id_)==0;}
 std::vector<uint64_t> list()const{if(!healthy())throw std::runtime_error("timing namespace");uint64_t seq[8]{};uint32_t count=0,stages=0;
  auto code=a_.list(root_.get(),units(path_),path_.size(),idbytes(root_id_),sizeof root_id_,folder_.get(),idbytes(folder_id_),sizeof folder_id_,lock_.get(),seq,8,&count,&stages);
  if(code||count>8||stages)throw std::runtime_error("timing generation invalid");return {seq,seq+count};}
 Latest read(uint64_t seq)const{if(!healthy())throw std::runtime_error("timing namespace");Bytes buffer(262144);uint32_t n=0;Id id{};
  auto code=a_.read(root_.get(),units(path_),path_.size(),idbytes(root_id_),sizeof root_id_,folder_.get(),idbytes(folder_id_),sizeof folder_id_,lock_.get(),seq,buffer.data(),buffer.size(),&n,reinterpret_cast<uint8_t*>(&id),sizeof id);
  if(code||n!=20+sizeof(Hash))throw std::runtime_error("timing read");buffer.resize(n);return {id,sha(buffer),decode(buffer,seq,root_id_)};}
 bool expected_current()const{if(!loaded_)return false;auto l=list();if(!expected_)return l.empty();if(l.empty()||l.back()!=expected_->snapshot.sequence)return false;auto now=read(l.back());return same(now.id,expected_->id)&&same(now.hash,expected_->hash)&&now.snapshot==expected_->snapshot;}
 Snapshot current()const{return expected_?expected_->snapshot:Snapshot{};}
 Receipt unknown(){uncertain_=true;return {Write::uncertain,current(),false};}
 public:
 NativeTimingStore(std::wstring anchor,bool activated,PrivateApi api=dotty_static_settings::private_api(),bool create_if_absent=true):a_(api),anchor_path_(std::move(anchor)){
  if(!activated)throw std::runtime_error("timing inactive");auto h=a_.open(units(anchor_path_),anchor_path_.size());if(!h)throw std::runtime_error("timing anchor");
  anchor_=Owned(a_,h);anchor_id_=anchor_.identity();uint64_t app=0;auto status=dotty_timing_root_probe(anchor_.get(),units(anchor_path_),anchor_path_.size(),idbytes(anchor_id_),sizeof anchor_id_,&app,0,0);
  if(status==1&&!create_if_absent)throw OpenError(OpenState::absent);
  if(status==1&&create_if_absent)status=dotty_timing_root_probe(anchor_.get(),units(anchor_path_),anchor_path_.size(),idbytes(anchor_id_),sizeof anchor_id_,&app,1,1);
  if(status||!app)throw OpenError(OpenState::blocked);root_=Owned(a_,app);root_id_=root_.identity();path_=anchor_path_+L"\\DottyNativePreviewTiming";
  if(!healthy())throw std::runtime_error("timing root identity");uint64_t child=0;
  auto code=a_.probe(root_.get(),units(path_),path_.size(),idbytes(root_id_),sizeof root_id_,&child,0,0);
  if(code==1&&create_if_absent)code=a_.probe(root_.get(),units(path_),path_.size(),idbytes(root_id_),sizeof root_id_,&child,1,1);
  if(code||!child)throw OpenError(OpenState::blocked);folder_=Owned(a_,child);folder_id_=folder_.identity();uint64_t lock=0;
  code=create_if_absent?a_.lock(root_.get(),units(path_),path_.size(),idbytes(root_id_),sizeof root_id_,folder_.get(),idbytes(folder_id_),sizeof folder_id_,&lock,1):dotty_timing_lock_existing(root_.get(),units(path_),path_.size(),idbytes(root_id_),sizeof root_id_,folder_.get(),idbytes(folder_id_),sizeof folder_id_,&lock);if(code||!lock)throw OpenError(OpenState::blocked);lock_=Owned(a_,lock);}
 NativeTimingStore(NativeTimingStore const&)=delete;NativeTimingStore&operator=(NativeTimingStore const&)=delete;
 Read load_verified()override{
  if(!local())return {};if(uncertain_)return {State::uncertain,current(),false};if(blocked_)return {State::blocked,current(),false};
  try{auto l=list();if(!loaded_){if(!l.empty())expected_=read(l.back());loaded_=true;}if(!expected_current()){blocked_=true;return {State::blocked,current(),false};}
   return {l.empty()?State::empty:l.size()>=8?State::full:State::ready,current(),true};}
  catch(...){blocked_=true;return {State::blocked,current(),false};}
 }
 Receipt commit_exact(Snapshot const& expected,Values next)override{
  if(!local()||!next.valid())return {};
  auto r=load_verified();if(r.state==State::uncertain)return {Write::uncertain,current(),false};
  if(!r.verified||expected!=r.snapshot)return {Write::refused,current(),false};
  if(next==expected.values)return {Write::unchanged,current(),true};
  if(r.state==State::full||expected.sequence==UINT64_MAX)return {Write::refused,current(),true};
  Snapshot candidate{expected.sequence+1,next};bool publishing=false;
  try{auto data=encode(candidate,root_id_);if(!expected_current())return {Write::refused,current(),false};publishing=true;
   auto code=a_.publish(root_.get(),units(path_),path_.size(),idbytes(root_id_),sizeof root_id_,folder_.get(),idbytes(folder_id_),sizeof folder_id_,lock_.get(),candidate.sequence,data.data(),data.size(),1);
   if(code){if(code==9||!expected_current())return unknown();return {Write::refused,current(),true};}
   auto actual=read(candidate.sequence);if(actual.snapshot!=candidate||!same(actual.hash,sha(data)))return unknown();
   expected_=std::move(actual);if(!expected_current())return unknown();return {Write::committed,current(),true};
  }catch(...){if(publishing)return unknown();return {Write::refused,current(),false};}
 }
};
}
