#pragma once
// Include AFTER the original local-panel.cpp. Private native shell adapter;
// no WebMessage path, raw approval, file access or remote upload capability.
#include "attachment-host.hpp"
#include "typed-export-host.hpp"
#include <functional>
namespace dotty_private_services {
namespace att=dotty_attachment;namespace exp=dotty_export_host;namespace batch=dotty_batch;
using dotty_local::LocalBoundary;using dotty_local::LocalRequest;using dotty_local::LocalOp;using dotty_local::LocalSource;using dotty_local::Permit;using dotty_local::PanelState;
using winrt::Windows::Data::Json::JsonObject;using winrt::Windows::Data::Json::JsonArray;using winrt::Windows::Data::Json::JsonValue;using winrt::Windows::Data::Json::IJsonValue;using winrt::hstring;using std::wstring;
struct Scope{uint64_t owner,session,controller,focus_epoch;bool trusted_owner;};
// Shell supplies actual current local WebView source and native owner/scope.
// PanelState supplies the current trusted message generation and presentation;
// fields are never read from a requesting page's args or guessed from URL.
class Binding{
 LocalBoundary& boundary_;PanelState& panel_;std::function<std::optional<Scope>()> scope_;std::function<LocalSource()> source_;
 DWORD thread_=GetCurrentThreadId();bool revoked_=false;
 struct Snapshot{Scope scope;LocalSource source;std::wstring panel;uint64_t local_generation,remote_generation,reply;bool busy,calling;};
 std::optional<Snapshot> snapshot()const{if(GetCurrentThreadId()!=thread_||revoked_)return {};try{auto s=scope_();auto source=source_();if(!s||!s->trusted_owner||!s->owner||!s->session||s->controller!=source.controller||!boundary_.matches(source)||!boundary_.generation()||!panel_.remote_generation())return {};auto model=panel_.snapshot();return Snapshot{*s,source,panel_.panel(),boundary_.generation(),panel_.remote_generation(),panel_.reply_sequence(),model.GetNamedBoolean(L"busy",false),model.GetNamedBoolean(L"calling",false)};}catch(...){return {};}}
 public:
 Binding(LocalBoundary& boundary,PanelState& panel,std::function<std::optional<Scope>()> scope,std::function<LocalSource()> source):boundary_(boundary),panel_(panel),scope_(std::move(scope)),source_(std::move(source)){}
 // Permanent one-way retirement; hide/reopen cannot restore an old lease.
 bool revoke(){if(GetCurrentThreadId()!=thread_)return false;revoked_=true;return true;}
 std::optional<LocalSource> source()const{auto s=snapshot();return s?std::optional<LocalSource>(s->source):std::nullopt;}
 std::optional<att::View> attachment()const{auto s=snapshot();if(!s)return {};auto p=s->panel==L"chat"?att::Panel::chat:s->panel==L"reply"?att::Panel::reply:s->panel==L"none"?att::Panel::none:att::Panel::other;return att::View{s->scope.owner,s->scope.session,s->scope.controller,s->local_generation,s->remote_generation,s->reply,s->scope.focus_epoch,p,true,true,s->busy,s->calling};}
 std::optional<exp::View> exporting()const{auto s=snapshot();if(!s)return {};auto p=s->panel==L"chat"?exp::Panel::chat:s->panel==L"reply"?exp::Panel::reply:s->panel==L"peek"?exp::Panel::peek:s->panel==L"none"?exp::Panel::none:exp::Panel::other;return exp::View{s->scope.owner,s->scope.session,s->scope.controller,s->local_generation,s->remote_generation,s->reply,s->scope.focus_epoch,p,true,true,s->busy,s->calling};}
 bool exact_source(LocalSource const& request)const{auto s=source();return s&&boundary_.matches(request)&&request.controller==s->controller&&request.actual_url==s->actual_url&&request.event_url==s->event_url&&request.top_frame==s->top_frame;}
};
struct PickerResult{uint32_t status;dotty_export::Bytes wire;};
// TakeActivation consumes a separately recorded native owner gesture. Neither
// args.id, request.id nor JS event.isTrusted creates a native gesture serial.
using TakeActivation=std::function<std::optional<att::Gesture>(att::Action,uint64_t)>;
using Picker=std::function<PickerResult(att::PickerTicket const&)>;
using Nonce=std::function<std::pair<uint64_t,uint64_t>()>;
using NativeMenu=std::function<bool()>;
using Clock=std::function<uint64_t()>; // show actual menu only after native permit
class Dispatcher{
 Binding& binding_;LocalBoundary& boundary_;PanelState& panel_;att::Host* attachment_;exp::Host* export_;TakeActivation activation_;Picker picker_;Nonce nonce_;NativeMenu menu_;Clock clock_;DWORD thread_=GetCurrentThreadId();
 uint32_t revision_=1;bool ready_=false,closed_=false,service_busy_=false;std::optional<att::View> last_view_;std::vector<att::Summary> last_;
 struct Busy{bool& flag;explicit Busy(bool& f):flag(f){flag=true;}~Busy(){flag=false;}};
 bool owner()const{return GetCurrentThreadId()==thread_&&!closed_;}
 JsonArray rows()const{JsonArray out;for(auto const& f:last_){JsonObject x;x.Insert(L"id",JsonValue::CreateStringValue(std::to_wstring(f.id)));x.Insert(L"name",JsonValue::CreateStringValue(f.name));x.Insert(L"size",JsonValue::CreateNumberValue(double(f.size)));out.Append(x);}return out;}
 bool revise(std::optional<att::View> view,std::vector<att::Summary> list,bool enabled){if(view!=last_view_||list!=last_||enabled!=ready_){if(revision_==0xffffffff){close();return false;}revision_++;last_view_=std::move(view);last_=std::move(list);ready_=enabled;}panel_.set_private_attachments(rows(),revision_,ready_);return true;}
 IJsonValue summary()const{JsonObject x;x.Insert(L"ok",JsonValue::CreateBooleanValue(true));x.Insert(L"revision",JsonValue::CreateNumberValue(revision_));x.Insert(L"attachments",rows());return x;}
 IJsonValue denied()const{return dotty_local::result(false,panel_.localized(L"Local attachment operation unavailable",L"Lokaler Dateivorgang nicht verf\u00fcgbar"));}
 std::optional<att::Gesture> gesture(LocalSource const& source,Permit permit,att::Action action,uint64_t id,uint64_t now){if(!ready_||!binding_.exact_source(source)||!boundary_.take(source,permit,now)||!activation_)return {};try{auto a=activation_(action,id);auto view=binding_.attachment();if(!a||!view||a->view!=*view||a->action!=action||a->source_id!=id||!a->native_owner_input||!a->serial)return {};return a;}catch(...){return {};}}
 public:
 Dispatcher(Binding& binding,LocalBoundary& boundary,PanelState& panel,att::Host* attachment,exp::Host* exporting,TakeActivation activation,Picker picker,Nonce nonce,NativeMenu menu,Clock clock):binding_(binding),boundary_(boundary),panel_(panel),attachment_(attachment),export_(exporting),activation_(std::move(activation)),picker_(std::move(picker)),nonce_(std::move(nonce)),menu_(std::move(menu)),clock_(std::move(clock)){}
 // Invoke before every state publication and after owner/view/account/panel
 // revision. Host instances constructed only when Binding's View eligible.
 bool synchronize(uint64_t now){if(!owner()||service_busy_)return false;try{auto a=binding_.attachment();auto e=binding_.exporting();if(!a||!e){if(attachment_)attachment_->close();if(export_)export_->close(now);attachment_=nullptr;export_=nullptr;return revise({}, {}, false);}if(attachment_&&(!attachment_->update(*a,now)||!attachment_->tick(now))){attachment_->close();attachment_=nullptr;}if(export_&&(!export_->update(*e,now)||!export_->tick(now))){export_->close(now);export_=nullptr;}bool enabled=attachment_&&activation_&&picker_&&nonce_&&clock_&&att::eligible(*a);return revise(a,attachment_?attachment_->summaries():std::vector<att::Summary>{},enabled);}catch(...){close();return false;}}
 // This must be called by the native send dispatcher BEFORE any official
 // composer send (including raw local IPC). No silent text-only submission
 // while selected local attachments cannot be safely uploaded.
 bool blocks_send(uint64_t now){if(service_busy_||!synchronize(now))return true;return !last_.empty();}
 std::optional<IJsonValue> handle(LocalSource const& source,LocalRequest const& request,uint64_t now){
  auto op=request.op;if(op!=LocalOp::attachment_choose&&op!=LocalOp::attachment_remove&&op!=LocalOp::attachment_preview&&op!=LocalOp::service_menu)return {};
  if(service_busy_||!synchronize(now)||!binding_.exact_source(source)||!request.id)return op==LocalOp::attachment_preview?JsonValue::CreateNullValue():denied();
  try{
   if(op==LocalOp::service_menu){if(request.args.Size()!=0||!menu_||!boundary_.take(source,Permit::service_menu,now))return denied();Busy busy(service_busy_);if(!menu_())return denied();return dotty_local::result(true,L"");}
   if(!attachment_||!ready_)return op==LocalOp::attachment_preview?JsonValue::CreateNullValue():denied();
   if(op==LocalOp::attachment_choose){if(request.args.Size()!=0)return denied();auto g=gesture(source,Permit::attachment_choose,att::Action::pick_attachments,0,now);if(!g)return denied();auto n=nonce_();auto ticket=attachment_->begin(*g,now,n.first,n.second);if(!ticket)return denied();
    // Host-owned picker callback only. In this candidate no real picker is
    // bound; synthetic fixture returns DPK1 from memory. It may pump native
    // modal messages, so the exact view is rechecked afterward.
    PickerResult result{2,{}};uint64_t after=now;{Busy busy(service_busy_);try{result=picker_(*ticket);after=clock_();}catch(...){result={4,{}};}}if(after<now||!attachment_)return denied();auto finished=attachment_->complete(*ticket,result.status,result.wire,after);if(!synchronize(after))return denied();return (finished==att::Result::selected||finished==att::Result::cancelled)?summary():denied();}
   if(request.args.Size()!=1)return op==LocalOp::attachment_preview?JsonValue::CreateNullValue():denied();auto id=dotty_local::opaque_attachment_id(dotty_local::field(request.args,L"id",20));if(!id)return op==LocalOp::attachment_preview?JsonValue::CreateNullValue():denied();
   if(op==LocalOp::attachment_remove){auto g=gesture(source,Permit::attachment_remove,att::Action::remove,*id,now);if(!g||!attachment_->remove(*g,now)||!synchronize(now))return denied();return summary();}
   auto g=gesture(source,Permit::attachment_preview,att::Action::preview,*id,now);if(!g)return JsonValue::CreateNullValue();auto image=attachment_->preview(*g,now);if(!image||!synchronize(now)||!ready_)return JsonValue::CreateNullValue();auto url=attachment_->display_url(*image);return url?JsonValue::CreateStringValue(winrt::to_hstring(*url)):JsonValue::CreateNullValue();
  }catch(...){return op==LocalOp::attachment_preview?JsonValue::CreateNullValue():denied();}
 }
 // A user picking an item from the actual native output menu obtains a
 // separate owner gesture, exact native card/formats and host-generated name.
 // Neither this proposal nor its approve/cancel callback is a WebMessage op.
 std::optional<exp::Proposal> prepare_export(exp::Gesture const& native,exp::Request const& request,uint64_t now,uint64_t nonceA,uint64_t nonceB){if(service_busy_||!synchronize(now)||!export_)return {};auto view=binding_.exporting();if(!view||native.view!=*view||!native.native_owner_input)return {};Busy busy(service_busy_);return export_->prepare(native,request,now,nonceA,nonceB);}
 std::optional<exp::Proposal> prepare_png_copy(exp::Gesture const& native,exp::Request const& request,uint64_t now,uint64_t nonceA,uint64_t nonceB){if(service_busy_||!synchronize(now)||!export_)return {};auto view=binding_.exporting();if(!view||native.view!=*view||!native.native_owner_input)return {};Busy busy(service_busy_);return export_->prepare_png_copy(native,request,now,nonceA,nonceB);}
 std::optional<exp::Proposal> prepare_recipe(exp::Gesture const& native,exp::Request const& request,exp::Recipe recipe,uint64_t now,uint64_t nonceA,uint64_t nonceB){if(service_busy_||!synchronize(now)||!export_)return {};auto view=binding_.exporting();if(!view||native.view!=*view||!native.native_owner_input)return {};Busy busy(service_busy_);return export_->prepare_recipe(native,request,recipe,now,nonceA,nonceB);}
 batch::Receipt resolve_export(exp::Gesture const& native,exp::Proposal const& proposal,bool accepted,uint64_t now){batch::Receipt denied;denied.approval_status=2;if(service_busy_||!synchronize(now)||!export_)return denied;auto view=binding_.exporting();if(!view||native.view!=*view||proposal.view!=*view||!native.native_owner_input)return denied;Busy busy(service_busy_);return export_->resolve(native,proposal,accepted,now);}
 std::optional<att::Copy> native_copy(att::Gesture const& native,uint64_t now){if(!synchronize(now)||!attachment_)return {};auto view=binding_.attachment();if(!view||native.view!=*view||!native.native_owner_input)return {};return attachment_->copy(native,now);}
 void close(uint64_t now=GetTickCount64()){if(!owner())return;closed_=true;if(attachment_)attachment_->close();if(export_)export_->close(now);attachment_=nullptr;export_=nullptr;last_.clear();ready_=false;if(revision_!=0xffffffff)revision_++;try{panel_.set_private_attachments(rows(),revision_,false);}catch(...){}}
};
}
