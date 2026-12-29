#pragma once
#include <cstdint>
#include <optional>
#include <string_view>
namespace dotty_quiet_cold {
// Four independently verified quiet source profiles. No interpolation or alias.
enum class Profile : uint8_t {none,de125,de135,en75,en100};
inline constexpr Profile exact_profile(std::wstring_view language,double size)noexcept{
 if(language==L"de")return size==125?Profile::de125:size==135?Profile::de135:Profile::none;
 if(language==L"en")return size==75?Profile::en75:size==100?Profile::en100:Profile::none;
 return Profile::none;
}
inline constexpr unsigned profile_size(Profile p)noexcept{switch(p){case Profile::de125:return 125;case Profile::de135:return 135;case Profile::en75:return 75;case Profile::en100:return 100;default:return 0;}}
inline constexpr bool profile_german(Profile p)noexcept{return p==Profile::de125||p==Profile::de135;}
inline constexpr unsigned key_flags(Profile p,bool dark)noexcept{return (profile_german(p)?4u:0u)|(dark?2u:0u);}
struct Facts {
 bool enabled{},sourceVerified{},coldNoController{},disconnected{},settledPose0{},noTransient{},noDraftOrFiles{},noOperationOrReview{},noOfficialOrAuth{},noOwnerTransition{},pixel{},sourceName{},bunny{},lilac{},controlsExact{},greetingOn{},animationsOn{},hideTools{},systemBubble{},reducedMotionExact{};
 Profile profile=Profile::none;unsigned dpi{};bool systemDark{};
};
struct Key {Profile profile=Profile::none;unsigned dpi{};bool dark{};friend bool operator==(Key const&,Key const&)=default;};
inline std::optional<Key> admit(Facts const& f)noexcept{
 if(!f.enabled||!f.sourceVerified||!f.coldNoController||!f.disconnected||!f.settledPose0||!f.noTransient||!f.noDraftOrFiles||!f.noOperationOrReview||!f.noOfficialOrAuth||!f.noOwnerTransition||!f.pixel||!f.sourceName||!f.bunny||!f.lilac||!f.controlsExact||!f.greetingOn||!f.animationsOn||!f.hideTools||!f.systemBubble||!f.reducedMotionExact||!profile_size(f.profile)||(f.dpi!=96&&f.dpi!=144))return{};
 return Key{f.profile,f.dpi,f.systemDark};
}
// Retained visual-only comparison, never a new native admission. The captured
// lease owner/session/generation/settings/visual epoch is separately verified.
struct RetainedFacts{bool activeLease{},pendingOwner{},visualOnly{},noLocalAuthority{},expectedPanel{},noConflictingTransition{};};
inline std::optional<Key> admit_retained(Facts f,RetainedFacts const& r)noexcept{
 if(!r.activeLease||!r.pendingOwner||!r.visualOnly||!r.noLocalAuthority||!r.expectedPanel||!r.noConflictingTransition)return {};
 f.coldNoController=true;f.noOwnerTransition=true;return admit(f);
}
}