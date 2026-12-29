// Parent-owned native operation coordinator. No browser navigation, profile,
// filesystem, network or UI access itself. Production COM adapter remains
// source-authoritative; this owns lifecycle, typed status and operation policy.
#include "transport.cpp"
#include <set>
#include <limits>
namespace dotty_controller {
using namespace dotty_bridge;
using namespace dotty_transport;
using std::wstring;using std::wstring_view;
enum class Link {unselected,closed,loading,wrong_route,bound,verified,crashed};
enum class Review {none,send,choice,attachment,marker};
enum class Phase {planned,dispatched};
enum class Finish {ignored,read,confirmed,waiting,refused,review};
struct Source {
 uint64_t controller=0;
 wstring actual_url;
 bool top_frame=false;
};
struct Action {
 Op op;
 bool user_gesture=false; // only a trusted local app event sets this bit
 bool hidden=false;
 wstring text,label,row,nonce;
 bool display_read_authorized=false; // Host-owned, not a WebMessage argument or user gesture.
};
struct Command {
 Stamp stamp{};
 uint64_t controller=0;
 Request request{};
 wstring command_nonce;
 uint64_t deadline=0;
};
struct Begin {
 Disposition decision=Disposition::reject;
 std::optional<Command> command;
};
struct Pending {Command command;Phase phase=Phase::planned;};
struct ReviewInfo {Review reason=Review::none;wstring selected_id;};
struct Snapshot {
 Link link=Link::unselected;
 uint32_t generation=0;
 bool pending=false,connected=false,review_required=false,has_status=false;
 Review review=Review::none;
 TransferPhase transfer=TransferPhase::empty;
 bool observer_installed=false,marker_cleanup=false;
};
struct Selection {wstring token;vector<FileMeta> files;};
struct Cleanup {uint32_t generation;wstring marker;};
class Coordinator {
 uint64_t controller_=0;
 uint32_t generation_=0,ticket_=0;
 Link link_=Link::unselected;
 wstring selected_,bound_url_,command_nonce_;
 std::optional<Status> status_;
 std::optional<Pending> pending_;
 std::optional<Selection> selection_;
 ReviewInfo review_;
 Transfer transfer_;
 Observation observer_;
 std::optional<Cleanup> cleanup_;
 std::set<std::pair<wstring,wstring>> attempted_choices_;
 bool attempts_full_=false;
 uint64_t upload_deadline_=0;
 std::optional<History> history_;
 std::optional<Preview> preview_;
 std::optional<Rect> rect_;
 static bool mutates(Op op){return op==Op::send||op==Op::send_attached||op==Op::choice||op==Op::prepare||op==Op::attachment_clear;}
 static Review review_for(Op op){
  if(op==Op::send)return Review::send;
  if(op==Op::choice)return Review::choice;
  if(op==Op::attachment_clear)return Review::marker;
  return Review::attachment;
 }
 bool transfer_active()const{return transfer_.phase==TransferPhase::prepared||transfer_.phase==TransferPhase::issued||transfer_.phase==TransferPhase::verified||transfer_.phase==TransferPhase::consumed;}
 void require_review(Review reason){
  // First uncertain side effect remains the reason to review. Never silently
  // erase a previous selection's unresolved action on rebind/crash.
  if(review_.reason==Review::none){review_.reason=reason;review_.selected_id=selected_;}
 }
 void discard_results(){history_.reset();preview_.reset();rect_.reset();}
 void refresh_required(){status_.reset();if(link_==Link::verified)link_=Link::bound;}
 void block_transfer(){if(transfer_active()){require_review(Review::attachment);transfer_.invalidate();}upload_deadline_=0;selection_.reset();}
 void invalidate(Link next){
  if(pending_&&pending_->phase==Phase::dispatched&&mutates(pending_->command.request.op))require_review(review_for(pending_->command.request.op));
  block_transfer();pending_.reset();selection_.reset();transfer_=Transfer{};cleanup_.reset();observer_={};status_.reset();discard_results();bound_url_.clear();
  if(generation_==std::numeric_limits<uint32_t>::max())throw std::runtime_error("controller generation exhausted: restart");
  generation_++;ticket_=0;link_=next;
 }
 bool source_matches(Source const& s)const{
  return controller_&&s.controller==controller_&&s.top_frame&&!selected_.empty()&&!bound_url_.empty()&&
         s.actual_url==bound_url_&&exact_route(s.actual_url,selected_)&&(link_==Link::bound||link_==Link::verified);
 }
 bool pending_matches(Stamp stamp,Source const& s)const{
  return pending_&&source_matches(s)&&pending_->command.controller==controller_&&
         accept(pending_->command.stamp,stamp,true,true);
 }
 bool trusted_status()const{return link_==Link::verified&&status_&&status_->connected;}
 static uint64_t deadline_after(uint64_t now,uint64_t delta){return now>std::numeric_limits<uint64_t>::max()-delta?std::numeric_limits<uint64_t>::max():now+delta;}
 Finish uncertain(Op op){
  if(mutates(op)||op==Op::attachment_status){require_review(review_for(op));block_transfer();}
  if(op==Op::observe||op==Op::observe_clear)observer_={};
  if(mutates(op))refresh_required();
  pending_.reset();discard_results();
  return review_.reason==Review::none?Finish::refused:Finish::review;
 }
 public:
 bool bound_source(Source const& s)const{return source_matches(s);}
 Snapshot snapshot()const{return {link_,generation_,bool(pending_),trusted_status(),review_.reason!=Review::none,bool(status_),review_.reason,transfer_.phase,observer_.installed,bool(cleanup_)};}
 const std::optional<Status>& last_status()const{return status_;}
 const std::optional<History>& last_history()const{return history_;}
 const std::optional<Preview>& last_preview()const{return preview_;}
 const std::optional<Rect>& last_rect()const{return rect_;}
 // Accept a selection only from app-owned settings or explicit local chooser.
 bool select(wstring id,bool owner_authorized){
  if(!owner_authorized||!id_ok(id))return false;
  invalidate(controller_?Link::loading:Link::closed);selected_=std::move(id);return true;
 }
 bool attach(uint64_t controller_id,wstring nonce){
  if(!controller_id||!nonce_ok(nonce)||controller_id==controller_)return false;
  invalidate(selected_.empty()?Link::unselected:Link::loading);controller_=controller_id;command_nonce_=std::move(nonce);return true;
 }
 bool navigating(uint64_t controller_id){
  if(!controller_||controller_id!=controller_)return false;
  invalidate(selected_.empty()?Link::unselected:Link::loading);return true;
 }
 bool navigation_complete(Source const& source){
  if(!controller_||source.controller!=controller_||!source.top_frame||link_!=Link::loading)return false;
  if(selected_.empty()||!exact_route(source.actual_url,selected_)){link_=Link::wrong_route;return false;}
  bound_url_=source.actual_url;link_=Link::bound;return true;
 }
 bool lost(uint64_t controller_id,bool crashed){
  if(!controller_||controller_id!=controller_)return false;
  invalidate(crashed?Link::crashed:Link::closed);controller_=0;command_nonce_.clear();return true;
 }
 // Only after the owner has reviewed/discarded the real original composer.
 // A caller may still need to navigate back to the old selected Dot to clear it.
 bool acknowledge_review(Source const& source,bool official_visible,bool explicit_user_confirmed){
  if(review_.reason==Review::none||pending_||!official_visible||!explicit_user_confirmed||source.controller!=controller_||!source.top_frame||!exact_route(source.actual_url,review_.selected_id))return false;
  review_={};transfer_=Transfer{};selection_.reset();cleanup_.reset();refresh_required();return true;
 }
 // File picker returns a host-generated token and metadata only. Real file
 // paths/handles and unchanged identity checks stay in the OS-owned host.
 bool select_files(Source const& source,wstring token,vector<FileMeta> files,bool explicit_picker){
  if(!source_matches(source)||!explicit_picker||pending_||review_.reason!=Review::none||cleanup_||transfer_active()||!nonce_ok(token)||!files_json(files))return false;
  selection_=Selection{std::move(token),std::move(files)};return true;
 }
 bool issue_transfer(Source const& source,wstring_view token,vector<FileMeta> const& current,bool files_revalidated,uint64_t now){
  if(pending_||review_.reason!=Review::none||!source_matches(source)||!selection_)return false;
  if(!transfer_.issue(generation_,source.actual_url,true,token,current,files_revalidated))return false;
  upload_deadline_=deadline_after(now,30000);return true; // marked issued BEFORE actual CDP; no retry
 }
 void transfer_failed(Source const& source){
  if(source_matches(source)&&transfer_active()){block_transfer();refresh_required();}
 }
 Begin begin(Action const& action,Source const& source,uint64_t now){
  if(!source_matches(source)||pending_)return {};
  const auto op=action.op;
  if(action.display_read_authorized&&(op!=Op::image_data||action.user_gesture||!trusted_status()||transfer_active()||selection_||status_->attachments||action.row!=status_->image_id||action.row!=status_->assistant_id||action.row.empty()||!status_->latest))return {};
  // Read status while a review is pending; all mutations require official review.
  const bool safe_read=op==Op::status||op==Op::follow||op==Op::history||op==Op::observe||op==Op::observe_clear;
  if(review_.reason!=Review::none&&!safe_read)return {Disposition::official,{}};
  if(cleanup_&&op!=Op::attachment_clear&&!safe_read)return {};
  if(op!=Op::status&&op!=Op::follow&&op!=Op::observe&&op!=Op::observe_clear&&!trusted_status())return {};
  if((op==Op::send||op==Op::choice)&&transfer_active())return {};
  Request req{op,selected_,bound_url_};req.status=status_.value_or(Status{});req.gesture=action.user_gesture;req.hidden=action.hidden;req.display_read_authorized=action.display_read_authorized;
  req.text=action.text;req.label=action.label;req.row=action.row;req.nonce=action.nonce;
  if(op==Op::send&&(!action.user_gesture||!req.status.ready||req.status.call==Call::unknown||selection_))return {};
  if(op==Op::choice){
   if(!action.user_gesture||!req.status.card)return {};
   req.attempted=req.status.card->kind!=Kind::setup&&req.status.call!=Call::unknown&&(attempts_full_||attempted_choices_.contains({selected_,req.status.card->id}));
  }
  if(op==Op::prepare){
   if(!action.user_gesture||!selection_||transfer_.phase!=TransferPhase::empty||!req.status.ready||req.status.call!=Call::inactive)return {};
   req.files=selection_->files;
  }else if(op==Op::attachment_status||op==Op::send_attached){
   if(!selection_||!transfer_active()||req.status.call!=Call::inactive)return {};
   if(op==Op::attachment_status&&transfer_.phase!=TransferPhase::issued)return {};
   if(op==Op::send_attached&&(transfer_.phase!=TransferPhase::verified||!action.user_gesture||!req.status.ready))return {};
   // Polling an already explicitly armed selected transfer does not require
   // another user gesture; sending still does.
   req.gesture=true;req.nonce=transfer_.marker;req.files=selection_->files;req.attachment_bound=true;req.attachment_ready=transfer_.phase==TransferPhase::verified;
  }else if(op==Op::attachment_clear){
   if(!cleanup_||cleanup_->generation!=generation_)return {};
   req.nonce=cleanup_->marker;req.attachment_bound=true;
  }
  auto script=build(req);
  if(script.disposition!=Disposition::execute)return {script.disposition,{}};
  if(ticket_==std::numeric_limits<uint32_t>::max())return {};
  Command command{{generation_,++ticket_,uint32_t(op)},controller_,std::move(req),command_nonce_,deadline_after(now,20000)};
  pending_=Pending{command,Phase::planned};discard_results();
  return {Disposition::execute,command};
 }
 // Set before actual ExecuteScript call. If its HRESULT/callback is lost,
 // treat any mutation as uncertain, do not automatically reissue.
 bool dispatch(Stamp stamp,Source const& source){
  if(!pending_matches(stamp,source)||pending_->phase!=Phase::planned)return false;
  auto& r=pending_->command.request;
  if(r.op==Op::choice&&r.status.card){
   if(attempted_choices_.size()>=128){attempts_full_=true;pending_.reset();return false;}
   if(!attempted_choices_.insert({selected_,r.status.card->id}).second){pending_.reset();return false;}
  }
  if(r.op==Op::send_attached&&!transfer_.consume(generation_,source.actual_url,true,r.nonce,r.files)){pending_.reset();return false;}
  pending_->phase=Phase::dispatched;return true;
 }
 std::optional<Command> planned(Stamp stamp,Source const& source)const{
  if(!pending_matches(stamp,source)||pending_->phase!=Phase::planned)return {};return pending_->command;
 }
 std::optional<Command> poll(Stamp stamp,Source const& source)const{
  if(!pending_matches(stamp,source)||pending_->phase!=Phase::dispatched)return {};
  return pending_->command;
 }
 Finish cancel(Stamp stamp,Source const& source){
  if(!pending_matches(stamp,source))return Finish::ignored;
  if(pending_->phase==Phase::planned){pending_.reset();return Finish::refused;}
  auto op=pending_->command.request.op;
  if(mutates(op)||op==Op::attachment_status)return uncertain(op);
  if(op==Op::observe||op==Op::observe_clear)observer_={};
  pending_.reset();return Finish::refused;
 }
 Finish tick(uint64_t now){
  if(pending_&&now>=pending_->command.deadline){
   if(pending_->phase==Phase::planned){pending_.reset();return Finish::refused;}
   return uncertain(pending_->command.request.op);
  }
  if(upload_deadline_&&now>=upload_deadline_&&(transfer_.phase==TransferPhase::issued||transfer_.phase==TransferPhase::prepared)){block_transfer();refresh_required();return Finish::review;}
  return Finish::ignored;
 }
 Finish complete(Stamp stamp,Source const& source,wstring_view raw,uint64_t now,Viewport viewport={}){
  if(!pending_matches(stamp,source)||pending_->phase!=Phase::dispatched)return Finish::ignored;
  auto op=pending_->command.request.op;
  if(now>=pending_->command.deadline)return uncertain(op);
  Request req=pending_->command.request;
  GateWire gate_wire{stamp,stamp,1,1};
  try{
   if(op==Op::status||op==Op::follow){
    auto s=status_from(raw);if(!s){refresh_required();return uncertain(op);}
    status_=std::move(s);link_=status_->connected?Link::verified:Link::bound;
    pending_.reset();return Finish::read;
   }
   if(op==Op::send||op==Op::send_attached){
    auto s=send_from(raw);if(!s||!s->confirmed||!s->submitted||!s->ok)return uncertain(op);
    if(op==Op::send_attached){cleanup_=Cleanup{generation_,req.nonce};transfer_=Transfer{};selection_.reset();upload_deadline_=0;}
    pending_.reset();refresh_required();return Finish::confirmed;
   }
   if(op==Op::choice||op==Op::read||op==Op::attachment_clear||op==Op::observe_clear){
    auto v=JsonValue::Parse(hstring(raw));if(v.ValueType()!=JsonValueType::Boolean||!v.GetBoolean())return uncertain(op);
    if(op==Op::attachment_clear){cleanup_.reset();refresh_required();}
    if(op==Op::choice)refresh_required();
    if(op==Op::observe_clear)observer_={};
    pending_.reset();return Finish::confirmed;
   }
   if(op==Op::prepare){
    auto prepared=attachment_from(raw,Op::prepare,req.nonce);
    if(!prepared||!selection_||!transfer_.prepare(gate_wire,source.actual_url,selected_,req.nonce,selection_->token,selection_->files,*prepared,true))return uncertain(op);
    upload_deadline_=deadline_after(now,30000);pending_.reset();return Finish::waiting;
   }
   if(op==Op::attachment_status){
    if(!upload_deadline_||now>=upload_deadline_)return uncertain(op);
    auto state=attachment_from(raw,Op::attachment_status,req.nonce);if(!state)return uncertain(op);
    if(state->ready){
     if(!transfer_.observe(gate_wire,source.actual_url,req.nonce,raw))return uncertain(op);
     upload_deadline_=0;pending_.reset();return Finish::read;
    }
    // A recognised pending preview may be re-read using a new read-only stamp.
    // Unknown/failure reasons remain conservative rather than guessing success.
    if(state->reason!=L"attachment-upload-in-progress"&&state->reason!=L"attachment-previews-unconfirmed"&&state->reason!=L"attachment-send-not-ready")return uncertain(op);
    pending_.reset();return Finish::waiting;
   }
   if(op==Op::observe){
    auto v=JsonObject::Parse(hstring(raw));if(!dotty_bridge::boolean(v,L"ok"))return uncertain(op);
    observer_={generation_,0,selected_,req.nonce,false};pending_.reset();return Finish::read;
   }
   if(op==Op::history){history_=history_from(raw);if(!history_)return uncertain(op);pending_.reset();return Finish::read;}
   if(op==Op::image_data){preview_=preview_from(raw);if(!preview_)return uncertain(op);pending_.reset();return Finish::read;}
   if(op==Op::image_rect){rect_=rect_from(raw,viewport);if(!rect_)return uncertain(op);pending_.reset();return Finish::read;}
  }catch(...){return uncertain(op);}
  return uncertain(op);
 }
 bool bind_observer_context(Source const& source,uint64_t default_context,bool main_frame_verified){
  if(!source_matches(source)||!default_context||!main_frame_verified||observer_.generation!=generation_||observer_.expected_id!=selected_||!nonce_ok(observer_.nonce))return false;
  observer_.execution_context=default_context;observer_.installed=true;return true;
 }
 void observer_context_lost(uint64_t controller){if(controller==controller_)observer_={};}
 bool signal(Source const& source,uint64_t ctx,wstring_view message)const{
  return source_matches(source)&&observer_.signal(generation_,ctx,source.actual_url,source.top_frame,message);
 }
};

// Production-shaped COM port. It re-reads actual WebView2 source at dispatch,
// poll and completion; never accepts a synthetic mapping or a page-supplied
// Request. The owning host supplies the controller incarnation token. The
// scheduler's authoritative pending command is looked up by stamp.
class ComPort {
 Coordinator& coordinator_;
 ICoreWebView2* web_;
 uint64_t controller_;
 Source current()const{
  LPWSTR p=nullptr;if(!web_||FAILED(web_->get_Source(&p))||!p)return {};
  wstring url(p);CoTaskMemFree(p);return Source{controller_,std::move(url),true};
 }
 public:
 ComPort(Coordinator& c,ICoreWebView2* web,uint64_t controller):coordinator_(c),web_(web),controller_(controller){}
 HRESULT start(Stamp s,ICoreWebView2ExecuteScriptCompletedHandler* completion){
  if(!web_||!completion)return E_INVALIDARG;
  auto source=current();auto command=coordinator_.planned(s,source);if(!command)return E_ACCESSDENIED;
  if(!coordinator_.dispatch(s,source))return E_ACCESSDENIED;
  auto hr=execute_checked(web_,command->request,s,command->command_nonce,completion);
  if(FAILED(hr))coordinator_.cancel(s,current()); // conservative once dispatched
  return hr;
 }
 HRESULT poll(Stamp s,ICoreWebView2ExecuteScriptCompletedHandler* completion){
  if(!web_||!completion)return E_INVALIDARG;
  auto source=current();auto command=coordinator_.poll(s,source);if(!command)return E_ACCESSDENIED;
  return poll_checked(web_,source.actual_url,command->request.expected_id,s,command->command_nonce,false,completion);
 }
 Finish complete_poll(Stamp s,HRESULT hr,LPCWSTR json,uint64_t now,Viewport viewport={}){
  auto source=current();auto command=coordinator_.poll(s,source);if(!command)return Finish::ignored;
  if(FAILED(hr)||!json)return coordinator_.cancel(s,source);
  try{
   wstring_view raw(json);if(raw.size()>PreviewUrlLimit+512)return coordinator_.cancel(s,source);
   auto envelope=JsonObject::Parse(hstring(raw));
   if(!dotty_bridge::boolean(envelope,L"done"))return envelope.Size()==1?Finish::waiting:coordinator_.cancel(s,source);
   if(envelope.Size()!=2)return coordinator_.cancel(s,source);
   return coordinator_.complete(s,source,envelope.GetNamedValue(L"value").Stringify(),now,viewport);
  }catch(...){return coordinator_.cancel(s,source);}
 }
};}
