// Reusable bounded PDF stream adapter. No printer UI, filesystem or Electron.
// Trusted caller owns hidden print-only controller, current owner/revision
// check, exact bundled print.html and consent/publication. No arbitrary URL/JS.
#pragma once
#include <windows.h>
#include <wrl.h>
#include <WebView2.h>
#include <winrt/base.h>
#include <winrt/Windows.Data.Json.h>
#include <algorithm>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>
namespace dotty_pdf {
using Microsoft::WRL::ComPtr;using Microsoft::WRL::Callback;
using winrt::Windows::Data::Json::JsonValue;
struct ScriptState{bool done=false;HRESULT status=E_PENDING;};
struct PrintState{bool done=false;HRESULT status=E_PENDING;ComPtr<IStream> stream;};
inline bool exact_source(ICoreWebView2* web){
 LPWSTR p=nullptr;if(!web||FAILED(web->get_Source(&p))||!p)return false;bool exact=std::wstring_view(p)==L"about:blank";CoTaskMemFree(p);return exact;
}
inline std::optional<std::vector<uint8_t>> render(
 ICoreWebView2Environment* env,ICoreWebView2* web,std::wstring_view text,
 std::function<bool()> const& owner_current,
 std::function<bool(std::function<bool()>,DWORD)> const& pump_wait){
 const auto current=[&]{return owner_current&&owner_current()&&exact_source(web);};
 if(!env||!web||!pump_wait||text.size()>24000||!current())return {};
 try{
  // Fixed code and JSON-escaped data only; no supplied HTML/JS.
  auto code=L"document.querySelector('main').textContent="+std::wstring(JsonValue::CreateStringValue(text).Stringify())+L";void 0";
  auto script=std::make_shared<ScriptState>();
  auto exec=Callback<ICoreWebView2ExecuteScriptCompletedHandler>([script](HRESULT hr,LPCWSTR)->HRESULT{script->status=hr;script->done=true;return S_OK;});
  if(FAILED(web->ExecuteScript(code.c_str(),exec.Get()))||!pump_wait([&]{return script->done||!current();},20000)||!script->done||FAILED(script->status)||!current())return {};
  ComPtr<ICoreWebView2Environment6> e6;ComPtr<ICoreWebView2PrintSettings> settings;ComPtr<ICoreWebView2_16> w16;
  if(FAILED(env->QueryInterface(IID_PPV_ARGS(&e6)))||FAILED(e6->CreatePrintSettings(&settings))||!settings||FAILED(web->QueryInterface(IID_PPV_ARGS(&w16))))return {};
  const double cm=1.0/2.54;
  // Legacy Chromium A4 pagebox rounding, demonstrated exact fixture geometry.
  if(FAILED(settings->put_PageWidth(595.92/72.0))||FAILED(settings->put_PageHeight(842.88/72.0))||
     FAILED(settings->put_MarginTop(cm))||FAILED(settings->put_MarginBottom(cm))||FAILED(settings->put_MarginLeft(cm))||FAILED(settings->put_MarginRight(cm))||
     FAILED(settings->put_ScaleFactor(1))||FAILED(settings->put_ShouldPrintBackgrounds(FALSE))||FAILED(settings->put_ShouldPrintHeaderAndFooter(FALSE)))return {};
  auto printed=std::make_shared<PrintState>();
  auto cb=Callback<ICoreWebView2PrintToPdfStreamCompletedHandler>([printed](HRESULT hr,IStream* s)->HRESULT{printed->status=hr;if(s)printed->stream=s;printed->done=true;return S_OK;});
  if(!current()||FAILED(w16->PrintToPdfStream(settings.Get(),cb.Get()))||!pump_wait([&]{return printed->done||!current();},20000)||!printed->done||FAILED(printed->status)||!printed->stream||!current())return {};
  // Shared completion state owns late callbacks; stale/timeout produces no bytes.
  auto stream=printed->stream;
  STATSTG stat{};if(FAILED(stream->Stat(&stat,STATFLAG_NONAME))||stat.cbSize.QuadPart<8||stat.cbSize.QuadPart>16*1024*1024)return {};
  LARGE_INTEGER off{};if(FAILED(stream->Seek(off,STREAM_SEEK_SET,nullptr)))return {};
  std::vector<uint8_t> out(size_t(stat.cbSize.QuadPart));size_t cursor=0;
  while(cursor<out.size()){
   if(!current())return {};
   ULONG n=0,request=ULONG(std::min<size_t>(out.size()-cursor,65536));
   if(FAILED(stream->Read(out.data()+cursor,request,&n))||!n||n>request)return {};cursor+=n;
  }
  if(!current()||!std::equal(out.begin(),out.begin()+5,"%PDF-"))return {};
  return out;
 }catch(...){return {};}
}
}
