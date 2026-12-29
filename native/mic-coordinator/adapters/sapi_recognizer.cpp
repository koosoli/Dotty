#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <sapi.h>

#include <wrl.h>
#include <string>
#include <string_view>
#include <cwchar>
#include "recognizer_adapter.h"
#include "transcript_policy.h"
using Microsoft::WRL::ComPtr;
/* COMPILE-ONLY experimental SAPI in-process recognizer. Never linked into
 * synthetic tests, never initialize recognizer/mic in tests. Production
 * disabled until exact trusted local recognizer and physical stop validation. */
namespace {
struct State {
 uint64_t owner=0;DWORD thread=0;bool com=false,prepared=false,input_touched=false,started=false,heard=false,result_sent=false,quarantine=false;
 ULONGLONG start=0,deadline=0;
 ComPtr<ISpObjectToken> recognizer_token,input_token;
 ComPtr<ISpRecognizer> recognizer;
 ComPtr<ISpRecoContext> context;
 ComPtr<ISpRecoGrammar> grammar;
} state;
bool match(uint64_t owner){return owner&&state.owner==owner&&state.thread==GetCurrentThreadId();}
bool safe_utf16(const uint16_t* p,size_t units,size_t limit){
 if(!p||!units||units>limit)return false;
 for(size_t i=0;i<units;i++){
  unsigned c=p[i];if(c==0||c<32||c==0xfffe||c==0xffff)return false;
  if(c>=0xd800&&c<=0xdbff){if(++i>=units||p[i]<0xdc00||p[i]>0xdfff)return false;}
  else if(c>=0xdc00&&c<=0xdfff)return false;
 }
 return true;
}
unsigned hex_lcid(const WCHAR* p){
 unsigned v=0,n=0;for(;*p&&*p!=L';';++p){unsigned d;
  if(*p>=L'0'&&*p<=L'9')d=*p-L'0';else if(*p>=L'a'&&*p<=L'f')d=*p-L'a'+10;else if(*p>=L'A'&&*p<=L'F')d=*p-L'A'+10;else return 0;
  if(++n>8)return 0;v=(v<<4)|d;
 }return v;
}
ComPtr<ISpObjectToken> find_recognizer(std::wstring_view id,std::wstring_view locale){
 ComPtr<ISpObjectTokenCategory> cat;ComPtr<IEnumSpObjectTokens> tokens;ComPtr<ISpObjectToken> found;
 if(FAILED(CoCreateInstance(CLSID_SpObjectTokenCategory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(cat.GetAddressOf())))||!cat||
    FAILED(cat->SetId(SPCAT_RECOGNIZERS,FALSE))||FAILED(cat->EnumTokens(nullptr,nullptr,&tokens))||!tokens)return {};
 bool complete=false;
 for(unsigned i=0;i<=128;i++){
  ComPtr<ISpObjectToken> token;ULONG n=0;HRESULT hr=tokens->Next(1,&token,&n);
  if(hr==S_FALSE&&n==0&&!token){complete=true;break;}
  if(i==128||FAILED(hr)||n!=1||!token)break;
  WCHAR *actual=nullptr,*lang=nullptr;WCHAR locale_name[LOCALE_NAME_MAX_LENGTH]={0};ComPtr<ISpDataKey> attrs;
  bool ok=SUCCEEDED(token->GetId(&actual))&&actual&&SUCCEEDED(token->OpenKey(L"Attributes",&attrs))&&attrs&&
          SUCCEEDED(attrs->GetStringValue(L"Language",&lang))&&lang&&*lang;
  if(ok){unsigned lcid=hex_lcid(lang);ok=lcid&&LCIDToLocaleName(lcid,locale_name,LOCALE_NAME_MAX_LENGTH,LOCALE_ALLOW_NEUTRAL_NAMES);}
  if(ok&&id==actual&&locale==locale_name){if(found)ok=false;else found=token;}
  CoTaskMemFree(actual);CoTaskMemFree(lang);if(!ok)break;
 }
 return complete?found:ComPtr<ISpObjectToken>{};
}
bool matches_token(std::wstring_view id){
 ComPtr<ISpObjectToken> actual;WCHAR *p=nullptr;
 bool ok=SUCCEEDED(state.recognizer->GetRecognizer(&actual))&&actual&&SUCCEEDED(actual->GetId(&p))&&p&&id==p;
 CoTaskMemFree(p);return ok;
}
bool default_input_token(ComPtr<ISpObjectToken>& out){
 ComPtr<ISpObjectTokenCategory> cat;WCHAR* id=nullptr;
 bool ok=SUCCEEDED(CoCreateInstance(CLSID_SpObjectTokenCategory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(cat.GetAddressOf())))&&cat&&
  SUCCEEDED(cat->SetId(SPCAT_AUDIOIN,FALSE))&&SUCCEEDED(cat->GetDefaultTokenId(&id))&&id&&
  SUCCEEDED(CoCreateInstance(CLSID_SpObjectToken,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(out.GetAddressOf())))&&out&&
  SUCCEEDED(out->SetId(nullptr,id,FALSE));
 CoTaskMemFree(id);return ok;
}
void release_event(SPEVENT& ev){
 if(ev.lParam){
  if(ev.elParamType==SPET_LPARAM_IS_POINTER||ev.elParamType==SPET_LPARAM_IS_STRING)CoTaskMemFree(reinterpret_cast<void*>(ev.lParam));
  else if(ev.elParamType==SPET_LPARAM_IS_TOKEN||ev.elParamType==SPET_LPARAM_IS_OBJECT)reinterpret_cast<IUnknown*>(ev.lParam)->Release();
 }
 ev=SPEVENT{};
}
void release_all(){
 // Last references released on exact owner thread. No SetInput(NULL): SAPI
 // documents that NULL can reopen default input, not disconnect it.
 state.grammar.Reset();state.context.Reset();state.recognizer.Reset();
 state.input_token.Reset();state.recognizer_token.Reset();
 if(state.com)CoUninitialize();state=State{};
}
int close_exact(int status){
 if(state.input_touched){
  // InProc ONLY: never stop shared recognizer or other apps. Purge buffered
  // recognition data and disable dictation; retain owner on ANY failure.
  if(!state.recognizer||FAILED(state.recognizer->SetRecoState(SPRST_INACTIVE_WITH_PURGE))){
   state.quarantine=true;return DOTTY_REC_QUARANTINE;
  }
  if(state.grammar&&FAILED(state.grammar->SetDictationState(SPRS_INACTIVE))){
   state.quarantine=true;return DOTTY_REC_QUARANTINE;
  }
  state.started=false;
 }
 release_all();return status;
}
}
extern "C" uint64_t dotty_rec_owned(void){return state.owner;}
extern "C" int dotty_rec_prepare(uint64_t owner,unsigned arm_proof,unsigned vetted_local,const uint16_t* token_id,size_t token_units,const uint16_t* locale,size_t locale_units){
 // Exact host-vetted token ID from same-account installed recognizer list;
 // never activate caller-provided arbitrary registry path. No default fallback.
 if(!owner||state.owner||arm_proof!=1||vetted_local!=1||!safe_utf16(token_id,token_units,512)||!safe_utf16(locale,locale_units,64))return DOTTY_REC_ERROR;
 std::wstring id,lang;id.reserve(token_units);lang.reserve(locale_units);for(size_t i=0;i<token_units;i++)id.push_back((wchar_t)token_id[i]);for(size_t i=0;i<locale_units;i++)lang.push_back((wchar_t)locale[i]);
 for(wchar_t c:lang)if(!((c>=L'a'&&c<=L'z')||(c>=L'A'&&c<=L'Z')||(c>=L'0'&&c<=L'9')||c==L'-'))return DOTTY_REC_ERROR;
 // Existing dictation selects selected language, no silent other language fallback.
 if(lang.size()<2||(lang.substr(0,2)!=L"de"&&lang.substr(0,2)!=L"en"))return DOTTY_REC_ERROR;
 state.owner=owner;state.thread=GetCurrentThreadId();
 HRESULT hr=CoInitializeEx(nullptr,COINIT_MULTITHREADED);if(FAILED(hr))goto fail;state.com=true;
 state.recognizer_token=find_recognizer(id,lang);if(!state.recognizer_token)goto fail;
 hr=CoCreateInstance(CLSID_SpInprocRecognizer,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(state.recognizer.GetAddressOf()));
 if(FAILED(hr)||!state.recognizer||FAILED(state.recognizer->SetRecoState(SPRST_INACTIVE_WITH_PURGE))||
    FAILED(state.recognizer->SetRecognizer(state.recognizer_token.Get()))||!matches_token(id)||FAILED(state.recognizer->SetRecoState(SPRST_INACTIVE_WITH_PURGE))||
    FAILED(state.recognizer->CreateRecoContext(&state.context))||!state.context)goto fail;
 // Prepare grammar ONLY. Explicitly disable retaining audio in recognition
 // results. Do not select, instantiate or attach an input device here.
 if(FAILED(state.context->SetAudioOptions(SPAO_NONE,nullptr,nullptr))||
    FAILED(state.context->SetNotifyWin32Event())||
    FAILED(state.context->SetInterest(SPFEI(SPEI_RECOGNITION)|SPFEI(SPEI_FALSE_RECOGNITION)|SPFEI(SPEI_SOUND_START)|SPFEI(SPEI_END_SR_STREAM),
                                     SPFEI(SPEI_RECOGNITION)|SPFEI(SPEI_FALSE_RECOGNITION)|SPFEI(SPEI_SOUND_START)|SPFEI(SPEI_END_SR_STREAM)))||
    FAILED(state.context->CreateGrammar(1,&state.grammar))||!state.grammar||
    FAILED(state.grammar->LoadDictation(nullptr,SPLO_STATIC))||
    FAILED(state.grammar->SetDictationState(SPRS_INACTIVE)))goto fail;
 state.prepared=true;return DOTTY_REC_ARMED;
fail:
 release_all();return DOTTY_REC_ERROR;
}
extern "C" int dotty_rec_start(uint64_t owner,unsigned start_proof,unsigned os_granted,unsigned remaining_ms){
 if(!match(owner)||!state.prepared||state.input_touched||state.quarantine||start_proof!=1||os_granted!=1||
    remaining_ms<1||remaining_ms>18000)return DOTTY_REC_ERROR;
 // Only after trusted gate START with actual OS granted, choose current default
 // input token; no prompt, input volume/format settings change, shared reco or recorder.
 if(!default_input_token(state.input_token))return DOTTY_REC_ERROR;
 state.input_touched=true;
 if(FAILED(state.recognizer->SetInput(state.input_token.Get(),FALSE))||
    FAILED(state.recognizer->SetRecoState(SPRST_ACTIVE))||
    FAILED(state.grammar->SetDictationState(SPRS_ACTIVE)))return close_exact(DOTTY_REC_ERROR);
 state.started=true;state.start=GetTickCount64();state.deadline=state.start+remaining_ms;return DOTTY_REC_LISTENING;
}
extern "C" int dotty_rec_poll(uint64_t owner,uint16_t*out,size_t cap){
 if(!match(owner)||!state.started||state.quarantine||!out||cap!=DOTTY_REC_MAX_TEXT)return DOTTY_REC_ERROR;
 if(state.result_sent)return DOTTY_REC_PENDING;
 const ULONGLONG now=GetTickCount64();if(now>=state.deadline)return DOTTY_REC_TIMEOUT;
 for(unsigned i=0;i<64;i++){
  SPEVENT event{};ULONG fetched=0;HRESULT hr=state.context->GetEvents(1,&event,&fetched);
  if(FAILED(hr))return DOTTY_REC_ERROR;
  if(!fetched)break;
  int answer=DOTTY_REC_PENDING;
  if(event.eEventId==SPEI_SOUND_START)state.heard=true;
  else if(event.eEventId==SPEI_FALSE_RECOGNITION||event.eEventId==SPEI_END_SR_STREAM)answer=DOTTY_REC_SILENCE;
  else if(event.eEventId==SPEI_RECOGNITION){
   WCHAR* raw=nullptr;ComPtr<ISpRecoResult> result;
   if(event.elParamType!=SPET_LPARAM_IS_OBJECT||!event.lParam||
      FAILED(reinterpret_cast<IUnknown*>(event.lParam)->QueryInterface(IID_PPV_ARGS(result.GetAddressOf())))||!result||
      FAILED(result->GetText(static_cast<ULONG>(SP_GETWHOLEPHRASE),static_cast<ULONG>(SP_GETWHOLEPHRASE),TRUE,&raw,nullptr))||!raw)answer=DOTTY_REC_ERROR;
   else{
    // Bounded raw scan; preserve reference trim and strict UTF16. Never log.
    constexpr size_t raw_cap=DOTTY_REC_MAX_RAW;
    size_t n=wcsnlen_s(raw,raw_cap+1);
    uint16_t bounded[DOTTY_REC_MAX_RAW]={0};size_t begin=0,units=0;
    if(n<=raw_cap){for(size_t k=0;k<n;k++)bounded[k]=(uint16_t)raw[k];units=dotty_transcript_range(bounded,n,&begin);}
    if(units){memcpy(out,bounded+begin,units*sizeof(uint16_t));state.result_sent=true;answer=(int)units;}
    else answer=DOTTY_REC_SILENCE;
    SecureZeroMemory(bounded,sizeof(bounded));
    SecureZeroMemory(raw,(n>raw_cap?raw_cap+1:n+1)*sizeof(WCHAR));
   }
   CoTaskMemFree(raw);
  }
  release_event(event);
  if(answer!=DOTTY_REC_PENDING)return answer;
 }
 if(!state.heard&&now-state.start>=6000)return DOTTY_REC_SILENCE;
 return DOTTY_REC_PENDING;
}
extern "C" int dotty_rec_close(uint64_t owner){if(!match(owner))return DOTTY_REC_ERROR;return close_exact(DOTTY_REC_CLOSED);}
