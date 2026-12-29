#pragma once
#include "owned-media-menu.hpp"
namespace dotty_owned_media {
inline std::optional<exp::Recipe> parse_recipe(exp::Bytes const& bytes){if(bytes.empty()||bytes.size()>256)return {};try{
 // A valid typed recipe has ASCII fixed keys/values, integers and whitespace.
 // Reject malformed UTF8/non-ASCII rather than replacement normalization.
 if(std::any_of(bytes.begin(),bytes.end(),[](auto b){return b>127||b==0;}))return {};std::wstring raw(bytes.begin(),bytes.end());auto o=winrt::Windows::Data::Json::JsonObject::Parse(winrt::hstring(raw));if(o.Size()!=4||o.GetNamedNumber(L"v")!=1)return {};
 auto mode=o.GetNamedString(L"mode"),format=o.GetNamedString(L"format");auto edge=o.GetNamedNumber(L"edge");if(edge!=256&&edge!=640&&edge!=1280)return {};exp::Recipe out{mode==L"full"?exp::Crop::full:mode==L"square"?exp::Crop::square:mode==L"wide"?exp::Crop::wide:exp::Crop(99),uint32_t(edge),format==L"png"?exp::Kind::png:format==L"jpg"?exp::Kind::jpg:exp::Kind(99)};return out.valid()?std::optional<exp::Recipe>(out):std::nullopt;
 }catch(...){return {};}}
// Exact already-selected root identity + one explicit recipe picker result.
// This helper NEVER creates a root/workflow directory, reads arbitrary JSON,
// accepts remote/IPC paths, follows links or opens an unselected file.
struct RecipeRoot{std::wstring anchor;uint64_t mode;batch::Id identity;};
inline std::optional<exp::Recipe> read_recipe(RecipeRoot const& root,std::wstring const& selected){if(root.mode>1||!att::path_ok(root.anchor)||!att::path_ok(selected))return {};try{
 auto const api=atomic_api();batch::Handle anchor(api,api.open(batch::units(root.anchor),root.anchor.size()));if(!anchor||!exp::same(anchor.id(),root.identity))return {};
 auto folder=root.anchor+(root.mode==1?L"\\Dotty\\workflows":L"\\workflows");auto name=att::basename(selected);if(selected!=folder+L"\\"+name||!std::all_of(name.begin(),name.end(),[](wchar_t c){return c>=32&&c<=126;})||!exp::app_filename(std::string(name.begin(),name.end()),exp::Kind::recipe))return {};
 auto opened=att::windows_selected::open(selected,true);if(!opened)return {};auto before=att::windows_selected::facts(*opened);if(!before||before->size==0||before->size>256)return {};
 exp::Bytes bytes(size_t(before->size));DWORD got=0;if(!ReadFile(opened->file.h,bytes.data(),DWORD(bytes.size()),&got,nullptr)||got!=bytes.size())return {};auto after=att::windows_selected::facts(*opened);if(!after||*after!=*before||!exp::same(anchor.id(),root.identity))return {};return parse_recipe(bytes);
 }catch(...){return {};}}
class RecipePickAuthority{
 exp::ReadView view_;RecipeRoot root_;DWORD thread_=GetCurrentThreadId();uint64_t last_=0;
 struct Pending{exp::View view;att::PickerTicket ticket;};std::optional<Pending> pending_;
 public:
 RecipePickAuthority(exp::ReadView view,RecipeRoot root):view_(std::move(view)),root_(std::move(root)){}
 void cancel(){if(thread_==GetCurrentThreadId())pending_.reset();}
 std::optional<att::PickerTicket> begin(exp::Gesture const& gesture,uint64_t now,uint64_t nonceA,uint64_t nonceB){try{if(thread_!=GetCurrentThreadId()||pending_||!view_||!gesture.native_owner_input||gesture.operation!=exp::Op::prepare||gesture.format!=exp::Kind::recipe||!gesture.card_id||!gesture.serial||gesture.serial<=last_||(!nonceA&&!nonceB)||now>UINT64_MAX-120000||view_()!=std::optional<exp::View>(gesture.view)||!exp::eligible(gesture.view))return {};
  auto const& v=gesture.view;att::View av{v.owner,v.session,v.controller,v.local_generation,v.remote_generation,v.reply_sequence,v.focus_epoch,v.panel==exp::Panel::chat?att::Panel::chat:v.panel==exp::Panel::reply?att::Panel::reply:att::Panel::other,v.source_exact,v.top_frame,v.busy,v.calling};if(!att::eligible(av))return {};last_=gesture.serial;att::PickerTicket ticket{av,gesture.serial,nonceA,nonceB,now+120000,6};pending_=Pending{v,ticket};return ticket;
 }catch(...){return {};}}
 std::optional<exp::Recipe> complete(att::PickerTicket const& ticket,PickerResult const& selected,uint64_t now){if(thread_!=GetCurrentThreadId()||!pending_||pending_->ticket!=ticket)return {};auto pending=std::move(*pending_);pending_.reset();try{if(ticket.expiry<120000||now<ticket.expiry-120000||now>ticket.expiry||selected.status!=1||!view_||view_()!=std::optional<exp::View>(pending.view)||!wire(6,selected.wire))return {};auto const& b=selected.wire;if(b.size()<12||exp::le16(b,4)!=1||b[8]!=1||b[9]!=0)return {};size_t n=exp::le16(b,10);if(!n||n>att::MaxPath||12+2*n!=b.size())return {};std::wstring file;for(size_t i=0;i<n;++i)file.push_back(wchar_t(exp::le16(b,12+2*i)));auto result=read_recipe(root_,file);return view_()==std::optional<exp::View>(pending.view)?result:std::nullopt;}catch(...){return {};}}
};
}
