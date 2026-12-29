#pragma once
// Typed owner-thread host coordinator. The native shell constructs all View,
// Gesture and source snapshots only after actual local route/origin checks.
// This is not a WebMessage parser, remote authority or general command API.
#include "native-preview-service.hpp"
#include "native-office-templates.hpp"
#include "bound-batch.hpp"
namespace dotty_export_host {
using namespace dotty_prepare;using namespace dotty_batch;
enum class Panel{none,chat,reply,peek,other};
enum class Op{prepare,approve,cancel};
enum class CardKind{plain,visual,table,slides};
struct View{uint64_t owner,session,controller,local_generation,remote_generation,reply_sequence,focus_epoch;Panel panel;bool source_exact,top_frame,busy,calling;bool operator==(View const&)const=default;};
struct Gesture{View view;uint64_t serial;Op operation;Kind format;uint64_t card_id;bool native_owner_input;};
// Trusted parser snapshot for the actual currently rendered card/reply. Raw
// UTF16 includes exact displayed source; frames must be built by trusted
// native card validation/formatting, not supplied by JS page as raw bytes.
struct Card{View view;uint64_t id;CardKind kind;Bytes raw_utf16,document_frame,csv_frame,rows_frame,slides_frame;};
struct ImageGroup{View view;uint64_t id;std::vector<Selection> selected;Recipe recipe;bool allow_approximate;};
struct Request{uint64_t card_id;Kind format;std::vector<std::string> filenames;};
struct Proposal{View view;uint64_t card_id;Kind format;Review review;};
using ReadView=std::function<std::optional<View>()>;
using ReadCard=std::function<std::optional<Card>(uint64_t)>;
using ReadImages=std::function<std::optional<ImageGroup>(uint64_t)>;
struct PrintPort{ICoreWebView2Environment* env;ICoreWebView2* web;std::function<bool(std::function<bool()>,DWORD)> pump_wait;};
inline bool eligible(View const& c){return c.owner&&c.session&&c.controller&&c.local_generation&&c.remote_generation&&c.reply_sequence&&c.source_exact&&c.top_frame&&!c.busy&&!c.calling&&(c.panel==Panel::chat||c.panel==Panel::reply||c.panel==Panel::peek);}
inline std::optional<Hash> card_digest(Card const& card){
 if(!card.id||card.raw_utf16.empty()||card.raw_utf16.size()%2||card.raw_utf16.size()>48000||card.document_frame.size()>32768||card.csv_frame.size()>32768||card.rows_frame.size()>32768||card.slides_frame.size()>32768)return {};
 try{Bytes manifest;put64(manifest,card.id);put64(manifest,uint32_t(card.kind));for(auto const* b:{&card.raw_utf16,&card.document_frame,&card.csv_frame,&card.rows_frame,&card.slides_frame}){put64(manifest,b->size());puthash(manifest,sha(*b));}return sha(manifest);}catch(...){return {};}
}
inline std::optional<Bytes> card_text(Card const& card){if(card.kind==CardKind::plain||card.kind==CardKind::slides){if(!card.document_frame.empty())return {};return card.raw_utf16;}return call(Kernel::text,card.document_frame,MaxFrame);}
inline std::optional<Bytes> card_output(Card const& card,Kind kind,Context context,Current const& current,PrintPort const& print){
 if(!is_current(context,current))return {};
 try{
  if(kind==Kind::txt||kind==Kind::pdf){auto text=card_text(card);if(!text||text->empty()||text->size()%2||text->size()/2>24000)return {};
   if(kind==Kind::txt){auto out=utf16_to_utf8(*text);return Bytes(out.begin(),out.end());}
   std::wstring words;words.reserve(text->size()/2);for(size_t i=0;i<text->size();i+=2)words.push_back(wchar_t(le16(*text,i)));
   return dotty_pdf::render(print.env,print.web,words,[&]{return is_current(context,current);},print.pump_wait);
  }
  if(kind==Kind::csv&&card.kind==CardKind::table)return call(Kernel::csv,card.csv_frame,MaxFrame);
  if(kind==Kind::xlsx&&card.kind==CardKind::table)return dotty_office::build(kind,card.rows_frame);
  if(kind==Kind::pptx&&card.kind==CardKind::slides)return dotty_office::build(kind,card.slides_frame);
  return {};
 }catch(...){return {};}
}
class Host{
 View view_;Context ctx_;DWORD thread_;ReadView read_view_;ReadCard read_card_;ReadImages read_images_;PrintPort print_;Publisher publisher_;uint64_t now_,last_=0;bool closed_=false,preparing_=false;
 struct Pending{Proposal proposal;std::string manifest;std::vector<Hash> source_hashes;bool image;Recipe recipe;bool approx;};std::optional<Pending> pending_;
 bool owner()const{return GetCurrentThreadId()==thread_&&!closed_;}
 bool monotonic(uint64_t ms){if(ms<now_)return false;now_=ms;return true;}
 bool same_live()const{if(!owner())return false;try{auto current=read_view_();return current&&*current==view_&&eligible(view_);}catch(...){return false;}}
 bool gesture(Gesture const& g,Op op,uint64_t ms){if(!same_live()||g.view!=view_||g.operation!=op||!g.native_owner_input||!g.serial||g.serial<=last_||!g.card_id||!monotonic(ms))return false;last_=g.serial;return true;}
 bool invalidate(uint64_t ms,View next){if(!owner()||!monotonic(ms)||ctx_.generation==UINT64_MAX)return false;Context updated{ctx_.owner,next.session,ctx_.generation+1,next.reply_sequence};if(!publisher_.revise(ctx_,updated,ms)){closed_=true;pending_.reset();return false;}ctx_=updated;view_=next;pending_.reset();return true;}
 static std::optional<Hash> image_evidence(Selection const& s){try{if(!s.id||!same(s.digest,sha(s.bytes)))return {};Bytes frame;put64(frame,s.id);put64(frame,uint32_t(s.kind));put64(frame,s.bytes.size());puthash(frame,s.digest);return sha(frame);}catch(...){return {};}}
 static bool image_group_current(ImageGroup const& group,View const& v,uint64_t id){return group.view==v&&group.id==id&&group.recipe.valid()&&!group.selected.empty()&&group.selected.size()<=4;}
 std::optional<std::vector<Hash>> current_evidence(Pending const& pending){
  try{if(!same_live())return {};
   if(pending.proposal.format==Kind::recipe){auto bytes=canonical_recipe(pending.recipe);if(bytes.empty())return {};return std::vector<Hash>{sha(bytes)};}
   if(!pending.image){auto card=read_card_(pending.proposal.card_id);if(!card||card->view!=view_||card->id!=pending.proposal.card_id)return {};auto digest=card_digest(*card);if(!digest)return {};return std::vector<Hash>{*digest};}
   auto g=read_images_(pending.proposal.card_id);if(!g||!image_group_current(*g,view_,pending.proposal.card_id)||g->recipe.crop!=pending.recipe.crop||g->recipe.edge!=pending.recipe.edge||g->recipe.format!=pending.recipe.format||g->allow_approximate!=pending.approx)return {};
   std::vector<Hash> hashes;for(auto const& s:g->selected){if(s.context!=ctx_)return {};auto h=image_evidence(s);if(!h)return {};hashes.push_back(*h);}return hashes;
  }catch(...){return {};}
 }
 public:
 Host(AtomicApi atomic,HostApi api,View view,uint64_t now,uint64_t root_mode,std::wstring root,ReadView read_view,ReadCard read_card,ReadImages read_images,PrintPort print,std::optional<Id> selected_root=std::nullopt):view_(view),ctx_{view.owner,view.session,1,view.reply_sequence},thread_(GetCurrentThreadId()),read_view_(std::move(read_view)),read_card_(std::move(read_card)),read_images_(std::move(read_images)),print_(std::move(print)),publisher_(atomic,api,ctx_,now,root_mode,std::move(root),selected_root),now_(now){if(!same_live())throw std::runtime_error("owner view");}
 Host(Host const&)=delete;Host& operator=(Host const&)=delete;
 Context context()const{return ctx_;}
 // Called on every trusted shell transition, including pane close, new reply,
 // account/logout, route/generation/focus changes or busy/call state. A new
 // owner/controller must get a fresh instance, never reuse root authority.
 bool update(View next,uint64_t ms){if(!owner()||next.owner!=view_.owner||next.session!=view_.session||next.controller!=view_.controller||next.local_generation<view_.local_generation||next.remote_generation<view_.remote_generation||next.focus_epoch<view_.focus_epoch||!monotonic(ms))return false;if(next==view_)return true;return invalidate(ms,next);}
 bool tick(uint64_t ms){if(!owner()||!monotonic(ms))return false;if(!publisher_.tick(ctx_,ms)){closed_=true;pending_.reset();return false;}if(pending_&&ms>pending_->proposal.review.token.expiry)pending_.reset();return true;}
 std::optional<Proposal> prepare(Gesture const& g,Request const& r,uint64_t ms,uint64_t nonceA,uint64_t nonceB){
  if(!gesture(g,Op::prepare,ms)||preparing_||pending_||r.card_id!=g.card_id||r.format!=g.format||r.filenames.empty()||r.filenames.size()>4)return {};
  for(auto const& name:r.filenames)if(!app_filename(name,r.format))return {};
  struct Busy{bool& b;explicit Busy(bool& v):b(v){b=true;}~Busy(){b=false;}} busy(preparing_);
  const auto initial=view_;const auto context=ctx_;Current current=[&](Context const& c){return c==context&&ctx_==context&&view_==initial&&same_live();};
  bool issued=false;try{Batch batch;bool image=r.format==Kind::png||r.format==Kind::jpg;Recipe recipe{};bool approx=false;
   if(image){auto group=read_images_(r.card_id);if(!group||!image_group_current(*group,initial,r.card_id)||group->recipe.format!=r.format)return {};recipe=group->recipe;approx=group->allow_approximate;auto made=image_batch(context,current,group->selected,recipe,r.filenames,true,approx);if(!made)return {};batch=std::move(*made);batch.sources.clear();for(auto const& src:group->selected){auto h=image_evidence(src);if(!h)return {};batch.sources.push_back(*h);}batch.trusted_manifest+=" card="+std::to_string(r.card_id);}
   else{if(r.filenames.size()!=1)return {};auto card=read_card_(r.card_id);if(!card||card->view!=initial||card->id!=r.card_id)return {};auto hash=card_digest(*card);if(!hash)return {};auto bytes=card_output(*card,r.format,context,current,print_);if(!bytes||bytes->empty()||bytes->size()>MaxOutput)return {};batch={context,{},{{r.format,r.filenames.front(),std::move(*bytes)}},{*hash},"native exact card="+std::to_string(r.card_id)+":"+std::string(extension(r.format))};}
   if(!current(context))return {};auto token=publisher_.prepare(batch,now_,nonceA,nonceB);if(!token)return {};issued=true;auto review=publisher_.review(context,*token);if(!review){invalidate(now_,view_);return {};}
   Proposal proposal{view_,r.card_id,r.format,std::move(*review)};pending_=Pending{proposal,batch.trusted_manifest,batch.sources,image,recipe,approx};return proposal;
  }catch(...){if(issued)invalidate(now_,view_);return {};}
 }
 // Legacy PNG copy is specifically WIDTH <=1280 (not longest edge). Reuse
 // same image source digest and publisher; no silent recipe substitution.
 std::optional<Proposal> prepare_png_copy(Gesture const& g,Request const& r,uint64_t ms,uint64_t nonceA,uint64_t nonceB){
  if(!gesture(g,Op::prepare,ms)||preparing_||pending_||r.card_id!=g.card_id||g.format!=Kind::png||r.format!=Kind::png||r.filenames.size()!=1||!app_filename(r.filenames[0],Kind::png))return {};
  struct Busy{bool& b;explicit Busy(bool& v):b(v){b=true;}~Busy(){b=false;}} busy(preparing_);const auto initial=view_;const auto context=ctx_;Current current=[&](Context const& c){return c==context&&ctx_==context&&view_==initial&&same_live();};bool issued=false;
  try{auto group=read_images_(r.card_id);if(!group||!image_group_current(*group,initial,r.card_id)||group->selected.size()!=1||group->selected[0].kind!=Kind::png||group->recipe.crop!=Crop::full||group->recipe.edge!=1280||group->recipe.format!=Kind::png)return {};auto const& src=group->selected[0];auto hash=image_evidence(src);if(!hash||src.context!=context)return {};
   auto png=convert(src,current,Crop::full,0,Kind::png,true,group->allow_approximate);if(!png||png->bytes.empty()||!current(context))return {};Batch batch{context,{},{{Kind::png,r.filenames[0],std::move(png->bytes)}},{*hash},"native PNG copy width<=1280 card="+std::to_string(r.card_id)+" quality="+std::to_string(group->allow_approximate)};auto token=publisher_.prepare(batch,now_,nonceA,nonceB);if(!token)return {};issued=true;auto review=publisher_.review(context,*token);if(!review){invalidate(now_,view_);return {};}
   Proposal p{view_,r.card_id,Kind::png,std::move(*review)};pending_=Pending{p,batch.trusted_manifest,batch.sources,true,group->recipe,group->allow_approximate};return p;
  }catch(...){if(issued)invalidate(now_,view_);return {};}
 }
 // Separate typed recipe creation, reuses same bound publisher and approval
 // lifecycle. No arbitrary JSON/path, no directory creation before approval.
 std::optional<Proposal> prepare_recipe(Gesture const& g,Request const& r,Recipe recipe,uint64_t ms,uint64_t nonceA,uint64_t nonceB){
  if(!gesture(g,Op::prepare,ms)||preparing_||pending_||!recipe.valid()||r.card_id!=g.card_id||g.format!=Kind::recipe||r.format!=Kind::recipe||r.filenames.size()!=1||!app_filename(r.filenames[0],Kind::recipe))return {};
  struct Busy{bool& b;explicit Busy(bool& v):b(v){b=true;}~Busy(){b=false;}} busy(preparing_);bool issued=false;
  try{auto bytes=canonical_recipe(recipe);if(bytes.empty()||!same_live())return {};DirectoryFacts dir{};dir.kind=1;auto hash=sha(bytes);Batch batch{ctx_,dir,{{Kind::recipe,r.filenames[0],std::move(bytes)}},{hash},"native exact typed recipe="+std::to_string(uint32_t(recipe.crop))+":"+std::to_string(recipe.edge)+":"+std::string(extension(recipe.format))};auto token=publisher_.prepare(batch,now_,nonceA,nonceB);if(!token)return {};issued=true;auto review=publisher_.review(ctx_,*token);if(!review){invalidate(now_,view_);return {};}
   Proposal p{view_,r.card_id,Kind::recipe,std::move(*review)};pending_=Pending{p,batch.trusted_manifest,batch.sources,false,recipe,false};return p;
  }catch(...){if(issued)invalidate(now_,view_);return {};}
 }
 // Caller must display exact Review via trusted local modal; this accepts only
 // its actual independent native accept/cancel gesture, never page JS or text.
 Receipt resolve(Gesture const& g,Proposal const& p,bool accepted,uint64_t ms){
  Receipt denied;denied.approval_status=2;
  if(!gesture(g,accepted?Op::approve:Op::cancel,ms)||!pending_||preparing_||p.view!=view_||p.card_id!=g.card_id||p.format!=g.format||p.card_id!=pending_->proposal.card_id||p.format!=pending_->proposal.format||!same(p.review.token,pending_->proposal.review.token)||!same(p.review.manifest_hash,pending_->proposal.review.manifest_hash))return denied;
  auto const& expected=pending_->proposal.review;if(p.review.destination!=expected.destination||p.review.items.size()!=expected.items.size())return denied;for(size_t i=0;i<expected.items.size();i++){auto const& a=p.review.items[i];auto const& b=expected.items[i];if(a.filename!=b.filename||a.length!=b.length||!same(a.digest,b.digest))return denied;}
  // Re-read current immutable card/selection evidence, not the page-provided
  // approval payload. Changed source consumes denial (never writes).
  try{auto evidence=accepted?current_evidence(*pending_):std::optional<std::vector<Hash>>(pending_->source_hashes);
  auto meta=pending_->manifest;auto token=pending_->proposal.review.token;pending_.reset();return publisher_.approve(ctx_,token,accepted,evidence?std::move(*evidence):std::vector<Hash>{},meta,ms);}catch(...){invalidate(now_,view_);return denied;}
 }
 void close(uint64_t ms){if(owner()&&monotonic(ms)){publisher_.close(ctx_,ms);pending_.reset();closed_=true;}}
};
}
