#pragma once
// Pure projection from independent native-owner receipts. Never sourced from
// renderer preferences, old profile flags or installed-file existence alone.
#include "audio-preference-transaction.hpp"
namespace dotty_audio_preferences {
struct Receipts {
 bool native_owner{},actor_thread{},sink_contract{},user_sample_acceptance{},playback_stop_verified{};
 bool windows_worker{},nano_worker{},nano_pack_exact{},official_route{},official_read_and_stop_verified{};
 bool durable_store_epoch{},durable_revision_exact{},native_controls{},notification_effect{},auto_lifecycle{};
};
struct Projection {Capabilities audio{};bool guided_sample_setup{};};
inline bool exact_catalog(dotty_voice_host::CatalogProof const& c,uint64_t rev,uint64_t now){return rev&&now&&c.revision==rev&&now<c.expires&&c.voices.size()<=128;}
inline Projection project(Receipts const& p,dotty_voice_host::CatalogProof const& catalog,uint64_t revision,uint64_t now){
 Projection a;
 if(!p.native_owner||!p.actor_thread||!revision||!now)return a;
 const bool cat=exact_catalog(catalog,revision,now);a.audio.catalog=cat;
 const bool windows_ready=p.windows_worker&&cat&&!catalog.voices.empty();
 const bool nano_ready=p.nano_worker&&p.nano_pack_exact;
 const bool device_ready=p.sink_contract&&p.user_sample_acceptance&&p.playback_stop_verified;
 // A separate native setup control can explicitly request ONE fixed short
 // sample after owner consent. No generic sample/read/auto capability yet.
 a.guided_sample_setup=p.native_controls&&p.sink_contract&&!device_ready&&(windows_ready||nano_ready);
 a.audio.windows=device_ready&&windows_ready;a.audio.nano=device_ready&&nano_ready;
 a.audio.official=p.native_controls&&p.official_route&&p.official_read_and_stop_verified;
 a.audio.sample=p.native_controls&&(a.audio.windows||a.audio.nano);
 a.audio.read=p.native_controls&&(a.audio.windows||a.audio.nano||a.audio.official);
 a.audio.sound=p.native_controls&&device_ready&&p.notification_effect;
 a.audio.automatic=a.audio.read&&p.auto_lifecycle;
 a.audio.writable=p.native_controls&&p.durable_store_epoch&&p.durable_revision_exact&&(a.audio.read||a.audio.sound);
 return a;
}
struct VoiceChoice {dotty_voice_host::U16 name,locale;bool selectable{};};
inline std::optional<std::vector<VoiceChoice>> choices(dotty_voice_host::CatalogProof const& catalog,uint64_t rev,uint64_t now){
 if(!exact_catalog(catalog,rev,now))return {};
 std::vector<VoiceChoice> ordered;ordered.reserve(catalog.voices.size());
 for(auto const& v:catalog.voices){
  unsigned duplicates=0;for(auto const& w:catalog.voices)if(v.label==w.label)++duplicates;
  const bool valid=!v.label.empty()&&v.label.size()<=160&&dotty_tts::utf16_valid(v.label,false)&&!v.locale.empty()&&v.locale.size()<=64&&dotty_tts::utf16_valid(v.locale,false);
  // Preserve authoritative original order and labels. Ambiguous or oversized
  // labels may be shown read-only, not selected or silently disambiguated.
  ordered.push_back({v.label,v.locale,valid&&duplicates==1});
 }
 return ordered;
}
}
