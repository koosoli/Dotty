#include "shell.cpp"
#include "local-ui-script.h"
#include <deque>
#include <cmath>
#include "reply-lifecycle.hpp"
#include "motion-presentation.hpp"
#include "settings-panel-capabilities.hpp"
#ifdef DOTTY_PREVIEW_TIMING_OWNER
#include "timing-ui-contract.hpp"
#endif
namespace dotty_local {
using namespace dotty_controller;
using namespace dotty_shell;
constexpr wchar_t LocalOrigin[]=L"https://dotty-ui.invalid/avatar.html";
constexpr uint32_t WireVersion=1;
enum class LocalOp {state,panel,send,choice,save,official,brain_state,brain_save,brain_share,project_folder,local_check,cancel_local,coding_send,vision,voices,voice,voice_settings,dictate,sample_voice,auto_read,read_aloud,reply_image,scene_raster,close_native,unsupported_attachment,connect_official,drag,resize_avatar,resize_panel,draft_status,attachment_choose,attachment_remove,attachment_preview,service_menu,mark_read,panel_activity,fit_notice,dismiss_reply};
enum class Permit {none,send,choice,history,save,project,vision,reply_capture,dictate,call,attachment_choose,attachment_remove,attachment_preview,service_menu,brain_save,brain_share};
struct LocalRequest{uint32_t id;LocalOp op;JsonObject args;};
inline std::optional<uint64_t> opaque_attachment_id(wstring_view value){if(value.empty()||value.size()>20||value[0]==L'0')return {};uint64_t id=0;for(auto c:value){if(c<L'0'||c>L'9'||id>(std::numeric_limits<uint64_t>::max()-uint64_t(c-L'0'))/10)return {};id=id*10+uint64_t(c-L'0');}return id?std::optional<uint64_t>(id):std::nullopt;}
struct LocalSource{uint64_t controller;wstring actual_url,event_url;bool top_frame;};
bool exact_local(LocalSource const& s,uint64_t owner_controller){return owner_controller&&s.controller==owner_controller&&s.top_frame&&s.actual_url==LocalOrigin&&s.event_url==LocalOrigin;}
std::optional<wstring> bootstrap(wstring_view owner,uint32_t generation){
 if(!nonce_ok(owner)||!generation)return {};
 return render_slots(local_ui_bootstrap,{{L"'DOTTY_LOCAL_OWNER_PLACEHOLDER'",quote(owner)},{L"1234567890",std::to_wstring(generation)}});
}
class LocalBoundary{
 uint64_t controller_=0;wstring owner_;uint32_t generation_=0,last_=0;
 std::deque<LocalRequest> queue_;Permit permit_=Permit::none;uint64_t expires_=0;
 public:
 bool bind(uint64_t controller,wstring owner,uint32_t generation){
  if(controller==0||controller_!=0||!nonce_ok(owner)||!generation)return false;
  controller_=controller;owner_=std::move(owner);generation_=generation;last_=0;queue_.clear();permit_=Permit::none;return true;
 }
 void discard(){queue_.clear();permit_=Permit::none;expires_=0;}
 void invalidate(){controller_=0;owner_.clear();generation_=0;last_=0;queue_.clear();permit_=Permit::none;expires_=0;}
 bool matches(LocalSource const& s)const{return exact_local(s,controller_);}
 uint32_t generation()const{return generation_;}
 // Permit comes from trusted owning app UI event, NEVER from WebMessage.
 // Synthetic fixture harness explicitly arms one at a time; production must
 // replace this with verified local user-input routing before live operations.
 bool arm(LocalSource const& s,Permit p,uint64_t now,bool owner_gesture){
  if(!matches(s)||p==Permit::none||!owner_gesture||permit_!=Permit::none)return false;
  permit_=p;expires_=now<=std::numeric_limits<uint64_t>::max()-2000?now+2000:std::numeric_limits<uint64_t>::max();return true;
 }
 bool take(LocalSource const& s,Permit p,uint64_t now){
  if(!matches(s)||p==Permit::none||permit_!=p)return false;
  bool valid=now<expires_;permit_=Permit::none;expires_=0;return valid;
 }
 bool receive(LocalSource const& source,wstring_view raw){
  if(!matches(source)||raw.empty()||raw.size()>32768||queue_.size()>=16)return false;
  try{
   auto o=JsonObject::Parse(hstring(raw));if(o.Size()!=6||bounded_integer(o,L"v",1)!=1||
     field(o,L"owner",96)!=owner_||bounded_integer(o,L"generation",0xffffffff)!=generation_)return false;
   auto id=bounded_integer(o,L"id",0xffffffff);if(id==0||id<=last_)return false;
   auto op=field(o,L"op",20);LocalOp type;
   if(op==L"state")type=LocalOp::state;else if(op==L"panel")type=LocalOp::panel;
   else if(op==L"send")type=LocalOp::send;else if(op==L"choice")type=LocalOp::choice;
   else if(op==L"save")type=LocalOp::save;else if(op==L"official")type=LocalOp::official;
   else if(op==L"brain-state")type=LocalOp::brain_state;else if(op==L"brain-save")type=LocalOp::brain_save;else if(op==L"brain-share")type=LocalOp::brain_share;
   else if(op==L"project-folder")type=LocalOp::project_folder;else if(op==L"local-check")type=LocalOp::local_check;else if(op==L"cancel-local")type=LocalOp::cancel_local;
   else if(op==L"coding-send")type=LocalOp::coding_send;else if(op==L"vision")type=LocalOp::vision;else if(op==L"voices")type=LocalOp::voices;
   else if(op==L"voice")type=LocalOp::voice;else if(op==L"voice-settings")type=LocalOp::voice_settings;else if(op==L"dictate")type=LocalOp::dictate;
   else if(op==L"sample-voice")type=LocalOp::sample_voice;else if(op==L"auto-read")type=LocalOp::auto_read;else if(op==L"read-aloud")type=LocalOp::read_aloud;else if(op==L"reply_image")type=LocalOp::reply_image;else if(op==L"scene-raster")type=LocalOp::scene_raster;else if(op==L"close-native")type=LocalOp::close_native;else if(op==L"unsupported-file")type=LocalOp::unsupported_attachment;else if(op==L"connect-official")type=LocalOp::connect_official;else if(op==L"drag")type=LocalOp::drag;else if(op==L"resize-avatar")type=LocalOp::resize_avatar;else if(op==L"resize-panel")type=LocalOp::resize_panel;else if(op==L"draft-status")type=LocalOp::draft_status;else if(op==L"attach-choose")type=LocalOp::attachment_choose;else if(op==L"attach-remove")type=LocalOp::attachment_remove;else if(op==L"attach-preview")type=LocalOp::attachment_preview;else if(op==L"service-menu")type=LocalOp::service_menu;else if(op==L"mark-read")type=LocalOp::mark_read;else if(op==L"panel-activity")type=LocalOp::panel_activity;else if(op==L"fit-notice")type=LocalOp::fit_notice;else if(op==L"dismiss-reply")type=LocalOp::dismiss_reply;else return false;
   auto args=o.GetNamedObject(L"args");
   switch(type){
    case LocalOp::state:case LocalOp::official:case LocalOp::close_native:case LocalOp::unsupported_attachment:case LocalOp::connect_official:case LocalOp::brain_state:case LocalOp::project_folder:case LocalOp::cancel_local:
    case LocalOp::attachment_choose:case LocalOp::service_menu:case LocalOp::dismiss_reply:case LocalOp::vision:case LocalOp::voices:case LocalOp::voice:case LocalOp::voice_settings:case LocalOp::dictate:case LocalOp::auto_read:case LocalOp::read_aloud:
     if(args.Size()!=0)return false;break;
    case LocalOp::drag:case LocalOp::resize_avatar:case LocalOp::resize_panel:{
     if(args.Size()!=2)return false;for(auto name:{L"x",L"y"}){const auto n=args.GetNamedNumber(name);if(!std::isfinite(n)||n<-1000||n>1000||std::floor(n)!=n)return false;}break;
    }
    case LocalOp::mark_read:case LocalOp::fit_notice:{if(args.Size()!=2||!bounded_integer(args,L"sequence",0xffffffff))return false;auto p=field(args,L"panel",16);if(p!=L"peek"&&p!=L"reply")return false;break;}
    case LocalOp::panel_activity:{if(args.Size()!=1)return false;auto p=field(args,L"panel",16);if(p!=L"chat"&&p!=L"peek"&&p!=L"reply"&&p!=L"history"&&p!=L"brain"&&p!=L"coding"&&p!=L"settings")return false;break;}
    case LocalOp::attachment_remove:case LocalOp::attachment_preview:if(args.Size()!=1||!opaque_attachment_id(field(args,L"id",20)))return false;break;
    case LocalOp::draft_status:if(args.Size()!=1||args.GetNamedValue(L"present").ValueType()!=JsonValueType::Boolean)return false;break;
    case LocalOp::reply_image:if(args.Size()!=1||args.GetNamedValue(L"capture").ValueType()!=JsonValueType::Boolean)return false;break;
    case LocalOp::scene_raster:if(args.Size()!=1||args.GetNamedArray(L"params").Size()<10||args.GetNamedArray(L"params").Size()>25)return false;break;
    case LocalOp::brain_save:case LocalOp::brain_share:if(args.Size()!=1)return false;field(args,L"text",8000,false);break;
    case LocalOp::local_check:{if(args.Size()!=1)return false;auto action=field(args,L"action",16);if(action!=L"check"&&action!=L"patch"&&action!=L"undo")return false;break;}
    case LocalOp::coding_send:{if(args.Size()!=2)return false;auto mode=field(args,L"mode",16);if(mode!=L"coding"&&mode!=L"coding-work")return false;field(args,L"text",8000);break;}
    case LocalOp::sample_voice:{if(args.Size()!=3)return false;auto engine=field(args,L"engine",16),language=field(args,L"language",2);field(args,L"voice",160,false);
     if((engine!=L"auto"&&engine!=L"nano"&&engine!=L"windows"&&engine!=L"official")||(language!=L"en"&&language!=L"de"))return false;break;}
    case LocalOp::panel:{
     auto name=field(args,L"name",16);if(args.Size()==7){
      auto p=field(args,L"panel",8);auto rev=args.GetNamedNumber(L"revision");if(name!=L"history"||field(args,L"intent",8)!=L"click"||(p!=L"chat"&&p!=L"reply")||!std::isfinite(rev)||rev<1||rev>=9007199254740991.0||std::floor(rev)!=rev)return false;
      bounded_integer(args,L"x",16384);bounded_integer(args,L"y",16384);bounded_integer(args,L"sequence",0xffffffff);
     }else{if(args.Size()!=1&&args.Size()!=4)return false;if(args.Size()==4){if(name!=L"chat"||field(args,L"focus",8)!=L"click")return false;bounded_integer(args,L"x",16384);bounded_integer(args,L"y",16384);}}
     if(name!=L"none"&&name!=L"chat"&&name!=L"reply"&&name!=L"peek"&&name!=L"history"&&name!=L"settings"&&name!=L"brain"&&name!=L"coding")return false;break;
    }
    case LocalOp::send:{if(field(args,L"mode",8)!=L"chat"||field(args,L"text",8000).find_first_not_of(L" \r\n\t")==wstring::npos)return false;if(args.Size()==2)break;auto kind=field(args,L"manual",8),panel=field(args,L"panel",8);if(panel!=L"chat"&&panel!=L"reply")return false;if(kind==L"click"){if(args.Size()!=6)return false;bounded_integer(args,L"x",32768);bounded_integer(args,L"y",32768);}else if(kind!=L"enter"||args.Size()!=4)return false;break;}
    case LocalOp::choice:{if(!no_controls(field(args,L"id",512))||!no_controls(field(args,L"label",160)))return false;if(args.Size()==2)break;
     auto p=field(args,L"panel",8);auto rev=args.GetNamedNumber(L"revision");if(args.Size()!=8||field(args,L"intent",8)!=L"click"||(p!=L"chat"&&p!=L"reply"&&p!=L"peek")||!std::isfinite(rev)||rev<1||rev>=9007199254740991.0||std::floor(rev)!=rev)return false;
     bounded_integer(args,L"x",16384);bounded_integer(args,L"y",16384);bounded_integer(args,L"sequence",0xffffffff);break;}
    case LocalOp::save:{if(args.GetNamedObject(L"prefs").Size()>64)return false;if(args.Size()==1)break;if(args.Size()!=5||field(args,L"manual",8)!=L"click"||field(args,L"panel",8)!=L"settings")return false;bounded_integer(args,L"x",32768);bounded_integer(args,L"y",32768);break;}
   }
   last_=id;queue_.push_back({id,type,args});return true;
  }catch(...){return false;}
 }
 std::optional<LocalRequest> pop(LocalSource const& s){
  if(!matches(s)||queue_.empty())return {};
  auto r=queue_.front();queue_.pop_front();return r;
 }
 size_t queued()const{return queue_.size();}
 std::optional<uint32_t> quietSequence()const{if(!controller_||!generation_||!queue_.empty()||permit_!=Permit::none)return {};return last_;}
 wstring response(LocalRequest const& r,IJsonValue const& result)const{
  JsonObject o;o.Insert(L"v",JsonValue::CreateNumberValue(WireVersion));o.Insert(L"owner",JsonValue::CreateStringValue(owner_));
  o.Insert(L"generation",JsonValue::CreateNumberValue(generation_));o.Insert(L"id",JsonValue::CreateNumberValue(r.id));
  o.Insert(L"kind",JsonValue::CreateStringValue(L"reply"));o.Insert(L"result",result);return wstring(o.Stringify());
 }
 wstring state_message(JsonObject const& state)const{
  JsonObject o;o.Insert(L"v",JsonValue::CreateNumberValue(WireVersion));o.Insert(L"owner",JsonValue::CreateStringValue(owner_));
  o.Insert(L"generation",JsonValue::CreateNumberValue(generation_));o.Insert(L"kind",JsonValue::CreateStringValue(L"state"));
  o.Insert(L"data",state);return wstring(o.Stringify());
 }
};
IJsonValue result(bool ok,wstring_view message,bool submitted=false){
 JsonObject o;o.Insert(L"ok",JsonValue::CreateBooleanValue(ok));o.Insert(L"submitted",JsonValue::CreateBooleanValue(submitted));
 o.Insert(L"message",JsonValue::CreateStringValue(hstring(message)));return o;
}
class PanelState{
 JsonObject state_;bool synthetic_project_=false,scope_trusted_=false;
#ifdef DOTTY_PREVIEW_TIMING_OWNER
 dotty_timing_ui::Gate timing_gate_{};
#ifdef DOTTY_PREVIEW_HOST_FIXTURE
 bool fixture_fail_timing_projection_=false;
#endif
#endif
 JsonObject native_settings_capabilities()const{
#ifdef DOTTY_PREVIEW_TIMING_OWNER
  return dotty_timing_ui::project(dotty_settings_capability::state(),timing_gate_);
#else
  return dotty_settings_capability::state();
#endif
 }
 dotty_reply::ReplyLifecycle reply_lifecycle_;
 static constexpr uint64_t MaxViewRevision=9007199254740991ull;
 uint64_t view_revision_=1,seen_reply_revision_=0;bool seen_show_text_=false,seen_image_available_=false;wstring seen_card_;
 void update_view_revision(){
  auto rev=reply_lifecycle_.revision();auto show=show_text();auto image=state_.GetNamedBoolean(L"replyImageAvailable",false);
  auto card=wstring(state_.GetNamedValue(L"languageCard").Stringify());
  if(rev!=seen_reply_revision_||show!=seen_show_text_||image!=seen_image_available_||card!=seen_card_){
   seen_reply_revision_=rev;seen_show_text_=show;seen_image_available_=image;seen_card_=std::move(card);
   if(view_revision_<MaxViewRevision)++view_revision_;
  }
  state_.Insert(L"replyRevision",JsonValue::CreateNumberValue(double(view_revision_)));
 }
 dotty_reply::HistoryScope history_scope_;dotty_preview::motion::Presentation motion_;
 struct Prior{uint32_t generation;wstring id,text;};
 std::optional<Prior> requested_prior_;
 static dotty_reply::Panel panel_id(wstring_view p){
  using P=dotty_reply::Panel;
  return p==L"none"?P::none:p==L"chat"?P::chat:p==L"peek"?P::peek:p==L"reply"?P::reply:
   p==L"history"?P::history:p==L"coding"?P::coding:P::other;
 }
 void clear_history(){state_.Insert(L"history",JsonArray{});state_.Insert(L"historyStatus",JsonValue::CreateStringValue(L""));}
 bool show_text()const{return state_.GetNamedObject(L"preferences").GetNamedBoolean(L"showText",false);}
 void refresh_image(){state_.Insert(L"replyImageAvailable",JsonValue::CreateBooleanValue(!reply_lifecycle_.image(panel_id(panel()),show_text()).empty()));}
 void refresh_reply(){
  auto text=reply_lifecycle_.text(show_text());
  wstring visible(text);
  if(!show_text()&&reply_lifecycle_.has_reply())visible=localized(L"New response from your Dot.",L"Neue Antwort von deinem Dot.");
  state_.Insert(L"reply",JsonValue::CreateStringValue(visible));
  state_.Insert(L"replySequence",JsonValue::CreateNumberValue(reply_lifecycle_.sequence()));
  state_.Insert(L"unread",JsonValue::CreateNumberValue(reply_lifecycle_.unread()));
  state_.Insert(L"newReplyPending",JsonValue::CreateBooleanValue(reply_lifecycle_.new_pending()));
  if(reply_lifecycle_.card(show_text()).empty())state_.Insert(L"languageCard",JsonValue::CreateNullValue());
  refresh_image();update_view_revision();
 }
 void publish_motion(uint64_t now){auto frame=motion_.frame(now);
  state_.Insert(L"state",JsonValue::CreateNumberValue(frame.state));state_.Insert(L"pose",JsonValue::CreateNumberValue(frame.pose));
  state_.Insert(L"activityMode",JsonValue::CreateStringValue(hstring(frame.activity())));state_.Insert(L"busy",JsonValue::CreateBooleanValue(frame.busy));state_.Insert(L"calling",JsonValue::CreateBooleanValue(frame.calling));
  if(frame.hopPending){JsonObject hop;hop.Insert(L"kind",JsonValue::CreateStringValue(frame.hopKind==dotty_preview::motion::HopKind::move?L"move":L"joy"));hop.Insert(L"x",JsonValue::CreateNumberValue(frame.hopX));hop.Insert(L"y",JsonValue::CreateNumberValue(frame.hopY));hop.Insert(L"epoch",JsonValue::CreateNumberValue(double(frame.hopEpoch)));state_.Insert(L"hop",hop);}else state_.Insert(L"hop",JsonValue::CreateNullValue());
 }
 void put_history(History const& history){
  JsonArray rows;auto start=history.messages.size()>60?history.messages.size()-60:0;
  for(size_t i=start;i<history.messages.size();++i){auto const& item=history.messages[i];JsonObject x;
   x.Insert(L"role",JsonValue::CreateStringValue(item.role==Role::user?L"user":L"assistant"));
   auto t=wstring(to_hstring(item.text));if(t.size()>12001)t.resize(12001);
   x.Insert(L"text",JsonValue::CreateStringValue(t));rows.Append(x);}
  state_.Insert(L"history",rows);
  state_.Insert(L"historyStatus",JsonValue::CreateStringValue(localized(L"Recently loaded messages \u00b7 open full chat for older history",L"Zuletzt geladene Nachrichten \u00b7 \u00e4ltere im Original-Chat")));
 }
 public:
 explicit PanelState(wstring_view seed):state_(JsonObject::Parse(hstring(seed))){state_.Insert(L"replyRevision",JsonValue::CreateNumberValue(double(view_revision_)));}
 JsonObject snapshot(bool exposeHop=true)const{if(exposeHop||state_.GetNamedValue(L"hop").ValueType()==JsonValueType::Null)return state_;auto copy=JsonObject::Parse(state_.Stringify());copy.Insert(L"hop",JsonValue::CreateNullValue());return copy;}
 void set_chat_shortcut_status(std::wstring_view status){
  JsonObject out;out.Insert(L"shortcutChat",JsonValue::CreateStringValue(hstring(status)));
  out.Insert(L"shortcutVoice",JsonValue::CreateStringValue(L"disabled"));state_.Insert(L"shortcutStatus",out);
 }
 bool set_system_dark(bool dark){if(state_.GetNamedBoolean(L"systemDark",!dark)==dark)return false;state_.Insert(L"systemDark",JsonValue::CreateBooleanValue(dark));return true;}
 wstring panel()const{return field(state_,L"panel",16);}
 wstring locale()const{return field(state_.GetNamedObject(L"preferences"),L"language",2);}
 wstring localized(wstring_view en,wstring_view de)const{return locale()==L"de"?wstring(de):wstring(en);}
 dotty_reply::Preferences reply_preferences()const{
  auto p=state_.GetNamedObject(L"preferences");dotty_reply::Preferences r;
  r.showText=p.GetNamedBoolean(L"showText",false);r.badge=p.GetNamedBoolean(L"badge",true);
  r.replyBubbles=p.GetNamedBoolean(L"replyBubbles",true);r.autoPopup=p.GetNamedBoolean(L"autoPopup",true);
  r.showWhileOpen=p.GetNamedBoolean(L"showWhileOpen",false);r.adaptive=p.GetNamedBoolean(L"adaptiveBubbles",false);
  r.animations=p.GetNamedBoolean(L"animations",true);
  auto timeout=[&](wstring_view key){auto n=p.GetNamedNumber(hstring(key),0);return std::isfinite(n)&&n>=0&&n<=180&&std::floor(n)==n?int32_t(n):0;};
  r.chatTimeout=timeout(L"chatTimeout");r.peekTimeout=timeout(L"peekTimeout");r.replyTimeout=timeout(L"timeout");return r;
 }
 JsonObject brain(JsonObject const& presets)const{
  JsonObject o;auto table=presets.GetNamedObject(locale());
  if(table.Size()>16)throw std::runtime_error("preset bounds");
  for(auto item:table){auto p=item.Value().GetObject();if(p.Size()!=2)throw 1;field(p,L"name",160);field(p,L"text",8000);}
  o.Insert(L"presets",table);o.Insert(L"text",JsonValue::CreateStringValue(L""));
  o.Insert(L"theme",state_.GetNamedObject(L"preferences").GetNamedValue(L"theme"));return o;
 }
 wstring fixture_project(){
  synthetic_project_=true;auto label=localized(L"Fixture project (read-only; no filesystem)",L"Testprojekt (nur Lesen; kein Dateizugriff)");
  state_.Insert(L"folder",JsonValue::CreateStringValue(label));return label;
 }
 bool fixture_project_selected()const{return synthetic_project_;}
 // Only trusted private service dispatcher, never raw page state.
 void set_private_attachments(JsonArray const& rows,uint32_t revision,bool ready){if(!revision||rows.Size()>20)throw std::runtime_error("attachment state bounds");for(auto const& row:rows){auto item=row.GetObject();if(item.Size()!=3||!opaque_attachment_id(field(item,L"id",20))||field(item,L"name",255).empty()||bounded_integer(item,L"size",536870912)>536870912)throw std::runtime_error("attachment state item");}state_.Insert(L"attachments",rows);state_.Insert(L"attachmentRevision",JsonValue::CreateNumberValue(revision));state_.Insert(L"attachmentReady",JsonValue::CreateBooleanValue(ready));}
 void set_panel(wstring_view p){
  if(history_scope_.transition(reply_lifecycle_.generation(),panel_id(p),scope_trusted_))clear_history();
  state_.Insert(L"panel",JsonValue::CreateStringValue(hstring(p)));refresh_reply();
 }
 void request_chat_focus(){auto n=state_.GetNamedNumber(L"chatFocusEpoch",0);if(n>=0&&n<9007199254740991.0)state_.Insert(L"chatFocusEpoch",JsonValue::CreateNumberValue(n+1));}
 // Privileged owner-only current reply; never exposed through local IPC.
 dotty_reply::ReplyLifecycle const& audio_lifecycle()const{return reply_lifecycle_;}
 bool set_audio_state(bool speaking,std::wstring_view status){if(state_.GetNamedBoolean(L"localSpeaking",false)==speaking&&state_.GetNamedString(L"readAloudStatus",L"")==status)return false;state_.Insert(L"localSpeaking",JsonValue::CreateBooleanValue(speaking));state_.Insert(L"readAloudStatus",JsonValue::CreateStringValue(hstring(status)));return true;}
 uint32_t reply_sequence()const{return reply_lifecycle_.sequence();}uint32_t unread_count()const{return reply_lifecycle_.unread();}
 uint32_t remote_generation()const{return reply_lifecycle_.generation();}
 uint64_t reply_revision()const{return view_revision_;}
 wstring reply_id()const{return wstring(reply_lifecycle_.id());}
 wstring current_image()const{return wstring(reply_lifecycle_.image(panel_id(panel()),show_text()));}
 bool reply_fresh()const{return reply_lifecycle_.fresh()&&view_revision_<MaxViewRevision;}
 bool text_visible()const{return show_text();}
 static dotty_reply::Panel panel_kind(wstring_view p){return panel_id(p);}
 bool waiting_reply()const{return reply_lifecycle_.waiting();}
 bool layout_hop(dotty_preview::motion::PhysicalRect before,dotty_preview::motion::PhysicalRect after,bool openingBubble,uint64_t now){bool animations=state_.GetNamedObject(L"preferences").GetNamedBoolean(L"animations");if(!motion_.layoutHop(before,after,openingBubble,animations,true,now))return false;publish_motion(now);return true;}
 bool motion_active(uint64_t now)const{return motion_.frame(now).mask!=0;}
 uint64_t motion_hop(uint64_t now)const{return motion_.frame(now).hopEpoch;}
 void cancel_presentation_hop(uint64_t now){motion_.discardDeferredJoy();if(motion_.cancelPresentationHop(motion_.frame(now).hopEpoch,true,now))publish_motion(now);}
 bool acknowledge_hop(uint32_t gen,uint64_t hop,bool exact,bool consumed,bool active,uint64_t now){if(!motion_.sourceHopFinished(gen,hop,exact,consumed,active,now))return false;publish_motion(now);return true;}
 void mark_read(bool explicitRead){
  reply_lifecycle_.read(panel_id(panel()),explicitRead);if(!reply_lifecycle_.new_pending())motion_.discardDeferredJoy();refresh_reply();
 }
 void discard_deferred_joy(uint32_t gen,uint32_t seq){motion_.discardDeferredJoy(gen,seq);}
 bool deliver_deferred_joy(uint32_t gen,uint32_t seq,dotty_reply::OwnerFacts owner,uint64_t now){
  if(!scope_trusted_||!owner.trustedSource||owner.review||owner.officialVisible||!owner.localVisible||!reply_preferences().animations||!reply_lifecycle_.fresh()||!reply_lifecycle_.new_pending()||gen!=reply_lifecycle_.generation()||seq!=reply_lifecycle_.sequence()){motion_.discardDeferredJoy(gen,seq);return false;}
  if(!motion_.deliverDeferredJoy(gen,seq,now))return false;publish_motion(now);return true;
 }
 void set_login_required(bool needed){state_.Insert(L"loginPage",JsonValue::CreateBooleanValue(needed));}
 void set_fading(bool f){state_.Insert(L"fading",JsonValue::CreateBooleanValue(f));}
 // Host captures exact status before actual send; confirmation arms once.
 bool prepare_requested(Coordinator const& c){
  requested_prior_.reset();auto const& s=c.last_status();auto gen=c.snapshot().generation;
  if(!c.snapshot().connected||!s||!s->latest||!reply_lifecycle_.fresh()||gen!=reply_lifecycle_.generation())return false;
  requested_prior_=Prior{gen,s->assistant_id,s->assistant_text};return true;
 }
 bool confirm_requested(uint32_t generation){
  if(!requested_prior_||requested_prior_->generation!=generation)return false;
  auto p=std::move(*requested_prior_);requested_prior_.reset();
  return reply_lifecycle_.request_reply({generation,true,true,false,false,false,p.id,p.text,{},{},{}});
 }
 void cancel_requested(){requested_prior_.reset();}
 // Optional OwnerFacts for synthetic existing fixtures; actual production MUST
 // supply current trusted focus/draft/approval/call/attachment context.
 dotty_reply::Outcome synchronize(Coordinator const& c,dotty_reply::OwnerFacts owner={},uint64_t now=0){
  auto const& s=c.last_status();auto snap=c.snapshot();bool trusted=s&&s->connected&&snap.connected&&owner.trustedSource&&!owner.review;
  auto gen=snap.generation;if(gen!=reply_lifecycle_.generation())requested_prior_.reset();
  scope_trusted_=trusted;
  if(history_scope_.transition(gen,panel_id(panel()),trusted))clear_history();
  state_.Insert(L"connected",JsonValue::CreateBooleanValue(trusted));state_.Insert(L"ready",JsonValue::CreateBooleanValue(trusted&&s->ready));
  state_.Insert(L"draftPresent",JsonValue::CreateBooleanValue(trusted&&(s->draft||s->attachments)));
  state_.Insert(L"busy",JsonValue::CreateBooleanValue(trusted&&(s->busy||reply_lifecycle_.waiting())));
  state_.Insert(L"calling",JsonValue::CreateBooleanValue(trusted&&s->call==Call::active));
  state_.Insert(L"exactRoute",JsonValue::CreateBooleanValue(trusted));
  owner.panel=panel_id(panel());
  dotty_reply::Observation observation;observation.generation=gen;observation.trusted=trusted;
  if(trusted){observation.latest=s->latest;observation.busy=s->busy;observation.working=s->working;observation.pendingUser=s->pending;
   observation.id=s->assistant_id;observation.text=s->assistant_text;observation.imageId=s->image_id;observation.userId=s->user_id;
   if(s->card)observation.cardId=s->card->id;}
  auto changed=reply_lifecycle_.observe(observation,reply_preferences(),owner,now);
  const bool boundWaiting=!s&&owner.trustedSource&&!owner.review&&snap.link==Link::bound&&reply_lifecycle_.waiting()&&gen==reply_lifecycle_.generation();
  const bool call=trusted&&s->call==Call::active;const bool busy=(trusted&&s->busy)||boundWaiting||trusted&&reply_lifecycle_.waiting();
  motion_.observe({gen,reply_lifecycle_.sequence(),reply_lifecycle_.unread(),trusted||boundWaiting,trusted||boundWaiting,busy,(reply_lifecycle_.working()&&!owner.remoteWorkUnknown)||(trusted&&reply_lifecycle_.waiting())||boundWaiting,call,reply_lifecycle_.new_pending(),changed.change==dotty_reply::Change::arrival&&changed.joy&&!changed.peek,owner.sending&&(trusted||boundWaiting),changed.change==dotty_reply::Change::arrival&&changed.joy&&changed.peek},now);
  if(boundWaiting){state_.Insert(L"connected",JsonValue::CreateBooleanValue(true));state_.Insert(L"exactRoute",JsonValue::CreateBooleanValue(true));}
  publish_motion(now);
  refresh_reply();
  if(trusted&&s->card&&!reply_lifecycle_.card(show_text()).empty()&&reply_lifecycle_.card(show_text())==s->card->id)
   state_.Insert(L"languageCard",JsonObject::Parse(hstring(s->card->json())));
  else state_.Insert(L"languageCard",JsonValue::CreateNullValue());
  update_view_revision();return changed;
 }
 // Only call after user approved history on exact current local panel and
 // current selected Dot generation. Store stamp in host pending operation.
 std::optional<dotty_reply::HistoryStamp> begin_history(uint64_t request){return history_scope_.approve(reply_lifecycle_.generation(),request,scope_trusted_);}
 bool set_history(History const& history,dotty_reply::HistoryStamp stamp,bool refresh=false){
  if(!scope_trusted_)return false;
  bool accepted=refresh?history_scope_.accept_refresh(stamp,true):history_scope_.accept_open(stamp,true);
  if(!accepted)return false;
  if(!refresh)state_.Insert(L"panel",JsonValue::CreateStringValue(L"history"));
  put_history(history);refresh_reply();return true;
 }
 std::optional<dotty_reply::HistoryStamp> refresh_history(uint64_t request){
  return history_scope_.refresh(request,scope_trusted_);
 }
 void cancel_history(){history_scope_.cancel();}
 void invalidate_history(){history_scope_.transition(reply_lifecycle_.generation(),dotty_reply::Panel::none,false);clear_history();}
 void history_unavailable(){
  if(history_scope_.visible(reply_lifecycle_.generation(),panel_id(panel()),scope_trusted_))
   state_.Insert(L"historyStatus",JsonValue::CreateStringValue(localized(L"History unavailable",L"Verlauf nicht verf\u00fcgbar")));
 }
 // Native preview calls this only with source-validated, normalized cosmetic
 // fields from the dedicated settings adapter, never directly from IPC.
 #ifdef DOTTY_PREVIEW_TIMING_OWNER
 // Display projection only. The host owns the verified store/transaction and
 // calls this solely on exact known receipt or verified existing startup read.
 bool set_timing_owner_gate(dotty_timing_ui::Gate gate){try{auto caps=dotty_timing_ui::project(dotty_settings_capability::state(),gate);state_.Insert(L"nativeSettingsCapabilities",caps);timing_gate_=gate;return true;}catch(...){return false;}}
 #ifdef DOTTY_PREVIEW_HOST_FIXTURE
 void fixtureFailTimingProjection(){fixture_fail_timing_projection_=true;}
#endif
 bool apply_timing_owner_effects(JsonObject const& cosmetics,std::optional<dotty_timing::Values> timing,dotty_timing_ui::Gate gate){try{
  auto next=JsonObject::Parse(state_.GetNamedObject(L"preferences").Stringify());for(auto kv:cosmetics)next.Insert(kv.Key(),kv.Value());
  if(timing&&(!gate.readable()||!dotty_timing_ui::apply_verified_values(next,*timing,true)))return false;
  auto caps=dotty_timing_ui::project(dotty_settings_capability::state(),gate);auto proposed=JsonObject::Parse(state_.Stringify());proposed.Insert(L"preferences",next);proposed.Insert(L"nativeSettingsCapabilities",caps);
  if(timing)proposed.Insert(L"fading",JsonValue::CreateBooleanValue(false));
  // Retain original projection and view-revision provenance until every
  // fallible local reply/capability insertion succeeds. No motion mutation
  // or observer publication occurs before this complete owner effect.
  auto before=state_;auto beforeGate=timing_gate_;auto beforeView=view_revision_,beforeSeen=seen_reply_revision_;auto beforeShow=seen_show_text_,beforeImage=seen_image_available_;auto beforeCard=seen_card_;
  try{state_=proposed;timing_gate_=gate;refresh_reply();
#ifdef DOTTY_PREVIEW_HOST_FIXTURE
   if(fixture_fail_timing_projection_){fixture_fail_timing_projection_=false;throw std::runtime_error("synthetic timing projection fault");}
#endif
  }catch(...){state_=before;timing_gate_=beforeGate;view_revision_=beforeView;seen_reply_revision_=beforeSeen;seen_show_text_=beforeShow;seen_image_available_=beforeImage;seen_card_=std::move(beforeCard);return false;}
  if(!next.GetNamedBoolean(L"animations",true))motion_.discardDeferredJoy();return true;
 }catch(...){return false;}}
#endif
 void set_preview_cosmetics(JsonObject const& values){auto next=JsonObject::Parse(state_.GetNamedObject(L"preferences").Stringify());for(auto kv:values)next.Insert(kv.Key(),kv.Value());
  for(auto k:{L"micApproved",L"rememberMic",L"autoReadAloud",L"sound",L"clippySound",L"attachScreenshot"})next.Insert(k,JsonValue::CreateBooleanValue(false));
  state_.Insert(L"preferences",next);if(!next.GetNamedBoolean(L"animations",true))motion_.discardDeferredJoy();state_.Insert(L"nativeSettingsCapabilities",native_settings_capabilities());refresh_reply();
 }
 bool save_cosmetic(JsonObject const& input){
  // Exact original form sends all fields. Validate entire object and refuse
  // changes to any non-cosmetic value, including startup, voice permissions,
  // file/route settings and shortcuts. No persistence happens in fixture.
  auto old=state_.GetNamedObject(L"preferences");auto next=JsonObject::Parse(old.Stringify());
  try{
   for(auto item:input){
    wstring key(item.Key());auto value=item.Value();
    if(key==L"theme"||key==L"language"||key==L"uiStyle"||key==L"avatarStyle"){
     if(value.ValueType()!=JsonValueType::String)return false;wstring x(value.GetString());
     bool valid=false;
     if(key==L"theme")for(auto k:{L"lilac",L"ocean",L"mint",L"rose",L"amber",L"slate"})valid|=x==k;
     if(key==L"language")for(auto k:{L"en",L"de"})valid|=x==k;
     if(key==L"uiStyle")for(auto k:{L"pixel",L"soft",L"ink",L"mono",L"terminal"})valid|=x==k;
     if(key==L"avatarStyle")for(auto k:{L"bunny",L"blob",L"robot",L"cat",L"ghost",L"clippy",L"hal"})valid|=x==k;
     if(!valid)return false;next.Insert(key,value);
    }else if(key==L"size"){auto n=bounded_integer(input,L"size",150);if(n<50)return false;next.Insert(key,value);}
    else if(key==L"startup"){if(value.Stringify()!=state_.GetNamedValue(L"startup").Stringify())return false;}
    else if(!old.HasKey(key)||value.Stringify()!=old.GetNamedValue(key).Stringify())return false;
   }
   state_.Insert(L"preferences",next);if(synthetic_project_)fixture_project();refresh_reply();return true;
  }catch(...){return false;}
 }
};
}
