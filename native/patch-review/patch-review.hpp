#pragma once
#include "native-export-service.hpp"
#include <memory>
#include <limits>
#include <utility>
namespace dotty_patch {
using namespace dotty_export;
constexpr size_t MaxFile=262144,MaxSpec=900,MaxFrameOut=290000;
struct ReadApi{
 uint64_t(*open)(const uint16_t*,size_t);
 void(*close)(uint64_t);
 uint32_t(*identity)(uint64_t,uint8_t*,size_t);
 uint32_t(*read)(uint64_t,const uint16_t*,size_t,const uint8_t*,size_t,const uint16_t*,size_t,uint8_t*,size_t,uint32_t*,uint8_t*,size_t);
};
inline const uint16_t* units(std::wstring const& s){return reinterpret_cast<const uint16_t*>(s.data());}
inline const uint8_t* idbytes(Id const& i){return reinterpret_cast<const uint8_t*>(&i);}
inline std::span<const uint8_t> asbytes(std::string_view s){return {reinterpret_cast<uint8_t const*>(s.data()),s.size()};}
inline std::wstring utf16(std::string_view s){
 if(s.empty())return {};
 if(s.size()>MaxFrameOut)throw std::runtime_error("utf8 size");
 int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s.data(),int(s.size()),nullptr,0);
 if(!n)throw std::runtime_error("utf8");
 std::wstring w(n,L'\0');
 if(MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s.data(),int(s.size()),w.data(),n)!=n)throw std::runtime_error("utf8");
 return w;
}
inline bool asciiword(char c){return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-';}
inline bool relative_ok(std::string_view s){
 if(s.empty()||s.size()>480)return false;
 size_t pos=0,depth=0;
 for(;;){
  if(++depth>32)return false;
  size_t end=s.find('/',pos);auto p=s.substr(pos,end==s.npos?s.size()-pos:end-pos);
  if(p.empty()||p.size()>128||p.front()=='.')return false;
  if(end!=s.npos){
   if(!std::all_of(p.begin(),p.end(),asciiword))return false;
   pos=end+1;continue;
  }
  if(!std::all_of(p.begin(),p.end(),[](char c){return asciiword(c)||c=='.';}))return false;
  auto dot=p.rfind('.');if(dot==p.npos)return false;
  std::string ext(p.substr(dot+1));for(auto&c:ext)if(c>='A'&&c<='Z')c+=32;
  return ext=="js"||ext=="cjs"||ext=="mjs"||ext=="ts"||ext=="json";
 }
}
inline bool js_space(wchar_t c){
 return c==0x20||c==0x09||c==0x0a||c==0x0b||c==0x0c||c==0x0d||c==0xa0||c==0x1680||(c>=0x2000&&c<=0x200a)||c==0x2028||c==0x2029||c==0x202f||c==0x205f||c==0x3000||c==0xfeff;
}
inline bool code_ok(std::string_view s,bool nonempty){
 auto w=utf16(s);if(w.size()>MaxSpec)return false;bool nonspace=false;
 for(wchar_t c:w){
  if(c<=8||(c>=11&&c<=31)||c==0x7f||(c>=0x200b&&c<=0x200f)||(c>=0x202a&&c<=0x202e)||(c>=0x2066&&c<=0x2069)||c==0xfeff)return false;
  nonspace=nonspace||!js_space(c);
 }return !nonempty||nonspace;
}
// Accepted only after existing trusted typed protocol validator established
// exact v1 schema, size and key set. Still independently verify all values.
struct Spec{uint32_t version;std::string file,before,after;};
inline bool valid(Spec const& s){return s.version==1&&relative_ok(s.file)&&s.before!=s.after&&code_ok(s.before,true)&&code_ok(s.after,false);}
struct Preview{std::string next,diff;bool operator==(Preview const&)const=default;};
inline std::string crlf(std::string_view s){std::string out;for(char c:s){if(c=='\n')out+='\r';out+=c;}return out;}
inline std::string mark(std::string_view prefix,std::string_view s){
 std::string out(prefix);for(char c:s){if(c=='\n'){out+='\n';out+=prefix;}else if(c=='\t')out+="    ";else out+=c;}return out;
}
// Independent reference equivalent to patch-preview-reference.cjs for
// validated well-formed UTF8. ASCII LF/BOM boundaries make byte indexing safe.
inline std::optional<Preview> reference(std::string_view old,Spec const& s){
 if(old.size()>MaxFile||!valid(s))return {};
 utf16(old);bool usecrlf=old.find("\r\n")!=old.npos;
 if(usecrlf)for(size_t i=0;i<old.size();++i)if(old[i]=='\n'&&(!i||old[i-1]!='\r'))return {};
 auto before=usecrlf?crlf(s.before):s.before,after=usecrlf?crlf(s.after):s.after;
 size_t i=old.find(before);if(i==old.npos||i!=old.rfind(before))return {};
 size_t end=i+before.size();if(i&&old[i-1]!='\n'&&!(i==3&&old.substr(0,3)=="\xef\xbb\xbf"))return {};
 if(end<old.size()&&!old.substr(end).starts_with(usecrlf?"\r\n":"\n"))return {};
 std::string next(old.substr(0,i));next+=after;next+=old.substr(end);
 if(next.size()>MaxFile)return {};
 auto line=1+std::count(old.begin(),old.begin()+i,'\n');
 return Preview{std::move(next),s.file+" @ "+std::to_string(line)+"\n"+mark("- ",s.before)+"\n"+mark("+ ",s.after)};
}
inline std::optional<Preview> checked(std::string const& old,Spec const& s){
 auto expected=reference(old,s);if(!expected)return {};
 Bytes in(16);std::array<std::string_view,4> values={old,s.before,s.after,s.file};
 for(size_t j=0;j<4;++j){auto a=values[j];uint32_t len=uint32_t(a.size());for(int k=0;k<4;++k)in[4*j+k]=uint8_t(len>>(k*8));in.insert(in.end(),a.begin(),a.end());}
 Bytes out(MaxFrameOut);auto status=dotty_patch_preview(in.data(),in.size(),out.data(),out.size());
 if(status!=1||blood_last_trap_code()!=0)return {};
 auto n=le32(out,0),d=le32(out,4);if(n>MaxFile||uint64_t(n)+d+8>out.size())return {};
 Preview actual{std::string(reinterpret_cast<char const*>(out.data()+8),n),std::string(reinterpret_cast<char const*>(out.data()+8+n),d)};
 if(actual!=*expected)return {};return actual;
}
class Root{
 ReadApi api_;uint64_t handle_=0;
 public:
 Root(ReadApi a,std::wstring const& path):api_(a){if(!a.open||!a.close||!a.identity||!a.read)throw std::runtime_error("api");handle_=a.open(units(path),path.size());if(!handle_)throw std::runtime_error("root");}
 ~Root(){if(handle_)api_.close(handle_);}
 Root(Root const&)=delete;Root& operator=(Root const&)=delete;
 Id id()const{Id i{};if(api_.identity(handle_,reinterpret_cast<uint8_t*>(&i),sizeof i))throw std::runtime_error("id");return i;}
 struct File{Id id;std::string bytes;Hash digest;};
 File read(std::wstring const& root,Id ri,std::string const& relative)const{
  auto rel=utf16(relative);Bytes b(MaxFile);Id file{};uint32_t n=0;
  if(api_.read(handle_,units(root),root.size(),idbytes(ri),sizeof ri,units(rel),rel.size(),b.data(),b.size(),&n,reinterpret_cast<uint8_t*>(&file),sizeof file)||n>b.size())throw std::runtime_error("read");
  b.resize(n);return {file,std::string(reinterpret_cast<char const*>(b.data()),b.size()),sha(b)};
 }
};
struct Token{uint64_t generation,serial,a,b,expiry;bool operator==(Token const&)const=default;};
struct Review{Token token;std::wstring root;std::string relative,diff;Hash old_digest,new_digest;size_t old_length,new_length;};
enum class Status{denied,cancelled,stale,copy_ready,apply_unsupported,undo_unsupported};
struct Receipt{Status status=Status::denied;std::string proposed_copy;};
struct Pending{Review review;Root::File old;Spec spec;Preview plan;std::wstring parent_path;std::string leaf;std::unique_ptr<Root> parent;Id parent_id;};
inline bool same_file(Root::File const& a,Root::File const& b){return same(a.id,b.id)&&same(a.digest,b.digest)&&a.bytes==b.bytes;}
// Pure host-only owner/thread state, shares authoritative generation with
// serviceprobe typed state; host dispatcher must block other modals while
// pending. No file write capability is accepted by this service.
class Gate{
 ReadApi api_;serviceprobe_ServiceState& service_;uint64_t owner_;DWORD thread_;std::wstring path_;std::string target_;
 std::unique_ptr<Root> root_;Id root_id_{};std::unique_ptr<Pending> pending_;uint64_t serial_=0;bool closed_=false;
 bool owner(uint64_t o)const{return !closed_&&o==owner_&&GetCurrentThreadId()==thread_;}
 bool tick(uint64_t o,uint64_t now){
  if(!owner(o)||dotty_service_tick(&service_,o,thread_,now)!=1||blood_last_trap_code()!=0)return false;
  if(pending_&&(pending_->review.token.generation!=service_.generation||now>pending_->review.token.expiry||service_.output.serial||service_.picker.serial))pending_.reset();
  return true;
 }
 public:
 Gate(ReadApi a,serviceprobe_ServiceState& s,uint64_t o):api_(a),service_(s),owner_(o),thread_(GetCurrentThreadId()){}
 Gate(Gate const&)=delete;Gate& operator=(Gate const&)=delete;
 bool select(uint64_t o,uint64_t now,std::wstring root,std::string relative,bool trusted_picker){
  if(!tick(o,now)||!trusted_picker||!relative_ok(relative)||service_.output.serial||service_.picker.serial)return false;
  try{auto handle=std::make_unique<Root>(api_,root);auto id=handle->id();handle->read(root,id,relative);
   if(dotty_service_revise(&service_,o,thread_,now)!=1||blood_last_trap_code()!=0)return false;
   pending_.reset();root_=std::move(handle);root_id_=id;path_=std::move(root);target_=std::move(relative);return true;
  }catch(...){return false;}
 }
 std::optional<Review> prepare(uint64_t o,uint64_t now,Spec spec,uint64_t a,uint64_t b){
  if(!tick(o,now)||!root_||pending_||service_.output.serial||service_.picker.serial||(!a&&!b)||serial_==UINT64_MAX||now>UINT64_MAX-120000||spec.file!=target_)return {};
  try{
   if(!valid(spec))return {};
   auto old=root_->read(path_,root_id_,target_);
   // Pin selected immediate parent across review, and independently compare
   // root-relative and parent-relative identity/bytes. No write handles.
   std::wstring parent_path=path_;auto leaf=target_;auto slash=leaf.rfind('/');
   if(slash!=leaf.npos){auto sub=utf16(leaf.substr(0,slash));std::replace(sub.begin(),sub.end(),L'/',L'\\');parent_path+=L"\\"+sub;leaf.erase(0,slash+1);}
   auto parent=std::make_unique<Root>(api_,parent_path);auto parent_id=parent->id();
   if(!same_file(old,parent->read(parent_path,parent_id,leaf)))return {};
   auto plan=checked(old.bytes,spec);if(!plan)return {};
   Review r{{service_.generation,++serial_,a,b,now+120000},path_,target_,plan->diff,old.digest,sha(asbytes(plan->next)),old.bytes.size(),plan->next.size()};
   pending_=std::make_unique<Pending>(Pending{r,std::move(old),std::move(spec),std::move(*plan),std::move(parent_path),std::move(leaf),std::move(parent),parent_id});return r;
  }catch(...){return {};}
 }
 Receipt approve_copy(uint64_t o,uint64_t now,Token t,bool accepted){
  if(!tick(o,now)||!pending_||!(pending_->review.token==t))return {};
  auto p=std::move(pending_);if(!accepted)return {Status::cancelled,{}};
  try{
   Root fresh(api_,path_);auto id=fresh.id();if(!same(id,root_id_)||!same(root_->id(),root_id_))return {Status::stale,{}};
   Root parent_fresh(api_,p->parent_path);
   if(!same(parent_fresh.id(),p->parent_id)||!same(p->parent->id(),p->parent_id))return {Status::stale,{}};
   auto old=fresh.read(path_,root_id_,target_);auto plan=checked(old.bytes,p->spec);
   if(!same_file(old,p->old)||!same_file(old,p->parent->read(p->parent_path,p->parent_id,p->leaf))||!plan||*plan!=p->plan)return {Status::stale,{}};
   // Return approved proposed bytes in memory ONLY, no original mutation.
   // Publication requires a separate explicit bound-output review.
   return {Status::copy_ready,std::move(p->plan.next)};
  }catch(...){return {Status::stale,{}};}
 }
 Receipt apply(uint64_t o,uint64_t now,Token t){
  if(!tick(o,now)||!pending_||!(pending_->review.token==t))return {};
  pending_.reset();return {Status::apply_unsupported,{}};
 }
 Receipt undo(uint64_t o,uint64_t now){if(!tick(o,now)||pending_)return {};return {Status::undo_unsupported,{}};}
 bool busy(uint64_t o,uint64_t now){return tick(o,now)&&bool(pending_);}
 void close(uint64_t o){if(owner(o)){pending_.reset();root_.reset();closed_=true;}}
};
}
