#pragma once
#include <cstdint>
#include <optional>
namespace dotty_preview::connected_idle::owner239 {
// Model for actual owner transition only after exact current visual receipt,
// source timing transfer, and production gate approval. No renderer privilege.
// This helper cannot show/hide HWNDs or initiate any service operation.
inline constexpr bool productionEnabled=false;
struct Scope {
 uint64_t session{},localGeneration{},layout{},stateRevision{},remoteGeneration{},sourceOwnerEpoch{};
 unsigned dpi{};
 bool operator==(const Scope&)const=default;
 explicit operator bool()const{return session&&localGeneration&&layout&&stateRevision&&remoteGeneration&&sourceOwnerEpoch&&(dpi==96||dpi==144);}
};
struct Facts {
 bool sourceExact{},phaseExact{},assetsPreloaded{},eligibleState{},noPending{},noDraft{},noAttachments{},noReview{},noFocus{},noHover{},noModal{},noUnsaved{};
 bool localVisible{},nativeVisible{},notFixture{},localSourceProven{},noPrivateWork{};
 bool clean()const{return sourceExact&&phaseExact&&assetsPreloaded&&eligibleState&&noPending&&noDraft&&noAttachments&&noReview&&noFocus&&noHover&&noModal&&noUnsaved&&notFixture&&localSourceProven&&noPrivateWork;}
};
enum class Stage {local,prepared,concealed,native,restoring};
struct Retirement {
 Scope scope{};
 // Source probe returns booleans only from current exact app-owned local DOM.
 // Asynchronous chat draft-status alone is not a retirement proof.
 bool exactSourceProbe{},allTextEmpty{},noDraftPending{},noLiveSourceCallbacks{},noOpenEditablePanel{},neverVisitedBrainSettingsCoding{},noPrivateServiceWork{},noLocalAudio{},noDeferredReply{};
 bool clear()const{return exactSourceProbe&&allTextEmpty&&noDraftPending&&noLiveSourceCallbacks&&noOpenEditablePanel&&neverVisitedBrainSettingsCoding&&noPrivateServiceWork&&noLocalAudio&&noDeferredReply;}
};
class Lease {
 Stage stage_=Stage::local;std::optional<Scope> scope_;bool retired_=false;
 bool same(Scope s)const{return scope_&&*scope_==s;}
public:
 Stage stage()const noexcept{return stage_;}bool retired()const noexcept{return retired_;}
 // Test admission separate; real caller cannot use this to enable production.
private:
 bool prepareChecked(Scope s,Facts f){if(stage_!=Stage::local||!s||!f.clean()||!f.localVisible||f.nativeVisible)return false;scope_=s;stage_=Stage::prepared;retired_=false;return true;}
public:
 bool prepare(Scope s,Facts f){return productionEnabled&&prepareChecked(s,f);}
#ifdef DOTTY_OWNER_LEASE_SYNTHETIC_FIXTURE
 bool fixturePrepare(Scope s,Facts f){return prepareChecked(s,f);}
#endif
 // Host verifies real exclusive local concealment, no window activation.
 bool concealed(Scope s,Facts f){if(stage_!=Stage::prepared||!same(s)||!f.clean()||f.localVisible||f.nativeVisible)return false;stage_=Stage::concealed;return true;}
 // Native presentation only after successful concealment and final actual
 // same-scope owner proof; failure must restore local, never retire either.
 bool presented(Scope s,Facts f){if(stage_!=Stage::concealed||!same(s)||!f.clean()||f.localVisible||!f.nativeVisible)return false;stage_=Stage::native;return true;}
 bool current(Scope s,Facts f)const{return stage_==Stage::native&&same(s)&&f.clean()&&!f.localVisible&&f.nativeVisible;}
 bool mayRetire(Scope s,Facts f,Retirement r)const{return !retired_&&current(s,f)&&r.scope==s&&r.clear();}
 bool retired(Scope s,Facts f,Retirement r,bool actualControllerReleased){if(!actualControllerReleased||!mayRetire(s,f,r))return false;retired_=true;return true;}
 // On dirty/stale state while native owner is active, stop scheduler before
 // pointer processing. Native frame may stay visible while original local
 // prewarms; never show original local until native is concealed.
 bool beginRestore(){if(stage_!=Stage::prepared&&stage_!=Stage::concealed&&stage_!=Stage::native)return false;stage_=Stage::restoring;return true;}
 bool restored(bool actualLocalVisible,bool actualNativeVisible){if(stage_!=Stage::restoring||!actualLocalVisible||actualNativeVisible)return false;stage_=Stage::local;scope_.reset();retired_=false;return true;}
};
}
