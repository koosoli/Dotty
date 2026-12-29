#pragma once
// Source-only native voice selection/provider identity seam. No actual provider
// enumeration, registry read, file opening, network or audio. A catalog of display
// labels is NOT proof an engine is offline or can render safely.
#include "tts-session.hpp"
#include <functional>
namespace dotty_voice_identity {
using namespace dotty_voice_host;
struct Fingerprint {
 std::array<uint8_t,32> token{},clsid{},module{},reviewed_package{};
 friend bool operator==(Fingerprint const&,Fingerprint const&)=default;
};
inline bool nonzero(std::array<uint8_t,32> const& a){return std::any_of(a.begin(),a.end(),[](uint8_t b){return b!=0;});}
inline bool valid(Fingerprint const& a){return nonzero(a.token)&&nonzero(a.clsid)&&nonzero(a.module)&&nonzero(a.reviewed_package);}
// All values supplied by the actual private adapter only. Package review is
// independent of signer/hash and must attest local/offline implementation.
struct Evidence {Voice voice;Fingerprint identity;bool unique_binding{},local_reviewed{},same_account{},same_architecture{},held_current_identity{};};
struct VerifiedCatalog {CatalogProof raw;std::vector<Evidence> evidence;uint64_t revision{},expires{};};
struct Selection {Voice voice;Fingerprint identity;uint64_t revision{},expires{};bool explicit_choice{},english_fallback{};};
inline bool current(VerifiedCatalog const& c,uint64_t revision,uint64_t now){return revision&&now&&c.revision==revision&&c.raw.revision==revision&&now<c.expires&&now<c.raw.expires&&c.evidence.size()==c.raw.voices.size()&&c.evidence.size()<=128;}
inline bool admissible_at(VerifiedCatalog const& c,size_t i){if(i>=c.evidence.size()||i>=c.raw.voices.size())return false;auto const& row=c.evidence[i];auto const& v=row.voice;if(v!=c.raw.voices[i]||v.label.empty()||v.label.size()>160||v.locale.empty()||v.locale.size()>64||!dotty_tts::utf16_valid(v.label,false)||!dotty_tts::utf16_valid(v.locale,false)||!valid(row.identity)||!row.unique_binding||!row.local_reviewed||!row.same_account||!row.same_architecture||!row.held_current_identity)return false;
 size_t label_count=0;for(auto const& other:c.raw.voices)if(other.label==v.label)++label_count;if(label_count!=1)return false;
 size_t token_count=0;for(auto const& other:c.evidence)if(other.identity.token==row.identity.token)++token_count;return token_count==1;}
inline std::optional<CatalogProof> eligible_catalog(VerifiedCatalog const& c,uint64_t revision,uint64_t now){if(!current(c,revision,now))return {};for(size_t i=0;i<c.evidence.size();++i)if(c.evidence[i].voice!=c.raw.voices[i])return {};CatalogProof result{{},revision,std::min(c.expires,c.raw.expires)};for(size_t i=0;i<c.evidence.size();++i)if(admissible_at(c,i))result.voices.push_back(c.evidence[i].voice);return result;}
inline bool locale_en(U16 const& l){return l.size()>=2&&(l.size()==2||l[2]==45)&&(l[0]==101||l[0]==69)&&(l[1]==110||l[1]==78);}
inline std::optional<Selection> choose(VoiceSettings settings,VerifiedCatalog const& c,uint64_t now){if(settings.engine!=0&&settings.engine!=2)return {};auto eligible=eligible_catalog(c,settings.revision,now);if(!eligible||eligible->voices.empty())return {};const bool explicit_choice=!settings.preferred.empty();if(explicit_choice&&std::none_of(eligible->voices.begin(),eligible->voices.end(),[&](auto const& v){return v.label==settings.preferred;}))return {};auto chosen=select(settings,*eligible,now);if(!chosen)return {};for(size_t i=0;i<c.evidence.size();++i)if(c.evidence[i].voice==*chosen&&admissible_at(c,i))return Selection{*chosen,c.evidence[i].identity,settings.revision,eligible->expires,explicit_choice,!explicit_choice&&settings.language==1&&locale_en(chosen->locale)};return {};}
// Worker receives an exact owner-owned selection, revalidates the same approved
// COM token/CLSID/server/module/package before processing ANY text. Catalog
// expiry/changed binding is stop, not replay/fallback. Callback does not open
// engine/audio; actual worker still requires trusted job admission.
inline bool claim(Selection const& chosen,Voice const& requested,uint64_t revision,uint64_t now,std::function<bool(Selection const&)> revalidate){if(!revision||revision!=chosen.revision||!now||now>=chosen.expires||requested!=chosen.voice||!valid(chosen.identity)||!revalidate)return false;try{return revalidate(chosen);}catch(...){return false;}}
}
