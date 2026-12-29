#pragma once
#include "read-observer-policy.hpp"
#include <WebView2.h>
#include <wrl.h>
#include <winrt/Windows.Data.Json.h>
#include <array>
#include <functional>
#include <memory>
#include <cmath>
#include <cwchar>
namespace dotty_receive {
using Microsoft::WRL::ComPtr;using Microsoft::WRL::Callback;
using winrt::Windows::Data::Json::JsonObject;using winrt::hstring;
class OfficialObserver:public std::enable_shared_from_this<OfficialObserver>{
 using Receiver=ICoreWebView2DevToolsProtocolEventReceiver;
 ComPtr<ICoreWebView2> web_;std::array<ComPtr<Receiver>,4> receivers_;std::array<EventRegistrationToken,4> tokens_{};std::array<bool,4> subscribed_{};
 ContextProof proof_;bool alive_=false,runtime_requested_=false,runtime_=false,page_=false,pending_frame_=false;
 uint64_t frame_due_=0,frame_deadline_=0,frame_token_=0;
 std::function<bool()> scope_;std::function<void()> lost_;std::function<void(uint32_t,std::wstring_view)> signal_;std::function<void()> rejected_;
 bool current()const{return alive_&&web_&&scope_&&scope_();}
 bool same_web(ICoreWebView2* sender)const{if(!sender||!web_)return false;if(sender==web_.Get())return true;ComPtr<IUnknown> a,b;return SUCCEEDED(sender->QueryInterface(IID_PPV_ARGS(a.GetAddressOf())))&&SUCCEEDED(web_->QueryInterface(IID_PPV_ARGS(b.GetAddressOf())))&&a.Get()==b.Get();}
 void changed(std::optional<uint32_t> prior){if(prior&&prior!=proof_.context()&&lost_)lost_();}
 static std::optional<JsonObject> object(LPCWSTR text){
  if(!text)return{};auto n=wcsnlen_s(text,65537);if(!n||n>65536)return{};
  try{return JsonObject::Parse(hstring(std::wstring_view(text,n)));}catch(...){return {};}
 }
 static std::optional<JsonObject> event(ICoreWebView2DevToolsProtocolEventReceivedEventArgs* args,bool markerOnly){
  LPWSTR p=nullptr;if(!args||FAILED(args->get_ParameterObjectAsJson(&p))||!p)return {};
  // Do not parse unrelated console payloads. Bounded ASCII marker scan,
  // then only the exact typed one-string shape is accepted.
  auto n=wcsnlen_s(p,65537);if(!n||n>65536||(markerOnly&&std::wstring_view(p,n).find(L"[DOTTY_EVENT:")==std::wstring_view::npos)){CoTaskMemFree(p);return {};}
  auto o=object(p);CoTaskMemFree(p);return o;
 }
 static std::optional<uint32_t> id(JsonObject const& o,wchar_t const* name){
  try{auto v=o.GetNamedNumber(name,0);if(!std::isfinite(v)||v<=0||v>4294967295.0||std::floor(v)!=v)return{};return uint32_t(v);}catch(...){return{};}
 }
 static std::wstring frame(JsonObject const& o,wchar_t const* name){
  try{auto v=o.GetNamedString(name,L"");return v.size()<=128?std::wstring(v):std::wstring{};}catch(...){return{};}
 }
 HRESULT receive(unsigned which,ICoreWebView2DevToolsProtocolEventReceivedEventArgs* args){
  if(!current())return S_OK;auto prior=proof_.context();
  if(which==1){proof_.reset();pending_frame_=false;frame_deadline_=0;frame_due_=0;++frame_token_;changed(prior);return S_OK;}
  auto raw=event(args,which==3);if(!raw)return S_OK;
  try{
   if(which==0){auto o=raw->GetNamedObject(L"context"),aux=o.GetNamedObject(L"auxData");auto n=id(o,L"id");if(n&&aux.GetNamedBoolean(L"isDefault",false))proof_.add(*n,frame(aux,L"frameId"));changed(prior);}
   else if(which==2){if(auto n=id(*raw,L"executionContextId"))proof_.remove(*n);changed(prior);}
   else if(which==3){
    // No generic console capture or log. Only one exact inert marker is
    // handed to coordinator's nonce/route/generation guard; no text retained.
    if(raw->GetNamedString(L"type",L"")!=L"debug")return S_OK;
    auto args=raw->GetNamedArray(L"args");if(args.Size()!=1)return S_OK;
    auto a=args.GetAt(0).GetObject();if(a.GetNamedString(L"type",L"")!=L"string")return S_OK;
    auto value=a.GetNamedString(L"value",L"");
    if(value.size()>256||!std::wstring_view(value).starts_with(L"[DOTTY_EVENT:"))return S_OK;
    auto n=id(*raw,L"executionContextId");
    if(n&&prior&&*n==*prior&&signal_)signal_(*n,std::wstring_view(value));else if(rejected_)rejected_();
   }
  }catch(...){}
  return S_OK;
 }
 bool subscribe(unsigned which,wchar_t const* name){
  if(FAILED(web_->GetDevToolsProtocolEventReceiver(name,receivers_[which].GetAddressOf()))||!receivers_[which])return false;
  auto weak=weak_from_this();auto cb=Callback<ICoreWebView2DevToolsProtocolEventReceivedEventHandler>([weak,which](ICoreWebView2* sender,ICoreWebView2DevToolsProtocolEventReceivedEventArgs* args)->HRESULT{
   if(auto self=weak.lock();self&&self->same_web(sender))return self->receive(which,args);return S_OK;
  });
  subscribed_[which]=SUCCEEDED(receivers_[which]->add_DevToolsProtocolEventReceived(cb.Get(),&tokens_[which]));return subscribed_[which];
 }
 void enable_page(){
  if(!current())return;auto weak=weak_from_this();
  auto cb=Callback<ICoreWebView2CallDevToolsProtocolMethodCompletedHandler>([weak](HRESULT hr,LPCWSTR)->HRESULT{if(auto self=weak.lock();self&&self->current())self->page_=SUCCEEDED(hr);return S_OK;});
  if(FAILED(web_->CallDevToolsProtocolMethod(L"Page.enable",L"{}",cb.Get())))page_=false;
 }
 public:
 ~OfficialObserver(){close();}
 bool start(ICoreWebView2* web,std::function<bool()> scope,std::function<void()> lost,std::function<void(uint32_t,std::wstring_view)> signal,std::function<void()> rejected){
  if(alive_||!web||!scope||!scope())return false;
  web_=web;scope_=std::move(scope);lost_=std::move(lost);signal_=std::move(signal);rejected_=std::move(rejected);alive_=true;
  if(!subscribe(0,L"Runtime.executionContextCreated")||!subscribe(1,L"Runtime.executionContextsCleared")||!subscribe(2,L"Runtime.executionContextDestroyed")||!subscribe(3,L"Runtime.consoleAPICalled")){close();return false;}
  auto weak=weak_from_this();auto callback=Callback<ICoreWebView2CallDevToolsProtocolMethodCompletedHandler>([weak](HRESULT hr,LPCWSTR)->HRESULT{
   if(auto self=weak.lock();self&&self->current()){self->runtime_=SUCCEEDED(hr);if(self->runtime_)self->enable_page();}return S_OK;
  });
  runtime_requested_=true;if(FAILED(web_->CallDevToolsProtocolMethod(L"Runtime.enable",L"{}",callback.Get()))){close();return false;}return true;
 }
 std::optional<uint32_t> context()const{return current()&&runtime_&&page_?proof_.context():std::nullopt;}
 ObserveReason reason()const{if(!alive_)return ObserveReason::disabled;if(!runtime_||!page_)return ObserveReason::starting;if(proof_.ambiguous())return ObserveReason::context_ambiguous;return context()?ObserveReason::frame_verified:ObserveReason::context_missing;}
 void tick(uint64_t now){
  if(!current()||!runtime_||!page_||context())return;
  if(pending_frame_&&frame_deadline_&&now>=frame_deadline_){pending_frame_=false;++frame_token_;frame_due_=due_after(now,5000);}
  if(pending_frame_||now<frame_due_)return;
  pending_frame_=true;frame_deadline_=due_after(now,2000);auto token=++frame_token_;auto weak=weak_from_this();
  auto cb=Callback<ICoreWebView2CallDevToolsProtocolMethodCompletedHandler>([weak,token](HRESULT hr,LPCWSTR json)->HRESULT{
   if(auto self=weak.lock();self&&self->current()&&token==self->frame_token_){
    self->pending_frame_=false;self->frame_deadline_=0;self->frame_due_=due_after(GetTickCount64(),5000);
    if(auto o=SUCCEEDED(hr)?object(json):std::nullopt){try{auto prior=self->proof_.context();self->proof_.root(frame(o->GetNamedObject(L"frameTree").GetNamedObject(L"frame"),L"id"));self->changed(prior);}catch(...){}}
   }return S_OK;
  });
  if(FAILED(web_->CallDevToolsProtocolMethod(L"Page.getFrameTree",L"{}",cb.Get()))){pending_frame_=false;frame_deadline_=0;frame_due_=due_after(now,5000);}
 }
 void close(){
  alive_=false;++frame_token_;pending_frame_=false;
  for(unsigned i=0;i<receivers_.size();++i){if(receivers_[i]&&subscribed_[i])receivers_[i]->remove_DevToolsProtocolEventReceived(tokens_[i]);subscribed_[i]=false;receivers_[i].Reset();}
  // Controller-owned Runtime subscription only, with no arbitrary JavaScript.
  if(web_&&runtime_requested_){auto cb=Callback<ICoreWebView2CallDevToolsProtocolMethodCompletedHandler>([](HRESULT,LPCWSTR)->HRESULT{return S_OK;});web_->CallDevToolsProtocolMethod(L"Runtime.disable",L"{}",cb.Get());}
  web_.Reset();proof_.reset();runtime_requested_=runtime_=page_=false;scope_={};lost_={};signal_={};rejected_={};
 }
};
}
