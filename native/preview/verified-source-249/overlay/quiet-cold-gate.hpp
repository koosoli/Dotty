#pragma once
#include <cstdint>
#include <optional>
#include <string_view>
namespace dotty_quiet_cold {
// No rendering or authority. Exact independently captured DE135 quiet source only.
struct Facts {
 bool enabled{},sourceVerified{},coldNoController{},disconnected{},settledPose0{},noTransient{},noDraftOrFiles{},noOperationOrReview{},noOfficialOrAuth{},noOwnerTransition{},pixel{},sourceName{},localeDe{},bunny{},lilac{},size135{},controlsExact{},greetingOn{},animationsOn{},hideTools{},systemBubble{},reducedMotionExact{};
 unsigned dpi{};bool systemDark{};
};
struct Key {unsigned dpi{};bool dark{};friend bool operator==(Key const&,Key const&)=default;};
inline std::optional<Key> admit(Facts const& f)noexcept{
 if(!f.enabled||!f.sourceVerified||!f.coldNoController||!f.disconnected||!f.settledPose0||!f.noTransient||!f.noDraftOrFiles||!f.noOperationOrReview||!f.noOfficialOrAuth||!f.noOwnerTransition||!f.pixel||!f.sourceName||!f.localeDe||!f.bunny||!f.lilac||!f.size135||!f.controlsExact||!f.greetingOn||!f.animationsOn||!f.hideTools||!f.systemBubble||!f.reducedMotionExact||(f.dpi!=96&&f.dpi!=144))return{};
 return Key{f.dpi,f.systemDark};
}
// Retained visual-only comparison, never a new native admission. The captured
// lease owner/session/generation/settings/visual epoch is separately verified
// by lazy-native-owner::Lease::current before releasing or keeping authority.
struct RetainedFacts{bool activeLease{},pendingOwner{},visualOnly{},noLocalAuthority{},expectedPanel{},noConflictingTransition{};};
inline std::optional<Key> admit_retained(Facts f,RetainedFacts const& r)noexcept{
 if(!r.activeLease||!r.pendingOwner||!r.visualOnly||!r.noLocalAuthority||!r.expectedPanel||!r.noConflictingTransition)return {};
 // Only the two intentionally changing facts of the in-progress local handoff.
 // Exact source config, quiet remote facts and all protected blockers still apply.
 f.coldNoController=true;f.noOwnerTransition=true;return admit(f);
}
}