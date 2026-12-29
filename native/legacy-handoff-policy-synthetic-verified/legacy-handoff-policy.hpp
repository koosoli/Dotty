#pragma once
// Pure policy only. No process, path, profile, account, IPC, browser, or launch API.
// A future trusted local coordinator supplies these facts from actual owner state,
// verified fixed package identity and a mutually exclusive shared owner lease.
// Never accept this structure from a renderer, request body, argv or remote source.
#include <array>
#include <cstdint>
#include <limits>

namespace dotty_legacy_handoff {
using U64=std::uint64_t;
struct Scope {
  U64 owner{},generation{},epoch{},nativeProcessBirth{},packageSeal{},sharedLease{};
  friend bool operator==(Scope const&,Scope const&)=default;
  bool valid()const noexcept{return owner&&generation&&epoch&&nativeProcessBirth&&packageSeal&&sharedLease;}
};
using Nonce=std::array<U64,2>;
struct Capability {
  // All false in shipped/default builds; the unmodified old app has no shared
  // owner gate. Do not advertise a one-click launcher until independently proven.
  bool launcherReviewed{},fixedPackageVerified{},sharedOwnerGateVerified{};
  bool enabled()const noexcept{return launcherReviewed&&fixedPackageVerified&&sharedOwnerGateVerified;}
};
struct Facts {
  Scope scope{};
  Capability capability{};
  bool ownerFactsKnown{},sameUser{},leaseHeldExclusive{},packageStillExact{};
  bool nativeOwnerCurrent{},legacyAbsent{},protectedWorkClear{};
  bool explicitUserGesture{}; // actual local trusted owner gesture, never synthetic in production
};
enum class Stage:std::uint8_t {idle,armed,quitRequested,awaitingExit,consumed,canceled};
enum class Decision:std::uint8_t {deny,askGracefulQuit,wait,launchFixedLegacyOnce};
enum class ProcessExit:std::uint8_t {unknown,alive,signaledExact};
struct ExitFacts {
  Scope scope{};
  Capability capability{};
  bool ownerFactsKnown{},sameUser{},leaseHeldExclusive{},packageStillExact{};
  bool legacyAbsent{},otherNativeAbsent{};
  ProcessExit exactNative=ProcessExit::unknown;
};
class Gate {
  Stage state_=Stage::idle; Scope scope_{};Nonce nonce_{};U64 deadline_{};
  static bool fresh(U64 now,U64 deadline)noexcept{return now&&deadline&&now<deadline;}
  static bool nonce_valid(Nonce n)noexcept{return n[0]||n[1];}
  static U64 after(U64 now,U64 ms)noexcept{return now&&now<=std::numeric_limits<U64>::max()-ms?now+ms:0;}
  static bool current(Facts const& f)noexcept{
    return f.scope.valid()&&f.capability.enabled()&&f.ownerFactsKnown&&f.sameUser&&f.leaseHeldExclusive&&f.packageStillExact&&
      f.nativeOwnerCurrent&&f.legacyAbsent&&f.protectedWorkClear;
  }
  bool matching(Facts const& f,Nonce n,U64 now)const noexcept{
    return current(f)&&scope_==f.scope&&nonce_==n&&fresh(now,deadline_);
  }
  Decision cancel()noexcept{state_=Stage::canceled;nonce_={};deadline_=0;return Decision::deny;}
public:
  Gate()=default;
  Gate(Gate const&)=delete;Gate& operator=(Gate const&)=delete;
  Gate(Gate&&)=delete;Gate& operator=(Gate&&)=delete;
  static constexpr U64 decisionMs=15'000,exitMs=30'000;
  Stage state()const noexcept{return state_;}
  bool arm(Facts const& f,Nonce n,U64 now)noexcept{
    if(state_!=Stage::idle||!current(f)||!f.explicitUserGesture||!nonce_valid(n))return false;
    auto deadline=after(now,decisionMs);if(!deadline)return false;
    scope_=f.scope;nonce_=n;deadline_=deadline;state_=Stage::armed;return true;
  }
  Decision request_quit(Facts const& f,Nonce n,U64 now)noexcept{
    if(state_!=Stage::armed)return Decision::deny;
    if(!matching(f,n,now))return cancel();
    // This decision only asks the pre-existing native graceful Quit path.
    state_=Stage::quitRequested;return Decision::askGracefulQuit;
  }
  Decision graceful_result(Facts const& f,Nonce n,U64 now,bool accepted)noexcept{
    if(state_!=Stage::quitRequested)return Decision::deny;
    if(!accepted||!matching(f,n,now))return cancel();
    auto deadline=after(now,exitMs);if(!deadline)return cancel();
    // Trusted launch coordinator has the exact already-open native process
    // handle, not a PID/name from a caller. No claim that it has exited yet.
    deadline_=deadline;state_=Stage::awaitingExit;return Decision::wait;
  }
  Decision poll(ExitFacts const& f,Nonce n,U64 now)noexcept{
    if(state_!=Stage::awaitingExit)return Decision::deny;
    if(!fresh(now,deadline_)||nonce_!=n||scope_!=f.scope||!f.capability.enabled()||!f.ownerFactsKnown||!f.sameUser||
       !f.leaseHeldExclusive||!f.packageStillExact||!f.legacyAbsent||!f.otherNativeAbsent)return cancel();
    if(f.exactNative==ProcessExit::alive)return Decision::wait;
    if(f.exactNative!=ProcessExit::signaledExact)return cancel();
    // Consume BEFORE returning the sole fixed launch decision. Caller may not
    // retry on launch failure, and must preserve lease until exact legacy exit.
    state_=Stage::consumed;nonce_={};deadline_=0;return Decision::launchFixedLegacyOnce;
  }
  void abort()noexcept{if(state_==Stage::armed||state_==Stage::quitRequested||state_==Stage::awaitingExit)cancel();}
  // No reset, auto-run, auto-return or generic launch decision. A new actual
  // user gesture in a newly verified coordinator is required for another gate.
};
}