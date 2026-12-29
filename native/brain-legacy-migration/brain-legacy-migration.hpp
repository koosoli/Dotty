#pragma once
#include "brain-draft.hpp"
namespace dotty_brain {
using dotty_preview_lifecycle::LegacyReadApi;
using dotty_preview_lifecycle::LegacyHandle;
using dotty_preview_lifecycle::LegacyContents;
using dotty_preview_lifecycle::legacy_open;
using dotty_preview_lifecycle::legacy_read;
struct MigrationToken{uint64_t generation,serial,a,b,expiry;bool operator==(MigrationToken const&)const=default;};
struct MigrationReview{MigrationToken token;Text source,draft;Hash source_digest;size_t source_length;};
struct MigrationPending{MigrationReview review;LegacyHandle root;Text root_path;Id root_id,source_id;};
inline std::optional<Text> extract_legacy_brain(dotty_export::Bytes raw){
 // Own user draft only; old prefs may contain unrelated private fields.
 // Wipe temporary raw/text buffers best effort; never return whole JSON.
 Text text,prepared;
 struct WipeText{Text& t;~WipeText(){wipe(t);}} text_guard{text},prepared_guard{prepared};
 try{
  text=dotty_settings::utf8_strict(std::string_view(reinterpret_cast<char const*>(raw.data()),raw.size()));
  dotty_private_record::wipe(raw);if(!text.empty()&&text.front()==0xfeff)text.erase(text.begin());
  prepared=dotty_settings::preparse(text);wipe(text);
  auto object=dotty_settings::JsonObject::Parse(prepared);wipe(prepared);
  if(!object.HasKey(L"brainText"))return {};
  auto value=object.GetNamedValue(L"brainText");
  if(value.ValueType()!=winrt::Windows::Data::Json::JsonValueType::String)return {};
  auto draft=instruction(Text(value.GetString()));if(draft.empty())return {};return draft;
 }catch(...){dotty_private_record::wipe(raw);return {};}
}
// Separate explicit local migration. No discovery, no user-path argument
// from remote/model, no generic profile access, never reads unless host
// already obtained exact source read approval. Only first empty Brain store.
class LegacyMigration{
 Store& store_;LegacyReadApi api_;uint64_t owner_,serial_=0,last_=0;DWORD thread_;
 std::vector<Text> allowed_;std::unique_ptr<MigrationPending> pending_;
 bool owner(uint64_t o)const{return o==owner_&&thread_==GetCurrentThreadId();}
 void clear(){if(pending_)wipe(pending_->review.draft);pending_.reset();}
 bool advance(uint64_t o,uint64_t current_generation,uint64_t now){
  if(!owner(o)||!current_generation||now<last_)return false;last_=now;
  if(pending_&&(pending_->review.token.generation!=current_generation||now>pending_->review.token.expiry))clear();
  return true;
 }
 public:
 LegacyMigration(Store& store,LegacyReadApi api,uint64_t owner,std::vector<Text> trusted_legacy_app_roots):store_(store),api_(api),owner_(owner),thread_(GetCurrentThreadId()),allowed_(std::move(trusted_legacy_app_roots)){
  if(!owner_||allowed_.size()>2||!api_.open||!api_.close||!api_.identity||!api_.read)throw std::runtime_error("legacy Brain scope");
 }
 ~LegacyMigration(){clear();}
 LegacyMigration(LegacyMigration const&)=delete;LegacyMigration& operator=(LegacyMigration const&)=delete;
 std::optional<MigrationReview> prepare(uint64_t o,uint64_t generation,uint64_t now,Text source,bool exact_visible_brain,bool explicit_local_source_read,uint64_t a,uint64_t b){
  if(!advance(o,generation,now)||!exact_visible_brain||!explicit_local_source_read||pending_||(!a&&!b)||serial_==UINT64_MAX||now>UINT64_MAX-120000)return {};
  auto target=store_.read(o,true);if(!target.ok||target.sequence!=0||!target.text.empty())return {};
  auto root_path=std::find_if(allowed_.begin(),allowed_.end(),[&](Text const& p){return source==p+L"\\dotty-settings.json";});
  if(root_path==allowed_.end())return {};
  try{
   auto root=legacy_open(api_,*root_path);auto id=root.identity();auto r=legacy_read(api_,root,*root_path,id);auto len=r.raw.size();
   auto draft=extract_legacy_brain(std::move(r.raw));if(!draft)return {};
   MigrationReview review{{generation,++serial_,a,b,now+120000},std::move(source),std::move(*draft),r.digest,len};
   pending_=std::make_unique<MigrationPending>(MigrationPending{review,std::move(root),*root_path,id,r.id});return review;
  }catch(...){return {};}
 }
 SaveResult approve(uint64_t o,uint64_t generation,uint64_t now,MigrationToken token,bool exact_visible_brain,bool accepted){
  if(!advance(o,generation,now)||!exact_visible_brain||!pending_||!(pending_->review.token==token))return {};
  auto p=std::move(pending_);if(!accepted){wipe(p->review.draft);return {};}
  try{
   auto target=store_.read(o,true);if(!target.ok||target.sequence!=0||!target.text.empty()){wipe(p->review.draft);return {};}
   auto fresh_root=legacy_open(api_,p->root_path);if(!same(fresh_root.identity(),p->root_id)||!same(p->root.identity(),p->root_id)){wipe(p->review.draft);return {};}
   auto r=legacy_read(api_,p->root,p->root_path,p->root_id);auto len=r.raw.size();
   if(len!=p->review.source_length||!same(r.id,p->source_id)||!same(r.digest,p->review.source_digest)){dotty_private_record::wipe(r.raw);wipe(p->review.draft);return {};}
   auto fresh=extract_legacy_brain(std::move(r.raw));if(!fresh||*fresh!=p->review.draft){if(fresh)wipe(*fresh);wipe(p->review.draft);return {};}
   wipe(p->review.draft);return store_.save(o,std::move(*fresh),0,true,false);
  }catch(...){wipe(p->review.draft);return {};}
 }
 void cancel(uint64_t o){if(owner(o))clear();}
 bool busy()const{return bool(pending_);}
};
}
