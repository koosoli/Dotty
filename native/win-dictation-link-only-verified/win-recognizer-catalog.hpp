#pragma once
// Read-only bounded local recognizer catalog, compile-only. No recognizer or
// audio input instantiated. Caller already owns MTA and an explicit local setup
// action. Actual same-account reference and trusted local provider identity
// must independently match before manufacturing ApprovedRecognizer.
#include "guarded-recognizer-backend.hpp"
#include <windows.h>
#include <sapi.h>
#include <wrl.h>
#include <cwchar>
namespace dotty_win_dictation {
struct CatalogRow{U16 token,locale,engine_clsid;friend bool operator==(CatalogRow const&,CatalogRow const&)=default;};
using Catalog=std::vector<CatalogRow>;
struct ReferenceRow{U16 token,locale;friend bool operator==(ReferenceRow const&,ReferenceRow const&)=default;};
using ReferenceCatalog=std::vector<ReferenceRow>;
inline bool compare_catalog(Catalog const& native,ReferenceCatalog const& reference){if(native.size()>128||native.size()!=reference.size())return false;for(size_t i=0;i<native.size();++i){auto const& n=native[i];if(n.token!=reference[i].token||n.locale!=reference[i].locale||n.engine_clsid.empty())return false;unsigned matches=0;for(auto const& other:native)if(other.token==n.token)++matches;if(matches!=1)return false;}return true;}
inline std::optional<CatalogRow> select_language(Catalog const& native,uint32_t language,std::span<const uint16_t> preferred={}){if(language>1||native.size()>128||preferred.size()>512)return {};const uint16_t c=language==1?100:101;std::optional<CatalogRow> found;for(auto const& row:native){RecognizerSpec s{row.token,row.locale,true};if(!locale_ok(s)||row.locale[0]!=c||row.engine_clsid.empty())continue;if(!preferred.empty()&&(row.token.size()!=preferred.size()||!std::equal(row.token.begin(),row.token.end(),preferred.begin())))continue;unsigned matches=0;for(auto const& w:native)if(w.token==row.token)++matches;if(matches!=1)return {};if(!found)found=row;}return found;}
inline std::optional<U16> copy_bounded(WCHAR const* p,size_t limit){if(!p)return {};U16 out;for(size_t i=0;i<=limit;++i){auto c=static_cast<uint16_t>(p[i]);if(!c)return out.empty()?std::optional<U16>{}:std::optional<U16>{std::move(out)};if(i==limit||c<32||c==65534||c==65535)return {};if(c>=0xd800&&c<=0xdbff){if(++i>limit||p[i]<0xdc00||p[i]>0xdfff)return {};out.push_back(c);out.push_back(static_cast<uint16_t>(p[i]));}else if(c>=0xdc00&&c<=0xdfff)return {};else out.push_back(c);}return {};}
inline unsigned primary_lcid(WCHAR const* p){if(!p)return 0;unsigned v=0,n=0;for(;*p&&*p!=L';';++p){unsigned d;if(*p>=L'0'&&*p<=L'9')d=*p-L'0';else if(*p>=L'a'&&*p<=L'f')d=*p-L'a'+10;else if(*p>=L'A'&&*p<=L'F')d=*p-L'A'+10;else return 0;if(++n>8)return 0;v=(v<<4)|d;}return v;}
inline std::optional<Catalog> enumerate_sapi_recognizers(){using Microsoft::WRL::ComPtr;ComPtr<ISpObjectTokenCategory> cat;ComPtr<IEnumSpObjectTokens> tokens;if(FAILED(CoCreateInstance(CLSID_SpObjectTokenCategory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(cat.GetAddressOf())))||!cat||FAILED(cat->SetId(SPCAT_RECOGNIZERS,FALSE))||FAILED(cat->EnumTokens(nullptr,nullptr,&tokens))||!tokens)return {};Catalog out;for(unsigned i=0;i<=128;++i){ComPtr<ISpObjectToken> token;ULONG n=0;const HRESULT hr=tokens->Next(1,&token,&n);if(hr==S_FALSE&&n==0&&!token)return out;if(i==128||FAILED(hr)||n!=1||!token)return {};WCHAR *id=nullptr,*lang=nullptr,*cls=nullptr;WCHAR locale_name[LOCALE_NAME_MAX_LENGTH]={0};ComPtr<ISpDataKey> attrs;CLSID clsid{};bool ok=SUCCEEDED(token->GetId(&id))&&id&&SUCCEEDED(token->OpenKey(L"Attributes",&attrs))&&attrs&&SUCCEEDED(attrs->GetStringValue(L"Language",&lang))&&lang&&*lang&&SUCCEEDED(token->GetStringValue(L"CLSID",&cls))&&cls&&SUCCEEDED(CLSIDFromString(cls,&clsid));if(ok){const unsigned lcid=primary_lcid(lang);ok=lcid&&LCIDToLocaleName(lcid,locale_name,LOCALE_NAME_MAX_LENGTH,LOCALE_ALLOW_NEUTRAL_NAMES);}auto a=ok?copy_bounded(id,512):std::optional<U16>{};auto b=ok?copy_bounded(locale_name,64):std::optional<U16>{};auto c=ok?copy_bounded(cls,64):std::optional<U16>{};CoTaskMemFree(id);CoTaskMemFree(lang);CoTaskMemFree(cls);if(!a||!b||!c)return {};out.push_back({std::move(*a),std::move(*b),std::move(*c)});}return {};}
}
