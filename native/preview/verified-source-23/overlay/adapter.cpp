#define NOMINMAX
#include <windows.h>
#include <WebView2.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Data.Json.h>
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cwctype>
#include <iostream>
#include <optional>
#include <string>
#include <string_view>
#include <vector>
#include "scripts.h"
using namespace winrt;
using namespace Windows::Data::Json;
using std::wstring;using std::wstring_view;
using std::vector;
namespace dotty_bridge {
enum class Call: uint32_t{unknown=0,inactive=1,active=2};
enum class Kind:uint32_t{language=1,choice=2,setup=3};
enum class Op:uint32_t{status=1,follow=2,history=3,send=4,choice=5,prepare=6,attachment_status=7,attachment_clear=8,send_attached=9,observe=10,observe_clear=11,read=12,image_rect=13,image_data=14};
struct Stamp {uint32_t generation,ticket,operation; bool operator==(const Stamp&)const=default;};
bool accept(Stamp pending,Stamp arrived,bool top_frame,bool exact){
 return top_frame&&exact&&pending.generation&&pending.ticket&&pending.operation&&pending==arrived;
}
bool id_ok(wstring_view s){
 if(s.size()<8||s.size()>512||s.find_first_not_of(L"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789._~-")!=wstring_view::npos)return false;
 wstring lower(s);std::transform(lower.begin(),lower.end(),lower.begin(),[](auto c){return towlower(c);});
 for(auto reserved:{L"overview",L"settings",L"discover",L"new",L"create",L"manage",L"welcome",L"onboarding",L"customize",L"activity",L"notifications"})if(lower==reserved)return false;
 return true;
}
// Native gate intentionally accepts only canonical verified paths and query
// forms, not encoded/ambiguous/extra params. Other forms use official UI fallback.
// Current JavaScript still checks exact personalDotId inside the official DOM.
bool exact_route(wstring_view url,wstring_view id){
 if(!id_ok(id))return false;
 wstring base=L"https://chatgpt.com/dots";
 return url==base+L"/"+wstring(id)||url==base+L"/"+wstring(id)+L"/"||
        url==base+L"?id="+wstring(id)||url==base+L"/?id="+wstring(id);
}
bool safe_string(wstring_view s,size_t max,bool nonempty=true){
 if(s.size()>max||(nonempty&&s.empty()))return false;
 return s.find(L'\0')==wstring_view::npos;
}
bool no_controls(wstring_view s){return std::none_of(s.begin(),s.end(),[](auto ch){return ch<32||ch==127;});}
bool nonce_ok(wstring_view s){return s.size()>=16&&s.size()<=96&&s.find_first_not_of(L"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_-")==wstring_view::npos;}
wstring escape_lines(wstring s){
 for(auto [c,esc]: {std::pair<wchar_t,const wchar_t*>{0x2028,L"\\u2028"},{0x2029,L"\\u2029"}})
  for(size_t p=0;(p=s.find(c,p))!=wstring::npos;p+=6)s.replace(p,1,esc);
 return s;
}
wstring quote(wstring_view s){return escape_lines(wstring(JsonValue::CreateStringValue(hstring(s)).Stringify()));}
wstring field(JsonObject const& o,const wchar_t* k,size_t max,bool nonempty=true){
 auto v=o.GetNamedValue(k);if(v.ValueType()!=JsonValueType::String)throw 1;
 wstring s(v.GetString());if(!safe_string(s,max,nonempty))throw 1;return s;
}
bool boolean(JsonObject const& o,const wchar_t* k){auto v=o.GetNamedValue(k);if(v.ValueType()!=JsonValueType::Boolean)throw 1;return v.GetBoolean();}
struct Card{
 wstring id;vector<wstring> labels;std::optional<wstring> selected;Kind kind=Kind::language;std::optional<wstring> prompt;
 wstring json()const{
  // Preserve JS card insertion order exactly; languageScript compares JSON.stringify.
  wstring out=L"{\"id\":"+quote(id)+L",\"labels\":[";
  for(size_t i=0;i<labels.size();i++){if(i)out+=L",";out+=quote(labels[i]);}
  out+=L"],\"selected\":";out+=selected?quote(*selected):L"null";
  if(kind!=Kind::language)out+=L",\"kind\":"+quote(kind==Kind::setup?L"setup":L"choice");
  if(prompt)out+=L",\"prompt\":"+quote(*prompt);
  return out+L"}";
 }
};
Card card_from(JsonObject const& o){
 Card c;c.id=field(o,L"id",512);auto arr=o.GetNamedArray(L"labels");
 if(arr.Size()<1||arr.Size()>8)throw 1;
 for(auto v:arr){if(v.ValueType()!=JsonValueType::String)throw 1;wstring s(v.GetString());
  if(!safe_string(s,160)||!no_controls(s)||std::find(c.labels.begin(),c.labels.end(),s)!=c.labels.end())throw 1;c.labels.push_back(s);}
 auto selected=o.GetNamedValue(L"selected");if(selected.ValueType()==JsonValueType::String){c.selected=wstring(selected.GetString());if(std::find(c.labels.begin(),c.labels.end(),*c.selected)==c.labels.end())throw 1;}
 else if(selected.ValueType()!=JsonValueType::Null)throw 1;
 if(o.HasKey(L"kind")){auto kind=field(o,L"kind",12);if(kind==L"choice")c.kind=Kind::choice;else if(kind==L"setup")c.kind=Kind::setup;else throw 1;}
 if(c.kind!=Kind::setup&&arr.Size()<2)throw 1;
 if(o.HasKey(L"prompt"))c.prompt=field(o,L"prompt",400,false);
 auto count=3u+(c.kind!=Kind::language)+(c.prompt.has_value());if(o.Size()!=count)throw 1;
 return c;
}
struct Status{
 bool connected=false,ready=false,busy=false,draft=false,attachments=false,latest=false,working=false,pending=false;
 Call call=Call::unknown;wstring assistant_id,assistant_text,user_id,image_id;std::optional<Card> card;
};
std::optional<Status> status_from(wstring_view raw){
 try{
  if(raw.empty()||raw.size()>131072)return {};
  auto o=JsonObject::Parse(hstring(raw));Status s;
  s.connected=boolean(o,L"connected");if(!s.connected)return s; // offline cannot authorize actions
  s.ready=boolean(o,L"ready");s.busy=boolean(o,L"busy");s.draft=boolean(o,L"draftPresent");s.attachments=boolean(o,L"attachmentsPresent");
  s.latest=boolean(o,L"atLatest");s.working=boolean(o,L"workingIndicator");s.pending=boolean(o,L"pendingUser");
  auto call=o.GetNamedValue(L"callActive");if(call.ValueType()==JsonValueType::Boolean)s.call=call.GetBoolean()?Call::active:Call::inactive;else if(call.ValueType()!=JsonValueType::Null)return {};
  auto assistant=o.GetNamedValue(L"latestAssistant");if(assistant.ValueType()==JsonValueType::Object){
   auto a=assistant.GetObject();s.assistant_id=field(a,L"id",512);s.assistant_text=field(a,L"text",12000,false);
  }else if(assistant.ValueType()!=JsonValueType::Null)return {};
  auto user=o.GetNamedValue(L"latestUser");if(user.ValueType()==JsonValueType::Object)s.user_id=field(user.GetObject(),L"id",512);else if(user.ValueType()!=JsonValueType::Null)return {};
  auto card=o.GetNamedValue(L"languageCard");if(card.ValueType()==JsonValueType::Object){s.card=card_from(card.GetObject());if(s.card->id!=s.assistant_id||!s.latest)return {};}else if(card.ValueType()!=JsonValueType::Null)return {};
  auto image=o.GetNamedValue(L"imageId");if(image.ValueType()==JsonValueType::String){s.image_id=wstring(image.GetString());if(!safe_string(s.image_id,512)||s.image_id!=s.assistant_id||!s.latest)return {};}else if(image.ValueType()!=JsonValueType::Null)return {};
  if(!s.latest&&(!s.assistant_id.empty()||s.card||!s.image_id.empty()))return {};
  return s;
 }catch(...){return {};}
}
struct FileMeta{wstring name;uint64_t size;};
bool image_name(wstring const& name){
 auto p=name.rfind(L'.');if(p==wstring::npos)return false;wstring ext=name.substr(p);std::transform(ext.begin(),ext.end(),ext.begin(),[](auto c){return towlower(c);});
 for(auto e:{L".png",L".jpg",L".jpeg",L".gif",L".webp",L".bmp",L".tif",L".tiff",L".heic",L".heif",L".avif",L".svg",L".ico"})if(ext==e)return true;return false;
}
std::optional<wstring> files_json(vector<FileMeta> const& files){
 if(files.empty()||files.size()>20)return {};
 vector<wstring> seen;wstring out=L"[";
 for(auto const& f:files){
  if(!safe_string(f.name,255)||!no_controls(f.name)||f.name.find_first_of(L"/\\")!=wstring::npos||f.name==L"."||f.name==L".."||f.name.find_first_not_of(L" \t\r\n")==wstring::npos||
     f.size>(image_name(f.name)?20ull:512ull)*1024*1024)return {};
  wstring lower=f.name;std::transform(lower.begin(),lower.end(),lower.begin(),[](auto c){return towlower(c);});
  if(std::find(seen.begin(),seen.end(),lower)!=seen.end())return {};seen.push_back(lower);
  if(seen.size()>1)out+=L",";
  out+=L"{\"name\":"+quote(f.name)+L",\"size\":"+std::to_wstring(f.size)+L"}";
 }
 return out+L"]";
}
struct AttachmentStatus{bool ok=false,ready=false;wstring selector,reason;};
std::optional<AttachmentStatus> attachment_from(wstring_view raw,Op op,wstring_view nonce){
 try{
  if(!nonce_ok(nonce)||raw.size()>32768)return {};
  auto o=JsonObject::Parse(hstring(raw));AttachmentStatus s;s.ok=boolean(o,L"ok");s.ready=boolean(o,L"ready");s.reason=field(o,L"reason",128);
  if(op==Op::prepare&&s.ok){s.selector=field(o,L"selector",256);if(s.selector!=L"input[type=\"file\"][data-dotty-attachment-target=\""+wstring(nonce)+L"\"]"||s.ready)return {};}
  else if(o.HasKey(L"selector"))return {};
  if(s.ready&&(!s.ok||op!=Op::attachment_status))return {};
  return s;
 }catch(...){return {};}
}
struct SendResult{bool submitted=false,confirmed=false,ok=false;};
std::optional<SendResult> send_from(wstring_view raw){
 try{if(raw.size()>32768)return {};auto o=JsonObject::Parse(hstring(raw));SendResult s{boolean(o,L"submitted"),boolean(o,L"confirmed"),boolean(o,L"ok")};
 if(s.ok!=s.confirmed||(s.confirmed&&!s.submitted))return {};return s;}catch(...){return {};}
}
// Single-pass substitution against original template only. Replacements can never
// be reinterpreted as subsequent slots; quotes and line separators are escaped.
struct Slot{wstring_view token;wstring value;size_t count=1;};
std::optional<wstring> render_slots(wstring_view source,vector<Slot> const& slots){
 struct Replacement{size_t begin,end;wstring const* value;};vector<Replacement> reps;
 for(auto const& s:slots){
  size_t found=0,p=0;while((p=source.find(s.token,p))!=wstring_view::npos){reps.push_back({p,p+s.token.size(),&s.value});p+=s.token.size();found++;}
  if(found!=s.count)return {};
 }
 std::sort(reps.begin(),reps.end(),[](auto a,auto b){return a.begin<b.begin;});
 wstring out;size_t cur=0;
 for(auto const& r:reps){if(r.begin<cur)return {};out.append(source.substr(cur,r.begin-cur));out+=*r.value;cur=r.end;}
 out.append(source.substr(cur));return out;
}
struct Request{
 Op op;wstring expected_id,current_url,text,nonce,label,row;
 vector<FileMeta> files;
 bool gesture=false,hidden=false,attachment_bound=false,attachment_ready=false,attempted=false;
 Status status;
 bool display_read_authorized=false; // Host-only current-reply direct PNG display; never rectangle/capture/mutation.
};
enum class Disposition{reject,execute,official};
struct ScriptResult{Disposition disposition=Disposition::reject;wstring script;};
ScriptResult build(Request const& r){
 using namespace templates;
 try{
  if(!exact_route(r.current_url,r.expected_id))return {};
  if(r.display_read_authorized&&(r.op!=Op::image_data||r.gesture||r.status.attachments||r.row!=r.status.assistant_id||r.row.empty()))return {};
  const auto id=Slot{slot_id,quote(r.expected_id)};
  const auto nonce=Slot{slot_nonce,quote(r.nonce)};
  const auto text=Slot{slot_text,quote(r.text)};
  const auto row=Slot{slot_row,quote(r.row)};
  const auto label=Slot{slot_label,quote(r.label)};
  wstring_view code;vector<Slot> slots;
  switch(r.op){
  case Op::status:code=js_status;slots={id};break;
  case Op::follow:if(!r.hidden)return {};code=js_status_follow;slots={id};break;
  case Op::history:code=js_history;slots={id};break;
  case Op::send:
    if(!r.gesture||!r.status.connected||r.status.busy||r.status.call==Call::active||r.status.draft||r.status.attachments||!safe_string(r.text,8000))return {};
    code=js_send;slots={id,text};break;
  case Op::choice:
    if(!r.gesture||!r.status.connected||!r.status.latest||!r.status.card||r.attempted||
       r.status.card->id!=r.status.assistant_id||std::find(r.status.card->labels.begin(),r.status.card->labels.end(),r.label)==r.status.card->labels.end())return {};
    if(r.status.card->kind==Kind::setup||r.status.call==Call::unknown)return {Disposition::official,{}};
    if(r.status.busy||r.status.call!=Call::inactive||r.status.draft||r.status.attachments||r.status.card->selected)return {};
    code=js_choice;slots={id,{slot_card,r.status.card->json()},label};break;
  case Op::prepare:case Op::attachment_status:case Op::send_attached:{
    if(!r.gesture||!nonce_ok(r.nonce)||!r.status.connected||r.status.busy||r.status.call==Call::active)return {};
    if(r.op==Op::prepare&&(r.status.draft||r.status.attachments))return {};
    if(r.op!=Op::prepare&&!r.attachment_bound)return {};
    auto f=files_json(r.files);if(!f)return {};
    if(r.op==Op::send_attached){
      if(!r.attachment_ready||r.status.draft||!safe_string(r.text,8000,false))return {};
      code=js_send_attached;slots={{slot_id,id.value,2},text,{slot_files,*f},nonce};
    }else{code=r.op==Op::prepare?js_attach_prepare:js_attach_status;slots={id,{slot_files,*f},nonce};}
    break;
  }
  case Op::attachment_clear:if(!r.attachment_bound||!nonce_ok(r.nonce))return {};code=js_attach_clear;slots={id,nonce};break;
  case Op::observe:if(!nonce_ok(r.nonce))return {};code=js_observe;slots={id,nonce};break;
  case Op::observe_clear:if(!nonce_ok(r.nonce))return {};code=js_observe_clear;slots={nonce};break;
  case Op::read:
    if(!r.gesture||!r.status.connected||r.row.empty()||r.row!=r.status.assistant_id||!r.status.latest)return {};
    code=js_read;slots={id,row};break;
  case Op::image_rect:case Op::image_data:
    if((!r.gesture&&!(r.op==Op::image_data&&r.display_read_authorized))||!r.status.connected||r.row.empty()||r.row!=r.status.image_id||!r.status.latest)return {};
    code=r.op==Op::image_rect?js_image_rect:js_image_data;slots={id,row};break;
  default:return {};
  }
  auto script=render_slots(code,slots);if(!script)return {};return {Disposition::execute,*script};
 }catch(...){return {};}
}
// Real COM boundary for future lightweight/windows.cpp integration. No controller
// is created here. Caller owns lifecycle, ticket/timeout, exact completion checks.
// WebView2 ExecuteScript does not await a Promise in older SDK/runtime versions;
// a bounded, generation-stamped own slot carries one eventual result.
std::optional<wstring> slot_key(Stamp s,wstring_view command_nonce){
 if(!s.generation||!s.ticket||!s.operation||!nonce_ok(command_nonce))return {};
 return L"__dotty_native_result_"+wstring(command_nonce)+L"_"+std::to_wstring(s.generation)+L"_"+std::to_wstring(s.ticket)+L"_"+std::to_wstring(s.operation);
}
std::optional<wstring> begin_script(Request const& r,Stamp s,wstring_view command_nonce){
 if(s.operation!=uint32_t(r.op))return {};
 auto key=slot_key(s,command_nonce);if(!key)return {};
 auto built=build(r);if(built.disposition!=Disposition::execute)return {};
 const auto k=quote(*key);
 return L"(()=>{const k="+k+L";if(Object.prototype.hasOwnProperty.call(window,k))return false;"
 L"const slot={done:false,value:null};window[k]=slot;"
 L"Promise.resolve("+built.script+L").then(v=>{if(window[k]===slot){slot.value=v;slot.done=true}},()=>{if(window[k]===slot)slot.done=true});return true})()";
}
std::optional<wstring> poll_script(Stamp s,wstring_view command_nonce,bool cancel=false){
 auto key=slot_key(s,command_nonce);if(!key)return {};const auto k=quote(*key);
 if(cancel)return L"(()=>{const k="+k+L";return delete window[k]})()";
 return L"(()=>{const k="+k+L";const slot=window[k];if(!slot||slot.done!==true)return {done:false};"
 L"const value=slot.value;delete window[k];return {done:true,value}})()";
}
bool source_is(ICoreWebView2* web,wstring_view source,wstring_view id){
 if(!web||!exact_route(source,id))return false;
 LPWSTR raw=nullptr;HRESULT hr=web->get_Source(&raw);if(FAILED(hr)||!raw)return false;
 wstring current(raw);CoTaskMemFree(raw);return current==source;
}
HRESULT execute_checked(ICoreWebView2* web,Request const& request,Stamp stamp,wstring_view nonce,ICoreWebView2ExecuteScriptCompletedHandler* completion){
 if(!web||!completion)return E_INVALIDARG;
 if(!source_is(web,request.current_url,request.expected_id))return E_ACCESSDENIED;
 auto built=begin_script(request,stamp,nonce);if(!built)return E_ACCESSDENIED;
 return web->ExecuteScript(built->c_str(),completion);
}
HRESULT poll_checked(ICoreWebView2* web,wstring_view source,wstring_view id,Stamp stamp,wstring_view nonce,bool cancel,ICoreWebView2ExecuteScriptCompletedHandler* completion){
 if(!web||!completion)return E_INVALIDARG;
 if(!source_is(web,source,id))return E_ACCESSDENIED;
 auto built=poll_script(stamp,nonce,cancel);if(!built)return E_ACCESSDENIED;
 return web->ExecuteScript(built->c_str(),completion);
}
// Narrow fixed layout status flags for the eventual Blood service; no arbitrary
// page objects cross ABI. Text/card extraction remains bounded C++ typed data.
struct StatusWire{uint32_t version,flags,call,card_kind,label_count,assistant_id_utf8,assistant_text_utf8;};
extern "C" __declspec(dllexport) uint32_t dotty_bridge_status_utf8(const char* raw,size_t n,StatusWire* out) noexcept{
 try{
  if(!raw||!out||!n||n>524288)return 0;
  auto s=status_from(to_hstring(std::string_view(raw,n)));if(!s)return 0;
  *out={1,uint32_t(s->connected)|uint32_t(s->ready)<<1|uint32_t(s->busy)<<2|uint32_t(s->draft)<<3|uint32_t(s->attachments)<<4|uint32_t(s->latest)<<5|uint32_t(s->working)<<6|uint32_t(s->pending)<<7,
      uint32_t(s->call),s->card?uint32_t(s->card->kind):0,s->card?uint32_t(s->card->labels.size()):0,
      uint32_t(to_string(hstring(s->assistant_id)).size()),uint32_t(to_string(hstring(s->assistant_text)).size())};
  return 1;
 }catch(...){return 0;}
}
}
