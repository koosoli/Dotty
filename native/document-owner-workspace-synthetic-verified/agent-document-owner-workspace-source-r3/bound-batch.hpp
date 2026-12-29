#pragma once
// Production-shaped synthetic host: actual bound native publication and
// pure Blood approval state. Reuse shared export Batch/manifest/hash directly.
// No real UI, arbitrary picker or caller-supplied OS handles.
#include "native-export-service.hpp"
#include <memory>
#include <limits>
#include <utility>
namespace dotty_batch {
using namespace dotty_export;
struct AtomicApi{
 uint64_t(*open)(const uint16_t*,size_t);
 void(*close)(uint64_t);
 uint32_t(*identity)(uint64_t,uint8_t*,size_t);
 uint32_t(*default_probe)(uint64_t,const uint16_t*,size_t,const uint8_t*,size_t,uint64_t*);
 uint32_t(*default_create)(uint64_t,const uint16_t*,size_t,const uint8_t*,size_t,uint64_t*,uint32_t);
 uint32_t(*output_probe)(uint64_t,const uint16_t*,size_t,const uint8_t*,size_t,uint32_t,uint64_t*);
 uint32_t(*output_create)(uint64_t,const uint16_t*,size_t,const uint8_t*,size_t,uint32_t,uint64_t*,uint32_t);
 uint32_t(*publish)(uint64_t,const uint16_t*,size_t,const uint8_t*,size_t,uint64_t,const uint8_t*,size_t,uint32_t,const uint16_t*,size_t,const uint8_t*,size_t,uint32_t);
};
struct HostApi{ServiceApi service;decltype(&dotty_service_close) close;int32_t(*trap)();};
inline const uint16_t* units(std::wstring const& s){static_assert(sizeof(wchar_t)==2);return reinterpret_cast<const uint16_t*>(s.data());}
inline const uint8_t* idbytes(Id const& i){static_assert(sizeof(Id)==24);return reinterpret_cast<const uint8_t*>(&i);}
class Handle{
 AtomicApi const* api_=nullptr;uint64_t h_=0;
 public:
 Handle()=default;Handle(AtomicApi const& a,uint64_t h):api_(&a),h_(h){}
 ~Handle(){if(h_)api_->close(h_);}
 Handle(Handle const&)=delete;Handle& operator=(Handle const&)=delete;
 Handle(Handle&& o)noexcept:api_(o.api_),h_(std::exchange(o.h_,0)){}
 Handle& operator=(Handle&& o)noexcept{if(this!=&o){if(h_)api_->close(h_);api_=o.api_;h_=std::exchange(o.h_,0);}return *this;}
 uint64_t get()const{return h_;}explicit operator bool()const{return h_!=0;}
 Id id()const{Id i{};if(!h_||api_->identity(h_,reinterpret_cast<uint8_t*>(&i),sizeof i))throw std::runtime_error("identity refused");return i;}
};
inline Handle open(AtomicApi const& api,std::wstring const& path){
 auto h=api.open(units(path),path.size());if(!h)throw std::runtime_error("root refused");return Handle(api,h);
}
struct ChildError:std::runtime_error{uint32_t status;explicit ChildError(uint32_t s):std::runtime_error("fixed child refused"),status(s){}};
inline Handle child(AtomicApi const& api,Handle const& base,std::wstring const& path,Id const& id,int kind,bool create){
 uint64_t h=0;uint32_t code=0;
 if(kind==-1)code=create?api.default_create(base.get(),units(path),path.size(),idbytes(id),sizeof id,&h,1):
                         api.default_probe(base.get(),units(path),path.size(),idbytes(id),sizeof id,&h);
 else code=create?api.output_create(base.get(),units(path),path.size(),idbytes(id),sizeof id,uint32_t(kind),&h,1):
                   api.output_probe(base.get(),units(path),path.size(),idbytes(id),sizeof id,uint32_t(kind),&h);
 Handle result(api,h);
 if(bool(h)!=(code==0))throw std::runtime_error("invalid child ABI");
 if(code==1&&!create)return {};
 if(code)throw ChildError(code);
 return result;
}
struct RootSelection{std::wstring path;uint64_t mode;Id root;};
struct BoundDirs{
 Handle anchor,workspace,target;
 std::wstring workspace_path;
 DirectoryFacts facts{};
 uint64_t base()const{return workspace?workspace.get():anchor.get();}
};
inline BoundDirs preview_dirs(AtomicApi const& a,RootSelection const& selection,uint32_t kind){
 if(kind>1)throw std::runtime_error("kind");
 BoundDirs d;d.anchor=open(a,selection.path);if(!same(d.anchor.id(),selection.root))throw std::runtime_error("root changed");
 d.workspace_path=selection.path;d.facts.root=selection.root;d.facts.kind=kind;
 if(selection.mode==1){
  d.workspace=child(a,d.anchor,selection.path,selection.root,-1,false);
  d.workspace_path+=L"\\Dotty";
  d.facts.workspace_present=bool(d.workspace);
  if(d.workspace)d.facts.workspace=d.workspace.id();
 }else{d.facts.workspace_present=true;d.facts.workspace=selection.root;}
 if(d.facts.workspace_present){
  Handle const& base=d.workspace?d.workspace:d.anchor;
  d.target=child(a,base,d.workspace_path,d.facts.workspace,int(kind),false);
  d.facts.target_present=bool(d.target);
  if(d.target)d.facts.target=d.target.id();
 }
 return d;
}
inline bool same_facts(DirectoryFacts const& a,DirectoryFacts const& b){
 return same(a.root,b.root)&&a.workspace_present==b.workspace_present&&same(a.workspace,b.workspace)&&
 a.target_present==b.target_present&&same(a.target,b.target)&&a.kind==b.kind;
}
// Bind exact UTF16 root/workspace path (without lossy conversion) and
// original trusted UTF8 source/context options manifest into image agent's
// shared ordered Batch binding. Domain + length framing, no raw concatenation.
inline std::string path_manifest(RootSelection const& r,std::wstring const& workspace,std::string_view metadata){
 Bytes b;putstr(b,"Dotty.BoundBatch.Path.v1");put64(b,r.mode);
 auto wide=[&](std::wstring const& x){if(x.size()>480)throw std::runtime_error("path size");put64(b,x.size());for(wchar_t c:x){b.push_back(uint8_t(c));b.push_back(uint8_t(c>>8));}};
 wide(r.path);wide(workspace);putstr(b,metadata);auto digest=sha(b);
 return std::string("Dotty.BoundBatch.v1:")+std::string(reinterpret_cast<const char*>(&digest),sizeof digest);
}
enum class ItemStatus{not_attempted,saved,failed,uncertain};
struct ItemReceipt{std::string filename;ItemStatus status=ItemStatus::not_attempted;uint32_t native_status=0;};
struct Receipt{
 uint32_t approval_status=0;bool setup_failed=false;uint32_t setup_native_status=0;std::vector<ItemReceipt> items;
};
struct PreviewItem{std::string filename;size_t length;Hash digest;};
struct Review{std::wstring destination;Token token;Hash manifest_hash;std::vector<PreviewItem> items;};
struct Pending{
 BoundDirs dirs;
 Batch batch;
 Token token;
 std::string original_manifest;
 bool reviewed=false;
};
class Publisher{
 AtomicApi atomic_;HostApi host_;serviceprobe_ServiceState state_{};
 Context context_;DWORD thread_;RootSelection root_;
 std::unique_ptr<Pending> pending_;bool poisoned_=false;
 bool owner(Context c)const{return !poisoned_&&GetCurrentThreadId()==thread_&&c==context_&&c.generation==state_.generation;}
 bool safe(){if(host_.trap()!=0){poisoned_=true;pending_.reset();return false;}return true;}
 void reconcile(){if(!state_.output.serial)pending_.reset();}
 bool advance(Context c,uint64_t now){
  if(!owner(c))return false;
  auto status=host_.service.tick(&state_,c.owner,thread_,now);
  if(!safe())return false;
  reconcile();return status==1;
 }
 public:
 Publisher(AtomicApi a,HostApi h,Context c,uint64_t now,uint64_t mode,std::wstring path,std::optional<Id> selected_root=std::nullopt):
  atomic_(a),host_(h),context_(c),thread_(GetCurrentThreadId()){
  if(mode>1||c.generation!=1)throw std::runtime_error("mode/generation");
  if(!atomic_.open||!atomic_.close||!atomic_.identity||!atomic_.default_probe||!atomic_.default_create||!atomic_.output_probe||!atomic_.output_create||!atomic_.publish||!host_.service.init||!host_.service.prepare||!host_.service.approve||!host_.service.revise||!host_.service.tick||!host_.service.reset||!host_.close||!host_.trap)throw std::runtime_error("native API missing");
  auto anchor=open(atomic_,path);auto identity=anchor.id();if(selected_root&&!same(identity,*selected_root))throw std::runtime_error("selected root changed");root_={std::move(path),mode,identity};
  if(host_.service.init(&state_,c.owner,thread_,now,mode,&root_.root)!=1||!safe())throw std::runtime_error("init");
 }
 Publisher(Publisher const&)=delete;Publisher& operator=(Publisher const&)=delete;
 bool tick(Context c,uint64_t now){return advance(c,now);}
 bool revise(Context current,Context next,uint64_t now){
  if(!owner(current)||current.owner!=next.owner||current.generation==UINT64_MAX||next.generation!=current.generation+1)return false;
  auto status=host_.service.revise(&state_,current.owner,thread_,now);
  if(!safe())return false;reconcile();if(status==1)context_=next;return status==1;
 }
 bool reset(Context current,Context next,uint64_t now,uint64_t mode,std::wstring path,std::optional<Id> selected_root=std::nullopt){
  if(!owner(current)||current.owner!=next.owner||mode>1||current.generation==UINT64_MAX||next.generation!=current.generation+1)return false;
  try{
   auto h=open(atomic_,path);auto identity=h.id();if(selected_root&&!same(identity,*selected_root))return false;RootSelection next_root{std::move(path),mode,identity};
   auto status=host_.service.reset(&state_,current.owner,thread_,now,mode,&next_root.root);
   if(!safe())return false;reconcile();if(status!=1)return false;root_=std::move(next_root);context_=next;return true;
  }catch(...){return false;}
 }
 std::optional<Token> prepare(Batch batch,uint64_t now,uint64_t nonceA,uint64_t nonceB){
  if(!advance(batch.context,now)||pending_)return {};
  try{
   auto dirs=preview_dirs(atomic_,root_,batch.dir.kind);
   batch.dir=dirs.facts;auto metadata=batch.trusted_manifest;batch.trusted_manifest=path_manifest(root_,dirs.workspace_path,metadata);
   auto b=binding(batch);if(!b)return {};
   // Allocate pending snapshot before invoking pure prepare (avoid leaving
   // typed ticket issued but host storage missing on allocation failure).
   auto pending=std::make_unique<Pending>(Pending{std::move(dirs),std::move(batch),{},std::move(metadata)});
   auto status=host_.service.prepare(&state_,context_.owner,thread_,now,nonceA,nonceB,&*b);
   if(!safe()||status!=1){reconcile();return {};}
   pending->token=state_.output;pending_=std::move(pending);return state_.output;
  }catch(...){return {};}
 }
 std::optional<Review> review(Context c,Token token){
  if(!owner(c)||!pending_||!same(pending_->token,token))return {};
  auto& p=*pending_;Review result{p.dirs.workspace_path+(p.dirs.facts.kind?L"\\workflows":L"\\outputs"),token,state_.binding.manifest_hash,{}};
  result.items.reserve(p.batch.outputs.size());for(auto const& item:p.batch.outputs)result.items.push_back({item.filename,item.bytes.size(),sha(item.bytes)});
  p.reviewed=true;return result;
 }
 Receipt approve(Context c,Token token,bool accepted,std::vector<Hash> current_sources,std::string metadata,uint64_t now){
  Receipt receipt;
  if(!advance(c,now)||!pending_||!same(pending_->token,token)){receipt.approval_status=2;return receipt;}
  auto& p=*pending_;
  // Actual re-probe before grant, verify same selected identity, any unexpected
  // child already present after missing preview consumes denial (strict create
  // later additionally protects race between this recheck and commit).
  serviceprobe_Binding invalid{};std::optional<serviceprobe_Binding> evidence;
  if(accepted&&p.reviewed){
   try{
    auto recheck=preview_dirs(atomic_,root_,p.dirs.facts.kind);
    if(same_facts(p.dirs.facts,recheck.facts)){
     auto manifest=path_manifest(root_,p.dirs.workspace_path,metadata);
     evidence=binding(p.batch,c,recheck.facts,current_sources,manifest);
    }
   }catch(...){evidence.reset();}
  }
  // Prepare exact ordered item receipt allocation before grant/commit.
  std::vector<std::wstring> names;names.reserve(p.batch.outputs.size());receipt.items.reserve(p.batch.outputs.size());
  for(auto const& item:p.batch.outputs){receipt.items.push_back({item.filename});names.emplace_back(item.filename.begin(),item.filename.end());}
  auto status=host_.service.approve(&state_,c.owner,thread_,now,&token,accepted?1:0,evidence?&*evidence:&invalid);
  receipt.approval_status=status;
  if(!safe()){receipt.approval_status=0;return receipt;}
  if(status!=1){reconcile();return receipt;}
  auto granted=std::move(pending_); // One-shot state consumed before writes.
  auto& d=granted->dirs;
  try{
   // Create missing default workspace and destination once for whole ordered
   // batch. If present-at-preview, keep exact pinned original handles.
   if(!d.facts.workspace_present){
    d.workspace=child(atomic_,d.anchor,root_.path,root_.root,-1,true);
    d.facts.workspace=d.workspace.id();d.facts.workspace_present=true;
   }
   Handle const& base=d.workspace?d.workspace:d.anchor;
   if(!d.facts.target_present){
    d.target=child(atomic_,base,d.workspace_path,d.facts.workspace,int(d.facts.kind),true);
    d.facts.target=d.target.id();d.facts.target_present=true;
   }
   for(size_t i=0;i<granted->batch.outputs.size();++i){
    auto const& output=granted->batch.outputs[i];auto const& name=names[i];
    // Native adapter revalidates exact held identities/path before each item,
    // exclusive staging and nonreplace commit. Do not retry failed item.
    uint32_t result=atomic_.publish(base.get(),units(d.workspace_path),d.workspace_path.size(),idbytes(d.facts.workspace),sizeof(Id),
        d.target.get(),idbytes(d.facts.target),sizeof(Id),d.facts.kind,units(name),name.size(),output.bytes.data(),output.bytes.size(),1);
    auto& item=receipt.items[i];item.native_status=result;
    if(result==0)item.status=ItemStatus::saved;
    else{item.status=result==9?ItemStatus::uncertain:ItemStatus::failed;break;}
   }
  }catch(ChildError const& error){receipt.setup_failed=true;receipt.setup_native_status=error.status;}
  catch(...){receipt.setup_failed=true;}
  // Exact ordered receipts: successful prefix remains; failed/uncertain item
  // not automatically retried/deleted; suffix explicitly not attempted.
  return receipt;
 }
 void close(Context c,uint64_t now){
  if(!owner(c))return;
  host_.close(&state_,c.owner,thread_,now);safe();pending_.reset();poisoned_=true;
 }
};
}
