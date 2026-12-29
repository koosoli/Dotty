#pragma once
// Pure native permission/one-use START bridge. No device, OS query, UI or
// actual account. Real adapter maps official OS API statuses; unknown denies.
#include <cstdint>
#include <mutex>
#include <optional>
#include <algorithm>
namespace dotty_win_dictation {
enum class Capability:uint8_t{unknown,not_declared,prompt_required,allowed,denied_user,denied_system};
enum class DeviceAccess:uint8_t{unknown,allowed,denied_user,denied_system};
enum class Os:uint32_t{unknown=0,prompt_required=1,granted=2,denied=3,restricted=4};
inline Os combine(Capability c,DeviceAccess d){if(c==Capability::denied_system||d==DeviceAccess::denied_system)return Os::restricted;if(c==Capability::denied_user||d==DeviceAccess::denied_user)return Os::denied;if(c==Capability::prompt_required)return Os::prompt_required;if(c==Capability::allowed&&d==DeviceAccess::allowed)return Os::granted;return Os::unknown;}
struct Stamp{uint64_t controller{},local_generation{},request{},scope{},settings{},focus{},composer{},composer_revision{},owner{},gesture{};uint32_t language{};friend bool operator==(Stamp const&,Stamp const&)=default;};
inline bool valid(Stamp const& s){constexpr uint64_t max=9007199254740991ULL;return s.controller&&s.local_generation&&s.request&&s.request<=0xffffffffULL&&s.scope&&s.scope<=max&&s.settings&&s.settings<=max&&s.focus&&s.composer&&s.composer_revision&&s.owner&&s.owner<=max&&s.gesture&&s.gesture<=max&&s.language<=1;}
struct Facts{bool exact_local{},visible{},foreground{},not_busy{},not_calling{},not_quitting{},application_consent{},recognizer_vetted{},native_owner{};Os os{Os::unknown};};
inline bool exact(Facts const& f){return f.exact_local&&f.visible&&f.foreground&&f.not_busy&&f.not_calling&&f.not_quitting&&f.application_consent&&f.recognizer_vetted&&f.native_owner;}
class PromptGate{
 std::optional<Stamp> pending_;uint64_t high_{};
public:
 // UI STA only, explicit native confirmation for this exact OS prompt.
 bool request(Stamp const& s,Facts const& f,bool trusted_explicit_os_click){if(!valid(s)||s.gesture<=high_||pending_||!trusted_explicit_os_click||!exact(f)||f.os!=Os::prompt_required)return false;high_=s.gesture;pending_=s;return true;}
 // Completion does not itself permit capture. Caller must freshly CheckAccess
 // and revalidate actual owner/route/focus; second or stale callback ignored.
 bool complete(Stamp const& s){if(!pending_||*pending_!=s)return false;pending_.reset();return true;}
 void cancel(){pending_.reset();}bool pending()const{return pending_.has_value();}
};
class StartLease{
 struct Record{Stamp stamp;uint64_t issued{},deadline{};unsigned remaining{};};
 mutable std::mutex lock_;std::optional<Record> armed_;std::optional<Stamp> active_;uint64_t high_{};
public:
 // Native STA only, called from actual Coordinator START after app consent,
 // fresh OS proof and exact recognizer ownership. No renderer-supplied facts.
 bool arm(Stamp const& s,Facts const& f,uint64_t now,unsigned remaining){std::lock_guard guard(lock_);if(!valid(s)||s.gesture<=high_||armed_||active_||!exact(f)||f.os!=Os::granted||!now||!remaining||remaining>18000||now>UINT64_MAX-500)return false;high_=s.gesture;armed_=Record{s,now,now+std::min<unsigned>(remaining,500),remaining};return true;}
 // Dedicated recognizer actor only. Fresh process OS status immediately before
 // fixed input activation. No subsequent retry or permission from old lease.
 bool consume(uint64_t owner,uint32_t language,uint64_t scope,uint64_t settings,uint64_t now,unsigned remaining,Os fresh_os){std::lock_guard guard(lock_);auto r=armed_;armed_.reset();if(!r||active_||r->stamp.owner!=owner||r->stamp.language!=language||r->stamp.scope!=scope||r->stamp.settings!=settings||fresh_os!=Os::granted||now<r->issued||now>r->deadline||!remaining||remaining>r->remaining)return false;active_=r->stamp;return true;}
 void revoke(uint64_t owner=0){std::lock_guard guard(lock_);if(!owner||(armed_&&armed_->stamp.owner==owner))armed_.reset();if(!owner||(active_&&active_->owner==owner))active_.reset();}
 bool pending()const{std::lock_guard guard(lock_);return armed_.has_value();}
 bool active(uint64_t owner,uint64_t scope,uint64_t settings)const{std::lock_guard guard(lock_);return active_&&active_->owner==owner&&active_->scope==scope&&active_->settings==settings;}
};
}
