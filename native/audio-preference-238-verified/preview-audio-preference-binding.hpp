#pragma once
// Preview-host STA audio preference boundary. This owner is optional and may
// only be constructed with actual verified protected Store and accepted audio
// backend, or injected fake fixture. No device creation nor storage path here.
#include "preview-audio-binding.hpp"
#include "audio-enable-ledger.hpp"
#include "audio-control-gesture.hpp"
#include "audio-capability-projection.hpp"
namespace dotty_preview_audio {
namespace preference=dotty_audio_preferences;
class PreferenceBinding {
 Binding& audio_;preference::Gate gate_;preference::EnableLedger ledger_;preference::AudioControlGate controls_;
 preference::Projection projected_{};dotty_voice_host::CatalogProof catalog_{};
 static bool matches(preference::ControlLease const& l,preference::AudioControl kind,preference::ControlScope const& scope){return l.kind==kind&&l.serial&&l.stamp.scope==scope;}
public:
 PreferenceBinding(Binding& audio,preference::Store& storage):audio_(audio),gate_(storage,[this]{audio_.invalidate();},[this](auto const& p){return audio_.configure(p);}){}
 PreferenceBinding(PreferenceBinding const&)=delete;PreferenceBinding& operator=(PreferenceBinding const&)=delete;
 // Exact application-owned receipts only. Initial guided sample acceptance is
 // separate from this durable preference gate; no capability is fabricated.
 bool initialize(Preferences defaults,preference::Receipts const& receipts,dotty_voice_host::CatalogProof catalog,uint64_t now){catalog_=std::move(catalog);projected_=preference::project(receipts,catalog_,defaults.revision,now);if(!gate_.initialize(std::move(defaults),projected_.audio))return false;auto accepted=gate_.current();if(!accepted)return false;projected_=preference::project(receipts,catalog_,accepted->revision,now);return gate_.capabilities_current(projected_.audio);}
 bool refresh(preference::Receipts const& receipts,dotty_voice_host::CatalogProof catalog,uint64_t now){auto p=gate_.current();if(!p){projected_={};return false;}catalog_=std::move(catalog);projected_=preference::project(receipts,catalog_,p->revision,now);if(!gate_.capabilities_current(projected_.audio)){clear();return false;}return true;}
 preference::Projection capabilities()const{return gate_.blocked()||!gate_.effect_ready()?preference::Projection{}:projected_;}
 std::optional<Preferences> current()const{return gate_.current();}
 auto voice_choices(uint64_t now)const{auto p=current();return p?preference::choices(catalog_,p->revision,now):std::optional<std::vector<preference::VoiceChoice>>{};}
 void clear(){ledger_.clear();controls_.clear();}
 bool pointer_down(preference::AudioControlStamp const& stamp,std::span<const preference::AudioControlRegion> plan,preference::ControlPoint point,bool native_hardware,uint64_t now){return controls_.pointer_down(stamp,plan,point,native_hardware,now);}
 bool pointer_up(preference::AudioControlStamp const& stamp,std::span<const preference::AudioControlRegion> plan,preference::ControlPoint point,bool native_hardware,uint64_t now,uint64_t shared_serial){return controls_.pointer_up(stamp,plan,point,native_hardware,now,shared_serial);}
 // Called only for a trusted exact native local control. The value comes from
 // the host-owned reviewed form state, not renderer bool alone.
 bool mark_enable(preference::AudioControlStamp const& stamp,preference::AudioControl kind,preference::ControlPoint point,bool actual_checked,uint64_t now){if(!stamp.settings||!preference::eligible(stamp.scope))return false;auto l=controls_.take(stamp,kind,point,now);if(!l)return false;preference::Enable bit{};switch(kind){case preference::AudioControl::normal_toggle:bit=preference::normal_sound;break;case preference::AudioControl::clippy_toggle:bit=preference::clippy_sound;break;case preference::AudioControl::auto_toggle:bit=preference::auto_read;break;default:return false;}return ledger_.record(stamp.scope,bit,actual_checked,l->serial,now);}
 // The ordinary cosmetic Save remains independent. This function is called
 // only after explicit native settings Save lease and reviewed typed DPS1
 // audio candidate, using same shared monotone native hardware serial.
 preference::Result save(preference::ControlScope const& scope,uint64_t native_save_serial,dotty_voice_host::Bytes reviewed_frame,uint64_t now,std::function<preference::ControlScope()> actual){auto p=audio_settings(reviewed_frame,scope.global_revision);if(!p){clear();return preference::Result::denied;}auto i=ledger_.consume_save(scope,native_save_serial,preference::enabled(*p),now);if(!i)return preference::Result::denied;return gate_.apply(*i,std::move(*p),projected_.audio,catalog_,now,std::move(actual));}
 // Reply/peek auto toggle is separate native control, not a generic form Save.
 // Desired value derived from trusted durable current record; no arbitrary
 // renderer settings can be smuggled with the action.
 preference::Result bubble_auto(preference::AudioControlStamp const& stamp,preference::ControlPoint point,uint64_t now,std::function<preference::ControlScope()> actual){auto l=controls_.take(stamp,preference::AudioControl::auto_toggle,point,now);if(!l||!matches(*l,preference::AudioControl::auto_toggle,stamp.scope)||stamp.settings||!stamp.scope.reply_surface)return preference::Result::denied;auto p=current();if(!p)return preference::Result::unavailable;p->revision=p->voice.revision=stamp.scope.global_revision;p->voice.automatic=!p->voice.automatic;preference::Intent i{stamp.scope,l->serial,p->voice.automatic?preference::auto_read:0u,preference::Surface::bubble_auto};return gate_.apply(i,std::move(*p),projected_.audio,catalog_,now,std::move(actual));}
};
}
