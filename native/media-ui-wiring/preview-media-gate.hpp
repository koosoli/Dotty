#pragma once
// Include after local-panel.cpp, private-local-services.hpp and canonical
// owned-media-backend headers. No real picker/menu/device/upload in fixture.
#include "owned-media-menu.hpp"
#include "card-frame-cache.hpp"
#include "recipe-library.hpp"
namespace dotty_media_ui {
namespace att=dotty_attachment;namespace exp=dotty_export_host;namespace batch=dotty_batch;namespace own=dotty_owned_media;namespace priv=dotty_private_services;
using dotty_local::LocalBoundary;using dotty_local::LocalSource;using dotty_local::LocalRequest;using dotty_local::LocalOp;using dotty_local::Permit;using winrt::Windows::Data::Json::IJsonValue;
struct MenuIntent{exp::View view;own::MenuEntry entry;uint64_t serial,expiry,revision;};
// One native owner event per permission, menu selection, and publication
// decision. Host invokes approve_local/resolve only after real ApprovalStripGate
// accepted exact native HWND/notification/current context. Never from WebMessage.
class Gate{
 priv::Binding& binding_;LocalBoundary& boundary_;std::function<uint64_t()> clock_,revision_;DWORD thread_=GetCurrentThreadId();uint64_t serial_=0;uint32_t last_approved_request_=0;bool handling_=false,menu_authorized_=false,closed_=false;
 struct Activation{att::Gesture gesture;uint64_t expiry;};std::optional<Activation> activation_;
 std::optional<MenuIntent> menu_;bool claimed_=false;std::optional<exp::Proposal> proposal_;uint64_t proposal_revision_=0;
 bool owner()const{return GetCurrentThreadId()==thread_&&!closed_;}
 uint64_t next(){if(serial_==UINT64_MAX)return 0;return ++serial_;}
 struct Busy{bool& flag;explicit Busy(bool& f):flag(f){flag=true;}~Busy(){flag=false;}};
 std::optional<std::pair<att::Action,uint64_t>> action(LocalRequest const& req,Permit p){try{if(req.op==LocalOp::attachment_choose&&p==Permit::attachment_choose&&req.args.Size()==0)return std::pair(att::Action::pick_attachments,uint64_t(0));if(req.args.Size()!=1)return {};auto id=dotty_local::opaque_attachment_id(dotty_local::field(req.args,L"id",20));if(!id)return {};if(req.op==LocalOp::attachment_remove&&p==Permit::attachment_remove)return std::pair(att::Action::remove,*id);if(req.op==LocalOp::attachment_preview&&p==Permit::attachment_preview)return std::pair(att::Action::preview,*id);return {};}catch(...){return {};}}
 bool intent_current(MenuIntent const& lease,uint64_t now)const{auto view=binding_.exporting();return owner()&&revision_&&revision_()==lease.revision&&view&&*view==lease.view&&exp::eligible(*view)&&menu_&&menu_->serial==lease.serial&&menu_->view==lease.view&&menu_->entry.action==lease.entry.action&&menu_->entry.label==lease.entry.label&&menu_->entry.enabled()==lease.entry.enabled()&&menu_->expiry==lease.expiry&&menu_->revision==lease.revision&&now<=lease.expiry;}
 bool consume(MenuIntent const& lease,uint64_t now){if(!claimed_||!intent_current(lease,now))return false;menu_.reset();claimed_=false;return true;}
 std::optional<exp::Proposal> keep(std::optional<exp::Proposal> p,uint64_t revision){if(p&&revision_&&revision_()==revision){proposal_=*p;proposal_revision_=revision;return p;}return {}; }
 public:
 Gate(priv::Binding& binding,LocalBoundary& boundary,std::function<uint64_t()> revision,std::function<uint64_t()> clock=[](){return GetTickCount64();}):binding_(binding),boundary_(boundary),clock_(std::move(clock)),revision_(std::move(revision)){}
 bool in_call()const{return handling_;}
 bool modal()const{return handling_||proposal_.has_value()||menu_.has_value()||claimed_;}
 bool is_media(LocalRequest const& req)const{return req.op==LocalOp::attachment_choose||req.op==LocalOp::attachment_remove||req.op==LocalOp::attachment_preview||req.op==LocalOp::service_menu;}
 std::optional<Permit> permit(LocalRequest const& req)const{switch(req.op){case LocalOp::attachment_choose:return Permit::attachment_choose;case LocalOp::attachment_remove:return Permit::attachment_remove;case LocalOp::attachment_preview:return Permit::attachment_preview;case LocalOp::service_menu:return Permit::service_menu;default:return {};}}
 void invalidate(){if(owner()){activation_.reset();menu_.reset();proposal_.reset();proposal_revision_=0;claimed_=false;menu_authorized_=false;}}
 void close(){if(owner()){invalidate();closed_=true;}}
 // This is the ONLY callback passed to Dispatcher::TakeActivation. No page
 // args, request id, DOM isTrusted or renderer gesture bit grants authority.
 std::optional<att::Gesture> take(att::Action action,uint64_t id,uint64_t now){if(!owner()||!handling_||!activation_||activation_->gesture.action!=action||activation_->gesture.source_id!=id||now>activation_->expiry)return {};auto view=binding_.attachment();if(!view||*view!=activation_->gesture.view)return {};auto g=activation_->gesture;activation_.reset();return g;}
 std::optional<IJsonValue> approve_local(LocalSource const& source,LocalRequest const& req,Permit p,uint64_t now,bool native_owner_approval,priv::Dispatcher& dispatcher){
  if(!owner()||!clock_||!revision_||handling_||proposal_||menu_||claimed_||!native_owner_approval||!binding_.exact_source(source)||!req.id||req.id<=last_approved_request_||permit(req)!=std::optional<Permit>(p)||now>UINT64_MAX-2000)return {};
  last_approved_request_=req.id;const bool menu=req.op==LocalOp::service_menu;auto a=action(req,p);if(menu){if(req.args.Size()!=0)return {};auto view=binding_.exporting();if(!view||!exp::eligible(*view))return {};}else{auto view=binding_.attachment();if(!a||!view||!att::eligible(*view))return {};auto s=next();if(!s)return {};activation_=Activation{att::Gesture{*view,s,a->first,a->second,true},now+2000};}
  if(!boundary_.arm(source,p,now,true)){activation_.reset();return {};}
  // Dispatcher consumes exact native permit once. Own modal blocks nested
  // requests, status sends and accidental collapse/focus transfer in host.
  Busy busy(handling_);menu_authorized_=menu;std::optional<IJsonValue> result;try{result=dispatcher.handle(source,req,now);}catch(...){}
  activation_.reset();menu_authorized_=false;boundary_.take(source,p,clock_());return result;
 }
 // Direct actual native owner menu intent (not a WebMessage). Existing bound
 // visible local source required; root's Session.modal blocks every unrelated
 // action while TrackPopupMenu pumps. No synthetic LocalRequest or permit.
 bool open_native_menu(bool trusted_native_owner_event,std::function<bool()> show){if(!owner()||modal()||!trusted_native_owner_event||!show||!clock_||!revision_)return false;auto view=binding_.exporting();if(!view||!exp::eligible(*view))return false;Busy busy(handling_);menu_authorized_=true;bool ok=false;try{ok=show();}catch(...){}menu_authorized_=false;return ok;}
 // Callback for Dispatcher NativeMenu. This is reached only from a successfully
 // consumed service_menu Permit while approve_local holds the owner modal.
 bool capture_menu(std::vector<own::MenuEntry> const& entries,uint64_t now,std::function<std::optional<own::MenuAction>()> choose){
  if(!owner()||!handling_||!menu_authorized_||!choose||now>UINT64_MAX-120000)return false;menu_authorized_=false;menu_.reset();claimed_=false;auto before=binding_.exporting();if(!before||!exp::eligible(*before)||!revision_)return false;auto revision=revision_();
  std::optional<own::MenuAction> selected;try{selected=choose();}catch(...){return false;}auto after=binding_.exporting();if(!after||*after!=*before||revision_()!=revision)return false;if(!selected)return true;auto it=std::find_if(entries.begin(),entries.end(),[&](auto const& x){return x.action==*selected&&x.enabled();});if(it==entries.end())return false;auto after_time=clock_();if(after_time<now||after_time>now+120000||after_time>UINT64_MAX-120000)return false;auto s=next();if(!s)return false;menu_=MenuIntent{*before,*it,s,after_time+120000,revision};return true;
 }
 // Claimed only AFTER Dispatcher.handle returns (not reentrant TrackPopupMenu
 // callback). Host wizard owns subsequent explicit native picker choices.
 std::optional<MenuIntent> claim_menu(uint64_t now){if(!owner()||handling_||claimed_||proposal_||!menu_||!intent_current(*menu_,now))return {};claimed_=true;return menu_;}
 void cancel_menu(){if(owner()){menu_.reset();claimed_=false;}}
 std::optional<exp::Proposal> prepare_document(MenuIntent const& lease,exp::Card const& card,uint64_t now,uint64_t nonceA,uint64_t nonceB,priv::Dispatcher& dispatcher){if(handling_||proposal_||!intent_current(lease,now))return {};auto req=own::document_request(lease.entry,card,lease.view);if(!req||!consume(lease,now))return {};auto s=next();if(!s)return {};Busy busy(handling_);return keep(dispatcher.prepare_export({lease.view,s,exp::Op::prepare,req->format,req->card_id,true},*req,now,nonceA,nonceB),lease.revision);}
 // Image/recipe selection and crop/format choices are native owner wizard
 // events bound to same claimed menu lease, never arbitrary page paths.
 std::optional<exp::Proposal> prepare_images(MenuIntent const& lease,exp::ImageGroup const& group,uint64_t now,uint64_t nonceA,uint64_t nonceB,priv::Dispatcher& dispatcher){if(handling_||proposal_||!intent_current(lease,now)||(lease.entry.action!=own::MenuAction::image&&lease.entry.action!=own::MenuAction::recipe&&lease.entry.action!=own::MenuAction::png))return {};auto req=own::conversion_request(group,lease.view);if(!req||!consume(lease,now))return {};auto s=next();if(!s)return {};exp::Gesture g{lease.view,s,exp::Op::prepare,req->format,req->card_id,true};Busy busy(handling_);return keep(lease.entry.action==own::MenuAction::png?dispatcher.prepare_png_copy(g,*req,now,nonceA,nonceB):dispatcher.prepare_export(g,*req,now,nonceA,nonceB),lease.revision);}
 std::optional<exp::Proposal> prepare_recipe(MenuIntent const& lease,exp::Recipe recipe,uint64_t id,uint64_t now,uint64_t nonceA,uint64_t nonceB,priv::Dispatcher& dispatcher){if(handling_||proposal_||lease.entry.action!=own::MenuAction::recipe||!id||!recipe.valid()||!intent_current(lease,now))return {};auto filename=own::filename(exp::Kind::recipe);if(!filename||!consume(lease,now))return {};auto s=next();if(!s)return {};exp::Request req{id,exp::Kind::recipe,{*filename}};Busy busy(handling_);return keep(dispatcher.prepare_recipe({lease.view,s,exp::Op::prepare,req.format,id,true},req,recipe,now,nonceA,nonceB),lease.revision);}
 std::optional<exp::Proposal> review()const{return owner()?proposal_:std::nullopt;}
 batch::Receipt resolve(bool accepted,uint64_t now,bool native_owner_approval,priv::Dispatcher& dispatcher){batch::Receipt denied;denied.approval_status=2;if(!owner()||handling_||!native_owner_approval||!proposal_)return denied;auto view=binding_.exporting();if(!view||*view!=proposal_->view||!exp::eligible(*view)||!revision_||revision_()!=proposal_revision_){proposal_.reset();proposal_revision_=0;return denied;}auto p=*proposal_;proposal_.reset();proposal_revision_=0;auto s=next();if(!s)return denied;Busy busy(handling_);return dispatcher.resolve_export({*view,s,accepted?exp::Op::approve:exp::Op::cancel,p.format,p.card_id,true},p,accepted,now);}
};
}
