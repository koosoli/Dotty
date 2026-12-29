#pragma once
#include "private-record-log.hpp"
namespace dotty_brain {
using dotty_private_record::AppProbe;
using dotty_private_record::AppValidate;
}
extern "C" {
dotty_brain::AppProbe dotty_brain_root_probe;
dotty_brain::AppValidate dotty_brain_root_validate;
}
namespace dotty_brain {
using dotty_private_record::Log;
using dotty_private_record::RootPolicy;
using dotty_private_record::RawRecord;
using dotty_private_record::Bytes;
using dotty_private_record::Id;
using dotty_private_record::Hash;
using dotty_private_record::same;
using dotty_private_record::put64;
using dotty_private_record::protect;
using dotty_private_record::decode;
using dotty_settings::Text;
constexpr RootPolicy Scope{L"DottyNativePreviewBrain",&dotty_brain_root_probe,&dotty_brain_root_validate};
constexpr std::string_view Domain="Dotty.NativePreview.UserBrainDraft.v1";
constexpr std::array<uint8_t,8> Magic={'D','B','R','P','1',0,0,0};
constexpr size_t MaxUnits=8000;
// Exact old app/presets.cjs instruction(value): JS trim then slice UTF16 units.
// Stored own draft can retain lone surrogate units exactly, not arbitrary
// byte conversion. Sharing rejects unreviewable malformed/invisible content.
inline Text instruction(Text text){
 return dotty_settings::slice(dotty_settings::trim(std::move(text)),MaxUnits);
}
inline void wipe(Text& text){if(!text.empty())SecureZeroMemory(text.data(),text.size()*sizeof(wchar_t));text.clear();}
inline Bytes encode(uint64_t seq,Text const& text){
 if(!seq||instruction(text)!=text)throw std::runtime_error("brain record");
 Bytes b{'D','B','R','1'};put64(b,seq);uint32_t n=uint32_t(text.size());for(int i=0;i<4;i++)b.push_back(uint8_t(n>>(8*i)));
 for(wchar_t c:text){b.push_back(uint8_t(c));b.push_back(uint8_t(c>>8));}return b;
}
inline Text parse(std::span<const uint8_t> in,uint64_t seq){
 if(in.size()<16||in.size()>16+MaxUnits*2||std::memcmp(in.data(),"DBR1",4))throw std::runtime_error("brain schema");
 uint64_t q=0;for(int i=0;i<8;i++)q|=uint64_t(in[4+i])<<(8*i);auto n=dotty_export::le32(in,12);
 if(!q||q!=seq||n>MaxUnits||in.size()!=16+2*size_t(n))throw std::runtime_error("brain record length");
 Text text;for(size_t i=16;i<in.size();i+=2)text.push_back(wchar_t(dotty_export::le16(in,i)));
 if(instruction(text)!=text){wipe(text);throw std::runtime_error("brain noncanonical");}return text;
}
inline Bytes seal(uint64_t seq,Text const& text,Id root){return protect(encode(seq,text),Domain,Magic,root);}
inline Text open_record(RawRecord const& r,Id root){
 return decode(r.ciphertext,Domain,Magic,root,[&](std::span<const uint8_t> p){return parse(p,r.sequence);});
}
enum class State{inactive,empty,ready,corrupt,blocked,closed};
struct Draft{bool ok=false;uint64_t sequence=0;Text text;};
struct SaveResult{bool saved=false,changed=false,retention_failed=false;uint64_t sequence=0;State state=State::blocked;};
struct RecoveryDraft{uint64_t sequence=0;Hash hash{};Text text;};
class Store{
 DWORD thread_=GetCurrentThreadId();uint64_t owner_;std::unique_ptr<Log> log_;Text text_;State state_=State::inactive;
 bool local(uint64_t o)const{return o&&o==owner_&&thread_==GetCurrentThreadId()&&state_!=State::closed;}
 bool healthy(uint64_t o){if(!local(o)||!log_||(state_!=State::empty&&state_!=State::ready&&state_!=State::corrupt))return false;
  if(!log_->current()){state_=State::blocked;wipe(text_);return false;}return true;}
 SaveResult result()const{return {false,false,false,log_?log_->sequence():0,state_};}
 SaveResult commit(Text text,bool retain_three){
  auto r=result();
  try{
   if(log_->sequence()==UINT64_MAX)return r;
   auto next=log_->sequence()+1;auto encrypted=seal(next,text,log_->root_id());
   auto written=log_->append(next,encrypted);if(!written){state_=State::blocked;wipe(text);wipe(text_);return result();}
   auto verified=open_record(*written,log_->root_id());if(verified!=text){state_=State::blocked;wipe(verified);wipe(text);wipe(text_);return result();}wipe(verified);
   bool changed=state_!=State::ready||text_!=text;wipe(text_);text_=std::move(text);state_=State::ready;
   r={true,changed,false,next,state_};
   if(retain_three){
    try{auto list=log_->list();if(list.size()>3){auto first=log_->read(list.front());auto validated=open_record(first,log_->root_id());wipe(validated);r.retention_failed=!log_->prune_oldest(first);}}
    catch(...){r.retention_failed=true;}
   }
   return r;
  }catch(...){state_=State::blocked;wipe(text);wipe(text_);return result();}
 }
 public:
 Store(Text trusted_anchor,uint64_t owner,bool activated):owner_(owner){
  if(!activated||!owner_)return;
  try{
   log_=std::make_unique<Log>(dotty_static_settings::private_api(),Scope,std::move(trusted_anchor),true);
   auto latest=log_->start();
   if(!latest){state_=State::empty;return;}
   try{text_=open_record(*latest,log_->root_id());state_=State::ready;}catch(...){state_=State::corrupt;wipe(text_);}
  }catch(...){state_=State::blocked;wipe(text_);}
 }
 ~Store(){wipe(text_);}
 Store(Store const&)=delete;Store& operator=(Store const&)=delete;
 State state()const{return state_;}
 Draft read(uint64_t o,bool exact_visible_brain){
  if(!exact_visible_brain||!healthy(o)||state_==State::corrupt)return {};
  return {true,log_->sequence(),text_}; // only explicit private local pane, never generic snapshot.
 }
 SaveResult save(uint64_t o,Text raw,uint64_t expected_sequence,bool exact_native_approval,bool approved_retain_three=false){
  if(!exact_native_approval||!healthy(o)||state_==State::corrupt||expected_sequence!=log_->sequence()||raw.size()>MaxUnits){wipe(raw);return result();}
  auto value=instruction(std::move(raw));wipe(raw);
  if(state_==State::ready&&value==text_){wipe(value);return {true,false,false,log_->sequence(),state_};}
  return commit(std::move(value),approved_retain_three);
 }
 std::optional<RecoveryDraft> review_older(uint64_t o,uint64_t seq,bool exact_native_recovery_view){
  if(!exact_native_recovery_view||!healthy(o)||state_!=State::corrupt||seq>=log_->sequence())return {};
  try{auto l=log_->list();if(std::find(l.begin(),l.end(),seq)==l.end())return {};auto data=log_->read(seq);return RecoveryDraft{seq,data.hash,open_record(data,log_->root_id())};}catch(...){return {};}
 }
 SaveResult recover_older(uint64_t o,RecoveryDraft const& frozen,uint64_t expected_sequence,bool exact_native_approval){
  if(!exact_native_approval||!healthy(o)||state_!=State::corrupt||expected_sequence!=log_->sequence())return result();
  auto fresh=review_older(o,frozen.sequence,true);
  if(!fresh||!same(fresh->hash,frozen.hash)||fresh->text!=frozen.text)return result();
  // Append new valid record, preserve corrupt original, never auto prune.
  return commit(std::move(fresh->text),false);
 }
 void close(uint64_t o){if(local(o)){wipe(text_);log_.reset();state_=State::closed;}}
};
// Brain share is independent from local Save. It returns an exact ordinary
// message proposal only. Trusted host must review full prepared text, bind
// current local owner+draft and exact official selected Dot route, and send
// once via existing no-retry ordinary send controller. Never updates rules.
inline std::optional<Text> prepare_share(Text text,bool german){
 if(text.size()>MaxUnits)return {};
 auto t=instruction(std::move(text));if(t.empty())return {};
 for(size_t i=0;i<t.size();++i){
  auto c=uint16_t(t[i]);
  if(c<32&&c!=9&&c!=10&&c!=13)return {};
  if((c>=127&&c<=159)||(c>=0x200b&&c<=0x200f)||(c>=0x202a&&c<=0x202e)||(c>=0x2066&&c<=0x2069)||c==0xfeff)return {};
  if(c>=0xd800&&c<=0xdbff){if(i+1==t.size()||uint16_t(t[i+1])<0xdc00||uint16_t(t[i+1])>0xdfff)return {};++i;}
  else if(c>=0xdc00&&c<=0xdfff)return {};
 }
 Text prefix=german?L"Meine Arbeitsanweisung für unsere Zusammenarbeit:\n\n":L"My instructions for our work together:\n\n";
 if(prefix.size()+t.size()>MaxUnits)return {}; // no silent truncation
 return prefix+t;
}
}
