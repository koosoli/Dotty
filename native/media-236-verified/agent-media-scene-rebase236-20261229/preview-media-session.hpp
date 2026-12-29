#pragma once
#include "preview-media-gate.hpp"
namespace dotty_media_ui {
// Single owned native media service bundle. Root main supplies exact selected
// route/local owner facts through Binding and current CardKey, validated root,
// real owner HWND, and independent native approval callbacks. No parallel
// service or arbitrary path/script/permission IPC.
struct SessionHooks{
 HWND owner_window=nullptr;uint32_t language=0;std::optional<own::RecipeRoot> root;std::shared_ptr<void> local_lifetime;
 std::function<uint64_t()> clock,revision;priv::Nonce nonce;
 std::function<std::optional<own::CardKey>()> current_card;
 exp::ReadImages images;exp::PrintPort print;
 std::function<own::MenuFacts()> menu_facts;std::function<POINT()> menu_point;
};
class Session:public std::enable_shared_from_this<Session>{
 std::shared_ptr<priv::Binding> binding_owner_;priv::Binding& binding_;LocalBoundary& boundary_;dotty_local::PanelState& panel_;SessionHooks hooks_;
 Gate gate_;own::CardFrameCache cards_;std::unique_ptr<att::Host> attach_;std::unique_ptr<exp::Host> export_;
 std::unique_ptr<own::OwnedPicker> picker_;std::unique_ptr<priv::Dispatcher> dispatch_;bool closed_=false,retiring_=false;
 Session(std::shared_ptr<priv::Binding> binding,LocalBoundary& boundary,dotty_local::PanelState& panel,SessionHooks hooks):binding_owner_(std::move(binding)),binding_(*binding_owner_),boundary_(boundary),panel_(panel),hooks_(std::move(hooks)),gate_(binding_,boundary_,hooks_.revision,hooks_.clock),cards_(hooks_.current_card){}
 std::optional<exp::Card> card(){if(!hooks_.current_card)return {};auto current=hooks_.current_card();return current?cards_.get(current->id):std::nullopt;}
 bool menu(){if(!hooks_.menu_facts||!hooks_.menu_point)return false;auto facts=hooks_.menu_facts();auto c=card();facts.table=c&&c->kind==exp::CardKind::table;facts.slides=c&&c->kind==exp::CardKind::slides;
  facts.txt_backend=facts.txt_backend&&export_&&c;facts.pdf_backend=facts.pdf_backend&&export_&&c&&hooks_.print.env&&hooks_.print.web;facts.csv_backend=facts.csv_backend&&export_&&c&&!c->csv_frame.empty();facts.xlsx_backend=facts.xlsx_backend&&export_&&c&&!c->rows_frame.empty();facts.pptx_backend=facts.pptx_backend&&export_&&c&&!c->slides_frame.empty();facts.recipe_backend=facts.recipe_backend&&export_;facts.image_backend=facts.image_backend&&export_&&hooks_.images;facts.png_backend=facts.png_backend&&export_&&hooks_.images;
  auto entries=own::menu_entries(facts,hooks_.language==1);return gate_.capture_menu(entries,hooks_.clock(),[&]{return own::native_menu(hooks_.owner_window,entries,hooks_.menu_point(),true);});
 }
 public:
 static std::shared_ptr<Session> create(std::shared_ptr<priv::Binding> binding,LocalBoundary& boundary,dotty_local::PanelState& panel,SessionHooks hooks){try{
  if(!binding||!hooks.local_lifetime||!hooks.owner_window||!IsWindow(hooks.owner_window)||!hooks.clock||!hooks.revision||!hooks.nonce||hooks.language>1)return {};DWORD pid=0;if(GetWindowThreadProcessId(hooks.owner_window,&pid)!=GetCurrentThreadId()||pid!=GetCurrentProcessId())return {};
  auto out=std::shared_ptr<Session>(new Session(binding,boundary,panel,std::move(hooks)));auto av=binding->attachment();auto ev=binding->exporting();std::weak_ptr<Session> weak=out;auto now=out->hooks_.clock();if(av&&att::eligible(*av))out->attach_=own::make_attachment(*av,now,[binding]{return binding->attachment();});
  if(ev&&exp::eligible(*ev)&&out->hooks_.root){auto const& root=*out->hooks_.root;auto a=own::atomic_api();batch::Handle anchor(a,a.open(batch::units(root.anchor),root.anchor.size()));if(anchor&&exp::same(anchor.id(),root.identity)){exp::ReadImages images=out->hooks_.images;if(!images)images=[](uint64_t)->std::optional<exp::ImageGroup>{return {};};out->export_=own::make_export(*ev,now,root.mode,root.anchor,[binding]{return binding->exporting();},[weak](uint64_t id)->std::optional<exp::Card>{auto self=weak.lock();return self?self->cards_.get(id):std::nullopt;},std::move(images),out->hooks_.print);}}
  if(!out->attach_&&!out->export_)return {};out->picker_=std::make_unique<own::OwnedPicker>(out->hooks_.owner_window,[binding]{return binding->attachment();},out->hooks_.clock,out->hooks_.language);
  out->dispatch_=std::make_unique<priv::Dispatcher>(*binding,boundary,panel,out->attach_.get(),out->export_.get(),[weak](att::Action action,uint64_t id)->std::optional<att::Gesture>{auto self=weak.lock();return self?self->gate_.take(action,id,self->hooks_.clock()):std::nullopt;},[weak](att::PickerTicket const& ticket){auto self=weak.lock();return self?(*self->picker_)(ticket):own::PickerResult{3,{}};},out->hooks_.nonce,[weak]{auto self=weak.lock();return self&&self->menu();},out->hooks_.clock);
  if(!out->dispatch_->synchronize(now))return {};return out;
 }catch(...){return {};}}
 Session(Session const&)=delete;Session& operator=(Session const&)=delete;
 ~Session(){if(!closed_&&!gate_.in_call())try{close();}catch(...){} }
 bool active()const{return !closed_&&!retiring_;}
 bool modal()const{return retiring_||gate_.modal();}bool in_call()const{return gate_.in_call();}
 bool synchronize(){return active()&&!gate_.in_call()&&dispatch_&&dispatch_->synchronize(hooks_.clock());}
 bool blocks_send(){return !active()||gate_.modal()||!dispatch_||dispatch_->blocks_send(hooks_.clock());}
 Gate& gate(){return gate_;}priv::Dispatcher& dispatcher(){return *dispatch_;}
 bool open_native_menu(bool trusted_native_owner_event){auto lifetime=shared_from_this();if(!active())return false;auto ok=gate_.open_native_menu(trusted_native_owner_event,[this]{return menu();});return active()&&ok;}
 std::optional<IJsonValue> approve_local(LocalSource const& source,LocalRequest const& req,Permit permit,uint64_t now,bool native_owner_approval){auto lifetime=shared_from_this();if(!active()||!dispatch_)return {};auto result=gate_.approve_local(source,req,permit,now,native_owner_approval,*dispatch_);return active()?result:std::nullopt;}
 own::CardFrameCache& cards(){return cards_;}std::optional<exp::Card> current_card(){return active()?card():std::nullopt;}
 std::optional<exp::Context> export_context()const{return active()&&export_?std::optional<exp::Context>(export_->context()):std::nullopt;}
 own::PickerResult pick_owned(att::PickerTicket const& ticket){if(!active()||!gate_.modal()||!picker_)return {3,{}};return (*picker_)(ticket);}
 // Revoke immediately even if a nested native modal is active; never
 // resurrect the same Binding on in-place hide/reopen. Host MUST keep this
 // Session and its PanelState/local port alive until the call unwinds and
 // close succeeds, and must not construct a replacement before that.
 bool retire(){if(closed_)return true;retiring_=true;if(!binding_.revoke())return false;gate_.invalidate();cards_.invalidate();return gate_.in_call()?false:close();}
 // Only call after modal call stack returns. A route change during native modal
 // means current Binding mismatches, picker/host refuses; main defers destroy.
 bool close(){if(closed_)return true;if(gate_.in_call())return false;retiring_=true;if(!binding_.revoke())return false;closed_=true;gate_.close();cards_.invalidate();if(dispatch_)dispatch_->close(hooks_.clock());dispatch_.reset();picker_.reset();export_.reset();attach_.reset();return true;}
};
}
