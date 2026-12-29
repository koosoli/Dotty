// COMPILE ONLY: fixed isolated local UI WebView source snapshot. Never execute
// or read actual user draft/account in synthetic fixtures. No remote script.
#define NOMINMAX
#include <windows.h>
#include <WebView2.h>
#include <wrl.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Data.Json.h>
#include <cmath>
#include "mic-bridge.hpp"
namespace dotty_mic_host::webview_local {
using Microsoft::WRL::ComPtr;using Microsoft::WRL::Callback;
inline bool exact_source(ICoreWebView2* web){LPWSTR raw=nullptr;if(!web||FAILED(web->get_Source(&raw))||!raw)return false;const bool exact=std::wstring_view(raw)==L"https://dotty-ui.invalid/avatar.html";CoTaskMemFree(raw);return exact;}
using StampCheck=std::function<bool(const LocalDictStamp&)>;
using ContextSnapshot=std::function<std::optional<DictContext>(const LocalDictStamp&)>;
using SampleCallback=std::function<void(std::optional<LocalDraftSample>)>;
// Native STA only. `current` verifies actual owning exact local controller,
// generation/request/route/focus/revision; `context` supplies actual OS state.
// No page content can manufacture these facts. All user draft output is bounded
// private callback data; never log or forward to official remote WebView.
bool snapshot_local_draft(ICoreWebView2* web,LocalDictStamp stamp,uint64_t serial,StampCheck current,ContextSnapshot context,SampleCallback done){
 if(!web||!stamp_valid(stamp)||!serial||!current||!context||!done||!exact_source(web)||!current(stamp))return false;
 constexpr wchar_t script[]=LR"((()=>{const p=document.body?.dataset.panel;if(p!=='chat'&&p!=='reply')return null;const f=document.getElementById(p+'-input');if(!f||document.activeElement!==f||!f.offsetWidth||typeof f.value!=='string'||f.value.length>8000||!Number.isInteger(f.selectionEnd)||f.selectionEnd<0||f.selectionEnd>f.value.length)return null;return {panel:p,value:f.value,caret:f.selectionEnd};})())";
 ComPtr<ICoreWebView2> held(web);const DWORD thread=GetCurrentThreadId();
 auto cb=Callback<ICoreWebView2ExecuteScriptCompletedHandler>([held,stamp,serial,current=std::move(current),context=std::move(context),done=std::move(done),thread](HRESULT hr,LPCWSTR json)->HRESULT{
  std::optional<LocalDraftSample> out;try{if(GetCurrentThreadId()==thread&&SUCCEEDED(hr)&&json&&exact_source(held.Get())&&current(stamp)&&wcsnlen_s(json,64001)<=64000){
   using namespace winrt::Windows::Data::Json;auto o=JsonObject::Parse(winrt::hstring(json));auto panel=o.GetNamedString(L"panel");auto value=o.GetNamedString(L"value");auto caret=o.GetNamedNumber(L"caret");auto c=context(stamp);
   if(((panel==L"chat"&&stamp.panel==LocalPanel::chat)||(panel==L"reply"&&stamp.panel==LocalPanel::reply))&&value.size()<=8000&&std::isfinite(caret)&&caret>=0&&caret<=value.size()&&std::floor(caret)==caret&&c&&same_context(stamp,*c)&&context_flags(*c)==15){U16 text;text.reserve(value.size());for(wchar_t x:value)text.push_back(static_cast<uint16_t>(x));out=LocalDraftSample{stamp,serial,c->now,Draft{*c,std::move(text),static_cast<size_t>(caret)}};}
  }}catch(...){}try{done(std::move(out));}catch(...){}return S_OK;});return SUCCEEDED(web->ExecuteScript(script,cb.Get()));
}
// Use existing exact LocalPreviewPort::respond(original LocalRequest, answer,
// expected generation) callback. It must recheck the native owning controller,
// request.id/local_generation and current route/focus before PostWebMessage.
// This helper consumes one delivery even if posting fails; no replay. Only
// recognized transcript goes to the local UI promise, never a remote WebView.
using PostResult=std::function<bool(const LocalDictStamp&,const winrt::Windows::Data::Json::JsonObject&)>;
bool deliver_local_draft(DraftMailbox& mailbox,const LocalDictStamp& stamp,const PostResult& post){
 if(!post||!stamp_valid(stamp))return false;auto delivery=mailbox.take(stamp);if(!delivery)return false;
 bool ok=false;try{using namespace winrt::Windows::Data::Json;std::wstring text;text.reserve(delivery->transcript.size());for(auto u:delivery->transcript)text.push_back(static_cast<wchar_t>(u));JsonObject result;result.Insert(L"ok",JsonValue::CreateBooleanValue(true));result.Insert(L"text",JsonValue::CreateStringValue(winrt::hstring(text)));ok=post(stamp,result);if(!text.empty())SecureZeroMemory(text.data(),text.size()*sizeof(wchar_t));}catch(...){}wipe(delivery->transcript);return ok;
}
} // namespace