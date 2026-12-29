#pragma once
#include "owned-media-backend.hpp"
namespace dotty_owned_media {
// Trusted picker result for recipe/crop; no arbitrary JS path. Exact canonical
// source identity and ordered names are frozen, reread before proposal/approve.
struct ImageSource{uint64_t id;att::Meta meta;exp::Kind kind;};
class ImagePickAuthority;
class ImageSources{
 exp::View view_;uint64_t id_;exp::Recipe recipe_;bool approx_;std::vector<ImageSource> files_;
 ImageSources(exp::View view,uint64_t id,exp::Recipe recipe,bool approx,std::vector<ImageSource> files):view_(view),id_(id),recipe_(recipe),approx_(approx),files_(std::move(files)){}
 friend class ImagePickAuthority;
 static std::optional<ImageSources> select(exp::View view,uint64_t id,uint32_t purpose,std::span<const uint8_t> bytes,exp::Recipe recipe,bool approximate,std::function<std::optional<exp::View>()> read_view){
  try{if(!id||!recipe.valid()||!exp::eligible(view)||!read_view||read_view()!=std::optional<exp::View>(view)||(purpose!=4&&purpose!=5&&purpose!=7)||!wire(purpose,bytes))return {};
   size_t count=exp::le16(bytes,4),at=8;if(!count||count>(purpose==7?4u:1u))return {};std::vector<ImageSource> files;
   for(size_t i=0;i<count;++i){if(bytes.size()-at<4||bytes[at]!=1||bytes[at+1]!=0)return {};size_t n=exp::le16(bytes,at+2);at+=4;if(!n||n>att::MaxPath||n>(bytes.size()-at)/2)return {};std::wstring path;for(size_t k=0;k<n;++k){path.push_back(wchar_t(exp::le16(bytes,at)));at+=2;}
    auto meta=att::windows_selected::probe(path);if(!meta||meta->size>att::MaxRead||meta->size<33||!att::meta_ok(*meta,path))return {};
    auto kind=att::extension_is(meta->name,L"png")?exp::Kind::png:exp::Kind::jpg;if(purpose==4&&kind!=exp::Kind::png)return {};if(kind==exp::Kind::jpg&&!att::extension_is(meta->name,L"jpeg")&&!att::extension_is(meta->name,L"jpg"))return {};
    auto normalized=att::normalized(meta->name);if(!normalized)return {};for(auto const& prior:files){auto prior_name=att::normalized(prior.meta.name);if(!prior_name||prior.meta.identity==meta->identity||att::equal_fold(prior.meta.path,path)||att::equal_fold(*prior_name,*normalized))return {};}
    files.push_back({i+1,std::move(*meta),kind});}
   if(at!=bytes.size()||read_view()!=std::optional<exp::View>(view))return {};return ImageSources(view,id,recipe,approximate,std::move(files));
  }catch(...){return {};}
 }
 public:
 std::optional<exp::ImageGroup> read(uint64_t id,exp::Context context,exp::Current const& current,exp::ReadView const& read_view)const{
  try{if(id!=id_||!read_view||read_view()!=std::optional<exp::View>(view_)||!exp::is_current(context,current)||context.owner!=view_.owner||context.session!=view_.session||context.reply_sequence!=view_.reply_sequence)return {};
   exp::ImageGroup group{view_,id_,{},recipe_,approx_};for(auto const& file:files_){auto bytes=att::windows_selected::read_image(file.meta,att::MaxRead);if(!bytes||bytes->before!=file.meta||bytes->after!=file.meta||!exp::is_current(context,current)||read_view()!=std::optional<exp::View>(view_))return {};auto s=exp::snapshot(context,current,{file.id,file.kind,bytes->bytes},true,true,false);if(!s)return {};group.selected.push_back(std::move(*s));}
   return read_view()==std::optional<exp::View>(view_)&&exp::is_current(context,current)?std::optional<exp::ImageGroup>(std::move(group)):std::nullopt;
  }catch(...){return {};}
 }
};
// A trusted native menu action binds the exact export view, operation, recipe
// and serial to one OS selection. A raw wire or IPC path never creates consent.
class ImagePickAuthority{
 exp::ReadView view_;DWORD thread_=GetCurrentThreadId();uint64_t last_=0;
 struct Pending{exp::View view;uint64_t id;att::PickerTicket ticket;exp::Recipe recipe;bool approx;};std::optional<Pending> pending_;
 static att::View attachment_view(exp::View const& v){return {v.owner,v.session,v.controller,v.local_generation,v.remote_generation,v.reply_sequence,v.focus_epoch,v.panel==exp::Panel::chat?att::Panel::chat:v.panel==exp::Panel::reply?att::Panel::reply:att::Panel::other,v.source_exact,v.top_frame,v.busy,v.calling};}
 public:
 explicit ImagePickAuthority(exp::ReadView view):view_(std::move(view)){}
 void cancel(){if(thread_==GetCurrentThreadId())pending_.reset();}
 std::optional<att::PickerTicket> begin(exp::Gesture const& gesture,uint32_t purpose,exp::Recipe recipe,bool approx,uint64_t now,uint64_t nonceA,uint64_t nonceB){try{
  if(thread_!=GetCurrentThreadId()||pending_||!view_||!gesture.native_owner_input||gesture.operation!=exp::Op::prepare||!gesture.card_id||!gesture.serial||gesture.serial<=last_||!recipe.valid()||gesture.format!=recipe.format||(purpose!=4&&purpose!=5&&purpose!=7)||(purpose==4&&(recipe.crop!=exp::Crop::full||recipe.edge!=1280||recipe.format!=exp::Kind::png))||(!nonceA&&!nonceB)||now>UINT64_MAX-120000||view_()!=std::optional<exp::View>(gesture.view)||!exp::eligible(gesture.view))return {};
  auto av=attachment_view(gesture.view);if(!att::eligible(av))return {};last_=gesture.serial;att::PickerTicket ticket{av,gesture.serial,nonceA,nonceB,now+120000,purpose};pending_=Pending{gesture.view,gesture.card_id,ticket,recipe,approx};return ticket;
 }catch(...){return {};}}
 std::optional<ImageSources> complete(att::PickerTicket const& ticket,PickerResult const& selected,uint64_t now){if(thread_!=GetCurrentThreadId()||!pending_||pending_->ticket!=ticket)return {};auto pending=std::move(*pending_);pending_.reset();try{if(ticket.expiry<120000||now<ticket.expiry-120000||now>ticket.expiry||selected.status!=1||!view_||view_()!=std::optional<exp::View>(pending.view))return {};return ImageSources::select(pending.view,pending.id,ticket.purpose,selected.wire,pending.recipe,pending.approx,view_);}catch(...){return {};}}
};
enum class MenuAction:uint32_t{pin=1001,pins,pdf,txt,pptx,xlsx,csv,reply_image,frame,recipe,image,png,workspace,reset};
struct MenuEntry{MenuAction action;std::wstring label;bool legacy_enabled,supported;bool enabled()const{return legacy_enabled&&supported;}};
struct MenuFacts{bool reply_visible,table,slides,reply_image,film,custom_workspace;bool pin_backend,pins_backend,pdf_backend,txt_backend,pptx_backend,xlsx_backend,csv_backend,reply_image_backend,film_backend,recipe_backend,image_backend,png_backend,workspace_backend;};
inline std::vector<MenuEntry> menu_entries(MenuFacts f,bool de){std::vector<MenuEntry> out;auto add=[&](MenuAction a,const wchar_t* en,const wchar_t* ger,bool legacy,bool supported){out.push_back({a,de?ger:en,legacy,supported});};
 add(MenuAction::pin,L"Pin reply.",L"Antwort anheften.",f.reply_visible,f.pin_backend);add(MenuAction::pins,L"Private pins.",L"Private Pinnwand.",true,f.pins_backend);
 add(MenuAction::pdf,L"Reply as PDF",L"Antwort als PDF",f.reply_visible,f.pdf_backend);add(MenuAction::txt,L"Reply as text",L"Antwort als Text",f.reply_visible,f.txt_backend);
 add(MenuAction::pptx,L"Slides as PPTX",L"Folien als PPTX",f.reply_visible&&f.slides,f.pptx_backend);add(MenuAction::xlsx,L"Table as XLSX",L"Tabelle als XLSX",f.reply_visible&&f.table,f.xlsx_backend);add(MenuAction::csv,L"Table as CSV",L"Tabelle als CSV",f.reply_visible&&f.table,f.csv_backend);
 add(MenuAction::reply_image,L"Preview reply image",L"Antwortbild anzeigen",f.reply_visible&&f.reply_image,f.reply_image_backend);add(MenuAction::frame,L"Film frame as PNG",L"Filmbild als PNG",f.reply_visible&&f.film,f.film_backend);
 add(MenuAction::recipe,L"Image recipes",L"Bildrezepte",true,f.recipe_backend);add(MenuAction::image,L"Crop or convert image",L"Bild zuschneiden oder umwandeln",true,f.image_backend);add(MenuAction::png,L"PNG copy \u2013 max 1280 px wide",L"PNG-Kopie \u2013 max. 1280 px breit",true,f.png_backend);
 add(MenuAction::workspace,L"Choose workspace.",L"Arbeitsordner w\u00e4hlen.",true,f.workspace_backend);add(MenuAction::reset,L"Use Downloads/Dotty",L"Downloads/Dotty verwenden",f.custom_workspace,f.workspace_backend);return out;
}
inline std::optional<MenuAction> native_menu(HWND owner,std::vector<MenuEntry> const& entries,POINT pt,bool trusted_owner_event){
 DWORD pid=0;if(!trusted_owner_event||!owner||!IsWindow(owner)||!IsWindowVisible(owner)||GetWindowThreadProcessId(owner,&pid)!=GetCurrentThreadId()||pid!=GetCurrentProcessId()||entries.size()!=14)return {};HMENU h=CreatePopupMenu();if(!h)return {};struct Cleanup{HMENU h;~Cleanup(){DestroyMenu(h);}} cleanup{h};
 for(size_t i=0;i<entries.size();i++){if(i==2||i==12)if(!AppendMenuW(h,MF_SEPARATOR,0,nullptr))return {};auto const& e=entries[i];if(!AppendMenuW(h,MF_STRING|(e.enabled()?MF_ENABLED:MF_GRAYED),UINT_PTR(e.action),e.label.c_str()))return {};}
 // Only explicit native owner event; no SetForegroundWindow or global input.
 auto chosen=TrackPopupMenuEx(h,TPM_RETURNCMD|TPM_NONOTIFY|TPM_RIGHTBUTTON,pt.x,pt.y,owner,nullptr);for(auto const& e:entries)if(e.enabled()&&uint32_t(e.action)==chosen)return e.action;return {};
}
// Match legacy `new Date().toISOString().slice(0,10)` and random UUID prefix;
// a 32-bit random suffix is enough for the existing atomic nonoverwrite name
// contract. No caller-supplied filename or quiet collision retry.
inline std::optional<std::string> filename(exp::Kind kind){auto ext=exp::extension(kind);if(ext.empty())return {};SYSTEMTIME now{};GetSystemTime(&now);std::array<uint8_t,4> random{};if(BCryptGenRandom(nullptr,random.data(),ULONG(random.size()),BCRYPT_USE_SYSTEM_PREFERRED_RNG)<0)return {};char prefix[32]{};auto n=std::snprintf(prefix,sizeof prefix,"Dotty-%04u-%02u-%02u-",unsigned(now.wYear),unsigned(now.wMonth),unsigned(now.wDay));if(n!=17)return {};std::string out(prefix,size_t(n));constexpr char hex[]="0123456789abcdef";for(auto b:random){out.push_back(hex[b>>4]);out.push_back(hex[b&15]);}out.push_back('.');out+=ext;return exp::app_filename(out,kind)?std::optional<std::string>(std::move(out)):std::nullopt;}
inline std::optional<exp::Request> document_request(MenuEntry const& chosen,exp::Card const& card,exp::View const& view){if(!chosen.enabled()||card.view!=view||!exp::eligible(view)||!exp::card_digest(card))return {};exp::Kind format;switch(chosen.action){case MenuAction::pdf:format=exp::Kind::pdf;break;case MenuAction::txt:format=exp::Kind::txt;break;case MenuAction::pptx:if(card.kind!=exp::CardKind::slides)return {};format=exp::Kind::pptx;break;case MenuAction::xlsx:if(card.kind!=exp::CardKind::table)return {};format=exp::Kind::xlsx;break;case MenuAction::csv:if(card.kind!=exp::CardKind::table)return {};format=exp::Kind::csv;break;default:return {};}
 auto name=filename(format);return name?std::optional<exp::Request>(exp::Request{card.id,format,{*name}}):std::nullopt;
}
inline std::optional<exp::Request> conversion_request(exp::ImageGroup const& group,exp::View const& view){if(group.view!=view||!exp::eligible(view)||!group.id||!group.recipe.valid()||group.selected.empty()||group.selected.size()>4)return {};exp::Request out{group.id,group.recipe.format,{}};for(auto const& src:group.selected){if(!src.id)return {};auto name=filename(out.format);if(!name||std::find(out.filenames.begin(),out.filenames.end(),*name)!=out.filenames.end())return {};out.filenames.push_back(std::move(*name));}return out;}
inline std::wstring review_text(batch::Review const& review,bool de){std::wstring out=de?L"Dateien genau wie angezeigt speichern?\n":L"Save exactly these files?\n";out+=review.destination+L"\n";constexpr wchar_t hex[]=L"0123456789abcdef";for(auto const& item:review.items){out+=L"\n"+std::wstring(item.filename.begin(),item.filename.end())+L"  ("+std::to_wstring(item.length)+L" bytes)\nSHA-256: ";for(auto b:std::span<const uint8_t>(reinterpret_cast<const uint8_t*>(&item.digest),sizeof(item.digest))){out.push_back(hex[b>>4]);out.push_back(hex[b&15]);}}return out;}
inline std::wstring receipt_text(batch::Receipt const& r,bool de){if(r.approval_status==3)return de?L"Abgebrochen. Keine Datei gespeichert.":L"Cancelled. No file saved.";if(r.approval_status!=1)return de?L"Nicht freigegeben. Keine Datei gespeichert.":L"Not approved. No file saved.";std::wstring out;if(r.setup_failed)out=de?L"Zielordner nicht verf\u00fcgbar.\n":L"Output directory unavailable.\n";for(auto const& i:r.items){out+=std::wstring(i.filename.begin(),i.filename.end())+L": ";switch(i.status){case batch::ItemStatus::saved:out+=de?L"Gespeichert":L"Saved";break;case batch::ItemStatus::failed:out+=de?L"Fehler, nicht gespeichert":L"Failed, not saved";break;case batch::ItemStatus::uncertain:out+=de?L"Unklar, nicht erneut versuchen":L"Uncertain; do not retry";break;default:out+=de?L"Nicht versucht":L"Not attempted";break;}out+=L"\n";}return out;}
}
